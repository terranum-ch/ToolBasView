/***************************************************************************
 textimport.h
 Import of SQL scripts and tab separated text files
 ***************************************************************************/
#ifndef _TEXTIMPORT_H
#define _TEXTIMPORT_H

// For compilers that support precompilation, includes "wx/wx.h".
#include "wx/wxprec.h"

// Include wxWidgets' headers
#ifndef WX_PRECOMP
#include <wx/wx.h>
#endif

class DataBase;

class TextImport {
  public:
    struct Result {
        long imported = 0;
        long skipped = 0;  // empty lines
        long errors = 0;
    };

    /// Read a text file: Unicode (with or without BOM) or Windows-1252
    static bool ReadFile(const wxString& filename, wxString& text);

    /// Split a script into statements (without the final ;). Comments are removed, except the ones executed by
    /// MySQL and MariaDB: /*! */ and /*M! */
    static wxArrayString SplitSQL(const wxString& script);

    /// Create a table with the content of a tab separated text, the first line contains the name of the columns.
    /// Returns false if the table wasn't created. The import stops after 10 errors.
    static bool ImportTXT(DataBase& database, const wxString& tablename, const wxString& text, Result& result);
};

#endif
