/***************************************************************************
 queryhistoryfile.h
 Read and write the history of the queries
 ***************************************************************************/
#ifndef _QUERYHISTORYFILE_H
#define _QUERYHISTORYFILE_H

// For compilers that support precompilation, includes "wx/wx.h".
#include "wx/wxprec.h"

// Include wxWidgets' headers
#ifndef WX_PRECOMP
#include <wx/wx.h>
#endif

/// Text file with one query by line. The line breaks of the queries are stored as U+2028 (line separator).
class QueryHistoryFile {
  public:
    static constexpr size_t MAX_QUERIES = 1000;

    static wxArrayString Read(const wxString& filename);
    static bool Write(const wxString& filename, const wxArrayString& queries);
};

#endif
