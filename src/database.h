/***************************************************************************
                                                                database.h
                Basic function for connecting a MySQL embedded database
 -------------------
 copyright            : (C) 2007 CREALP Lucien Schreiber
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

/*!
    @file database.h
    @brief   Definition of class DataBase

        Class used to connect and manage the embedded MySQL server. This class needs
        mysql.h and the embedded MySql Library.
        @author Lucien Schreiber (c) CREALP 2007
*/

#ifndef __database_H__
#define __database_H__

#if defined(__GNUG__) && !defined(NO_GCC_PRAGMA)
#pragma interface "database.cpp"
#endif

#ifndef WX_PRECOMP
#include "wx/wx.h"
#endif

#include "mysql.h"
// #include <wx/arrstr.h> // array string
// #include <wx/strconv.h> // unicode conversion

// #include <wx/filename.h>

#include <wx/buffer.h>
#include <wx/dir.h>      // directory operation (size)
#include <wx/tokenzr.h>  // tokenizer of string

WX_DEFINE_ARRAY_LONG(unsigned long, tmArrayULong);

class DataBaseResult;

// WX_DEFINE_ARRAY_(int, ArrayOfInts);

class DataBase {
  private:
    // member
    bool m_IsLibraryStarted;
    bool m_IsDatabaseOpened;
    bool m_IsDatabaseConnected;
    MYSQL* m_MySQL;
    MYSQL_RES* m_MySQLRes;
    wxString m_DBName;
    wxString m_DBPath;
    wxString m_DataDir;  // server directory, set once when the library is started
    wxString m_ErrMsgPath;

    // functions
    bool DBLibraryInit(const wxString& datadir);
    void DBLibraryEnd();
    bool DBIsDataBaseReady();
    bool DBGetNextRecord(MYSQL_ROW& record);
    bool DBResultsNotNull();
    bool DBPrepareOpen(const wxString& datadir);
    bool DBConnect();
    bool DBRunQuery(const wxString& query, MYSQL_RES** result, wxString& error);
    static bool DBIsSimpleName(const wxString& name);
    static wxString DBQuoteDatabaseName(const wxString& name);

  protected:
  public:
    DataBase(const wxString& errmsgpath = wxEmptyString);
    ~DataBase();

    // database operations
    bool DataBaseCreateNew(const wxString& datadir, const wxString& name);
    bool DataBaseOpen(const wxString& datadir, const wxString& name);
    bool DataBaseDelete();
    wxString DataBaseGetName();
    wxString DataBaseGetPath();
    wxString DataBaseGetSize(int precision = 2, const wxString& failmsg = _("Not available"));
    static wxString DataBaseGetVersion();
    wxString DataBaseGetLastError();

    // query operations
    bool DataBaseQueryNoResults(const wxString& query, bool logerror = true);
    bool DataBaseQuery(const wxString& query, bool logerror = true);
    int DataBaseQueriesNumber(const wxString& query);
    long DataBaseGetLastInsertedID();
    long DataBaseGetAffectedRows();

    // query transformations
    static wxString DataBaseQuoteName(const wxString& name);
    static wxString DataBaseQuoteValue(const wxString& value);

    // results operations
    bool DataBaseHasResults();
    void DataBaseClearResults();
    // results by rows (clear after use)
    bool DataBaseGetResultSize(unsigned int* pcols, long* prows);
    bool DataBaseGetNextResult(wxString& result);
    bool DataBaseGetNextResult(wxArrayString& results);
    bool DataBaseGetNextResult(long& result);
    bool DataBaseGetNextResult(wxArrayLong& results);
    bool DataBaseGetNextResult(wxDouble& result);
    bool DataBaseGetNextResult(wxArrayDouble& results);
    bool DataBaseGetNextRowResult(MYSQL_ROW& row, tmArrayULong& lengths);

    // results set (auto cleared after use)
    bool DataBaseGetResults(wxArrayString& results);
    bool DataBaseGetResults(wxArrayLong& results);
    bool DataBaseGetResults(wxArrayDouble& results);

    bool DataBaseGetResults(DataBaseResult* results);
};

#endif
