/***************************************************************************
 tableexport.cpp
 -------------------
 copyright            : (C) 2012 CREALP Lucien Schreiber
 email                : lucien.schreiber at crealp dot vs dot ch
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#include "tableexport.h"

#include "database.h"
#include "databaseresult.h"

TableExport::TableExport(DataBase* database) {
    m_Database = database;
    m_Encoding = wxEmptyString;
    wxASSERT(m_Database);
}

TableExport::~TableExport() {}

bool TableExport::ExportCSV(const wxString& tablename, const wxFileName& path, int limit, bool addtablename) {
    wxASSERT(m_Database);
    const wxString mySeparator = ";";

    // some checks
    if (tablename.IsEmpty()) {
        wxLogError(_("Exporting table : '%s' failed!"), tablename);
        return false;
    }

    // get table data
    wxString myQuery = "SELECT * FROM " + DataBase::DataBaseQuoteName(tablename);
    if (limit != wxNOT_FOUND) {
        myQuery.Append(wxString::Format(" LIMIT %d", limit));
    }

    if (m_Database->DataBaseQuery(myQuery) == false) {
        wxLogError(_("Exporting table : '%s' failed!"), tablename);
        return false;
    }

    DataBaseResult myResult;
    m_Database->DataBaseGetResults(&myResult);

    // open file for export
    wxFileName myFileName(path.GetFullPath(), tablename, "csv");
    wxLogMessage(_("Exporting to '%s'"), myFileName.GetFullPath());

    wxFile myFile;
    if (myFile.Open(myFileName.GetFullPath(), wxFile::write) == false) {
        wxLogError(_("Opening '%s' failed!"), myFileName.GetFullPath());
        return false;
    }

    // Excel needs the BOM for detecting UTF-8
    long myReplaced = 0;
    bool bIsOk = !m_Encoding.IsEmpty() || myFile.Write("\xEF\xBB\xBF", 3) == 3;

    // export header
    if (addtablename == true) {
        bIsOk = bIsOk && _WriteLine(myFile, _QuoteCSV(tablename), myReplaced);
    }

    wxArrayString myColsName;
    myResult.GetColName(myColsName);
    wxString myLine;
    for (unsigned int i = 0; i < myColsName.GetCount(); i++) {
        myLine << (i == 0 ? wxString() : mySeparator) << _QuoteCSV(myColsName[i]);
    }
    bIsOk = bIsOk && _WriteLine(myFile, myLine, myReplaced);

    // export content
    const int myColCount = myResult.GetColCount();
    while (bIsOk && myResult.NextRow()) {
        myLine.Clear();
        for (int col = 0; col < myColCount; col++) {
            wxString myText;
            myResult.GetValue(col, myText);
            myLine << (col == 0 ? wxString() : mySeparator) << _QuoteCSV(myText);
        }
        bIsOk = _WriteLine(myFile, myLine, myReplaced);
    }

    if (!myFile.Close() || !bIsOk) {
        wxLogError(_("Writing '%s' failed!"), myFileName.GetFullPath());
        return false;
    }
    if (myReplaced > 0) {
        wxLogWarning(_("'%s': %ld characters not supported by the encoding were replaced by '?', use Unicode instead"),
                     myFileName.GetFullName(), myReplaced);
    }
    return true;
}

wxString TableExport::_QuoteCSV(const wxString& value) {
    if (value.find_first_of(";\"\r\n") == wxString::npos) {
        return value;
    }
    wxString myValue(value);
    myValue.Replace("\"", "\"\"");
    return "\"" + myValue + "\"";
}

bool TableExport::_WriteLine(wxFile& file, const wxString& line, long& replaced) {
    const wxString myLine = line + "\n";
    if (m_Encoding.IsEmpty()) {
        return file.Write(myLine, wxConvUTF8);
    }

    wxCSConv myConv(m_Encoding);
    wxCharBuffer myBuffer = myLine.mb_str(myConv);
    // the conversion fails for the whole line if one character isn't supported
    if (myBuffer.length() == 0) {
        wxString mySupported;
        for (wxUniChar c : myLine) {
            const bool bSupported = wxString(c).mb_str(myConv).length() > 0;
            mySupported += bSupported ? c : wxUniChar('?');
            replaced += bSupported ? 0 : 1;
        }
        myBuffer = mySupported.mb_str(myConv);
    }
    return myBuffer.length() > 0 && file.Write(myBuffer.data(), myBuffer.length()) == myBuffer.length();
}

bool TableExport::ExportSQLStructure(const wxArrayString& tables, wxString& sql) {
    bool bIsOk = true;
    sql << "-- DATABASE STRUCTURE --\n";
    for (const wxString& table : tables) {
        if (m_Database->DataBaseQuery("SHOW CREATE TABLE " + DataBase::DataBaseQuoteName(table)) == false) {
            wxLogError(_("Getting table structure for '%s' failed!"), table);
            bIsOk = false;
            continue;
        }
        DataBaseResult myResult;
        wxString myText;
        m_Database->DataBaseGetResults(&myResult);
        myResult.NextRow();
        myResult.GetValue(1, myText);
        myResult.Clear();
        _FixPointColumns(table, myText);
        sql << "-- " << table << " --\n" << myText << ";\n\n";
    }
    return bIsOk;
}

/// Old ToolMap projects contain POINT in MULTIPOINT columns. MariaDB can read them but refuses to insert them: use the
/// type of the data for the column, otherwise the data can't be imported.
void TableExport::_FixPointColumns(const wxString& table, wxString& structure) {
    const wxString myTableName = DataBase::DataBaseQuoteName(table);
    wxArrayString myColumns;
    if (!structure.Contains("` multipoint") ||
        !m_Database->DataBaseQuery("SHOW COLUMNS FROM " + myTableName + " WHERE Type = 'multipoint'") ||
        !m_Database->DataBaseGetResults(myColumns)) {
        return;
    }

    for (const wxString& column : myColumns) {
        const wxString myColumnName = DataBase::DataBaseQuoteName(column);
        long myPoints = 0;
        long myMultiPoints = 0;
        for (long* count : {&myPoints, &myMultiPoints}) {
            const wxString myType = count == &myPoints ? "POINT" : "MULTIPOINT";
            if (m_Database->DataBaseQuery("SELECT COUNT(*) FROM " + myTableName + " WHERE GeometryType(" +
                                          myColumnName + ") = '" + myType + "'")) {
                m_Database->DataBaseGetNextResult(*count);
                m_Database->DataBaseClearResults();
            }
        }
        if (myPoints > 0) {
            structure.Replace(myColumnName + " multipoint",
                              myColumnName + (myMultiPoints > 0 ? " geometry" : " point"));
        }
    }
}

bool TableExport::ExportSQLData(const wxArrayString& tables, wxString& sql) {
    bool bIsOk = true;
    // without this mode, an identifier 0 is replaced by a new one
    sql << "-- DATABASE DATA --\n"
        << "SET @OLD_SQL_MODE=@@SQL_MODE, SQL_MODE=CONCAT(@@SQL_MODE, ',NO_AUTO_VALUE_ON_ZERO');\n\n";
    for (const wxString& table : tables) {
        const wxString myTableName = DataBase::DataBaseQuoteName(table);
        if (m_Database->DataBaseQuery("SELECT * FROM " + myTableName) == false) {
            wxLogError(_("Getting table data for '%s' failed!"), table);
            bIsOk = false;
            continue;
        }
        DataBaseResult myResult;
        m_Database->DataBaseGetResults(&myResult);

        sql << "-- " << table << " --\n";
        const int myColCount = myResult.GetColCount();
        while (myResult.NextRow()) {
            sql << "INSERT INTO " << myTableName << " VALUES(";
            for (int c = 0; c < myColCount; c++) {
                wxString myValue;
                myResult.GetSQLValue(c, myValue);
                sql << (c == 0 ? "" : ",") << myValue;
            }
            sql << ");\n";
        }
        sql << "\n";
    }
    sql << "SET SQL_MODE=@OLD_SQL_MODE;\n";
    return bIsOk;
}
