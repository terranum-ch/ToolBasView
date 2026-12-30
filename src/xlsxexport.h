/***************************************************************************
 xlsxexport.h
 Export of a grid to a XLSX file, using GDAL
 ***************************************************************************/
#ifndef _XLSXEXPORT_H
#define _XLSXEXPORT_H

// For compilers that support precompilation, includes "wx/wx.h".
#include "wx/wxprec.h"

// Include wxWidgets' headers
#ifndef WX_PRECOMP
#include <wx/wx.h>
#endif

#include <functional>
#include <vector>

/// Write a XLSX file with one sheet, an existing file is replaced.
/// numeric: columns to export as numbers. A column is exported as text if one of its values isn't a number or has too
/// many digits for a spreadsheet.
bool ExportXLSX(const wxString& filename, const wxArrayString& columns, std::vector<bool> numeric, long rows,
                const std::function<wxString(long row, int col)>& value);

#endif
