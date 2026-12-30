#ifndef _QUERYLISTFILE_H_
#define _QUERYLISTFILE_H_

#include "wx/wxprec.h"
#ifndef WX_PRECOMP
#include <wx/wx.h>
#endif

#include <wx/stream.h>

#include <vector>

/// One category or query of the query list, as stored in the query list file.
struct QueryListEntry {
    int parent = wxNOT_FOUND;  // index of the parent category, wxNOT_FOUND for the first level
    wxString name;
    bool is_query = false;
    bool is_expanded = false;
    wxString query;
};

/// Read and write the query list file (no user interface here, see QueryListTree).
/// One line per item, parents before their children: parent name, name, type, is expanded, query (tab separated)
class QueryListFile {
  public:
    static wxString ToLine(const QueryListEntry& entry, const wxString& parent_name);
    static std::vector<QueryListEntry> Read(wxInputStream& stream);
};

#endif
