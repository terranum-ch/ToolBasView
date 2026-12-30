/***************************************************************************
 xlsxexport.cpp
 Export of a grid to a XLSX file, using GDAL
 ***************************************************************************/
#include "xlsxexport.h"

#include <ogrsf_frmts.h>
#include <wx/filename.h>

// limits of Excel
static const long MAX_ROWS = 1048576;
static const int MAX_COLUMNS = 16384;
static const size_t MAX_CELL_LENGTH = 32767;

static bool IsExactNumber(const wxString& text) {
    double number = 0;
    int digits = 0;
    for (wxUniChar c : text) {
        if (c >= '0' && c <= '9') {
            digits++;
        } else if (c != '.' && c != '-' && c != '+' && c != 'e' && c != 'E') {
            return false;
        }
    }
    return digits <= 15 && text.ToCDouble(&number);
}

bool ExportXLSX(const wxString& filename, const wxArrayString& columns, std::vector<bool> numeric, long rows,
                const std::function<wxString(long row, int col)>& value) {
    const int cols = columns.GetCount();
    numeric.resize(cols, false);
    if (rows + 1 > MAX_ROWS || cols > MAX_COLUMNS) {
        wxLogError(_("Too many data for a XLSX file (maximum: %ld rows and %d columns)"), MAX_ROWS - 1, MAX_COLUMNS);
        return false;
    }

    for (int col = 0; col < cols; col++) {
        for (long row = 0; row < rows && numeric[col]; row++) {
            const wxString text = value(row, col);
            numeric[col] = text.IsEmpty() || IsExactNumber(text);
        }
    }

    // GDAL doesn't replace the existing files
    if (wxFileName::FileExists(filename) && !wxRemoveFile(filename)) {
        wxLogError(_("Unable to replace: '%s'"), filename);
        return false;
    }

    CPLErrorReset();
    GDALDriver* driver = GetGDALDriverManager()->GetDriverByName("XLSX");
    GDALDataset* dataset = NULL;
    if (driver != NULL) {
        dataset = driver->Create(filename.utf8_str(), 0, 0, 0, GDT_Unknown, NULL);
    }
    OGRLayer* layer = dataset != NULL ? dataset->CreateLayer("Results", NULL, wkbNone, NULL) : NULL;
    bool is_ok = layer != NULL;

    for (int col = 0; col < cols && is_ok; col++) {
        OGRFieldDefn field(columns[col].utf8_str(), numeric[col] ? OFTReal : OFTString);
        is_ok = layer->CreateField(&field) == OGRERR_NONE;
    }

    long truncated = 0;
    for (long row = 0; row < rows && is_ok; row++) {
        OGRFeature* feature = OGRFeature::CreateFeature(layer->GetLayerDefn());
        for (int col = 0; col < cols; col++) {
            wxString text = value(row, col);
            if (text.IsEmpty()) {
                continue;
            }
            if (numeric[col]) {
                double number = 0;
                text.ToCDouble(&number);
                feature->SetField(col, number);
                continue;
            }
            if (text.length() > MAX_CELL_LENGTH) {
                text.Truncate(MAX_CELL_LENGTH);
                truncated++;
            }
            feature->SetField(col, text.utf8_str().data());
        }
        is_ok = layer->CreateFeature(feature) == OGRERR_NONE;
        OGRFeature::DestroyFeature(feature);
    }

    // the file is written when closing
    if (dataset != NULL && GDALClose(dataset) != CE_None) {
        is_ok = false;
    }
    if (!is_ok || !wxFileName::FileExists(filename)) {
        wxLogError(_("Unable to write: '%s' %s"), filename, wxString::FromUTF8(CPLGetLastErrorMsg()));
        return false;
    }
    if (truncated > 0) {
        wxLogWarning(_("%ld texts were truncated (maximum: %zu characters)"), truncated, MAX_CELL_LENGTH);
    }
    return true;
}
