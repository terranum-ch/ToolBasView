/***************************************************************************
 queryhistoryfile.cpp
 Read and write the history of the queries
 ***************************************************************************/
#include "queryhistoryfile.h"

#include <wx/filename.h>
#include <wx/textfile.h>

#include <algorithm>

static const wxString LINE_SEPARATOR = wxString(wxUniChar(0x2028));

wxArrayString QueryHistoryFile::Read(const wxString& filename) {
    wxArrayString queries;
    wxTextFile file;
    if (!wxFileName::FileExists(filename) || !file.Open(filename)) {
        return queries;
    }

    for (size_t i = 0; i < file.GetLineCount(); i++) {
        wxString query = file.GetLine(i);
        query.Replace(LINE_SEPARATOR, "\n");
        queries.Add(query);
    }
    return queries;
}

bool QueryHistoryFile::Write(const wxString& filename, const wxArrayString& queries) {
    wxTextFile file(filename);
    if (!(file.Exists() ? file.Open() : file.Create())) {
        wxLogError(_("Saving the history into '%s' failed!"), filename);
        return false;
    }

    file.Clear();
    for (size_t i = 0; i < std::min(queries.GetCount(), MAX_QUERIES); i++) {
        wxString query = queries[i];
        query.Replace("\r\n", "\n");
        query.Replace("\r", "\n");
        query.Replace("\n", LINE_SEPARATOR);
        file.AddLine(query);
    }
    return file.Write();
}
