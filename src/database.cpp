/***************************************************************************
                                                                database.cpp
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
    @file database.cpp
    @brief code for the class DataBase

        The Database class is used for Opening, creating and processing request
        to a MySQL embedded Database.
    @author Lucien Schreiber (c) CREALP 2007
*/

#if defined(__GNUG__) && !defined(NO_GCC_PRAGMA)
#pragma implementation "database.cpp"
#endif

// For compilers that support precompilation, includes "wx/wx.h".
#include "wx/wxprec.h"
#ifdef __BORLANDC__
#pragma hdrstop
#endif
#include <wx/filename.h>  // to create the database path and name.
#include <wx/stdpaths.h>  // std path for logging too.

#include "database.h"
#include "databaseresult.h"

// Values are NULL pointers for the SQL NULL: converted to 0
static long ValueToLong(const char* value) {
    return value == nullptr ? 0 : atol(value);
}

static double ValueToDouble(const char* value) {
    return value == nullptr ? 0.0 : atof(value);
}

DataBase::DataBase(const wxString& errmsgpath) {
    m_IsDatabaseOpened = false;
    m_IsLibraryStarted = false;
    m_IsDatabaseConnected = false;
    m_MySQL = NULL;
    m_MySQLRes = NULL;
    m_DBName = wxEmptyString;
    m_DBPath = wxEmptyString;
    m_ErrMsgPath = errmsgpath;
}

DataBase::~DataBase() {
    if (DBResultsNotNull() == true) DataBaseClearResults();

    if (m_IsLibraryStarted) {
        DBLibraryEnd();
        m_IsLibraryStarted = false;
    }
}

bool DataBase::DBLibraryInit(const wxString& datadir) {
    // path validity
    wxFileName myValidPath(datadir, _T(""));
    if (!myValidPath.IsDirReadable()) {
        wxLogError(_("Directory : %s doesn't exists or isn't readable"), datadir.c_str());
        return false;
    }

    // get application path
    wxFileName f(wxStandardPaths::Get().GetExecutablePath());
    wxFileName windows_msg_path(f.GetPath(), "mysql", "");

    // init library parameters
    wxString mylanguagedir;
    if (m_ErrMsgPath != wxEmptyString) {
        mylanguagedir = _T("--lc-messages-dir=") + m_ErrMsgPath;
    } else {
#if defined(__WINDOWS__)
        // mylanguagedir = "--lc-messages-dir=./mysql";
        mylanguagedir = "--lc-messages-dir=" + windows_msg_path.GetFullPath();
#elif defined(__WXMAC__)
        mylanguagedir = "--lc-messages-dir=./ToolBasView.app/Contents/mysql";
#else
        // Linux standard with MySQL installed with package manager.
        // mylanguagedir = "--skip-grant-tables";

        // version 5.6.36 compiled, not system.
        mylanguagedir = "--lc-messages-dir=" + windows_msg_path.GetFullPath();
#endif
    }

    // server settings
    wxArrayString server_args_array;
    server_args_array.Add("this_program");  // this string is not used but mandatory
    server_args_array.Add("--datadir=" + myValidPath.GetPath(wxPATH_GET_VOLUME, wxPATH_NATIVE));
    server_args_array.Add(mylanguagedir);
    server_args_array.Add("--character-set-server=utf8");
    server_args_array.Add("--default-storage-engine=MyISAM");
    server_args_array.Add("--default-tmp-storage-engine=MyISAM");
    // server_args_array.Add("--skip-innodb");

    // convert server arguments array to char
    if (server_args_array.GetCount() >= 255) {
        wxLogError("The number of arguments is superior to 255. Please contact the developper.");
        return false;
    }
    char* my_args[255];
    for (int i = 0; i < server_args_array.GetCount(); i++) {
        my_args[i] = const_cast<char*>((const char*)server_args_array[i].mb_str());
    }

    char const* server_groups[] = {"embedded", "server", "this_program_SERVER", (char*)nullptr};
    int myReturn = mysql_library_init(server_args_array.GetCount(), &my_args[0], const_cast<char**>(server_groups));
    if (myReturn != 0) {
        wxLogError(DataBaseGetLastError());
        return false;
    }

    m_MySQL = mysql_init(nullptr);
    mysql_options(m_MySQL, MYSQL_OPT_USE_EMBEDDED_CONNECTION, nullptr);
    mysql_options(m_MySQL, MYSQL_SET_CHARSET_NAME, "utf8");
    return true;
}

void DataBase::DBLibraryEnd() {
    m_DBName = wxEmptyString;
    m_DBPath = wxEmptyString;

    mysql_close(m_MySQL);
    mysql_library_end();
}

wxString DataBase::DataBaseGetLastError() {
    return wxString::Format(_("MySQL Error : %s"), wxString(mysql_error(m_MySQL)));
}

////////////////////////////////////////////////////////////////////////////////////////////////////
/// @brief Start the library if needed (only done once in the program lifetime) and check that the
/// datadir is the one used for starting the library (MariaDB limitation)
////////////////////////////////////////////////////////////////////////////////////////////////////
bool DataBase::DBPrepareOpen(const wxString& datadir) {
    if (!m_IsLibraryStarted) {
        m_IsLibraryStarted = DBLibraryInit(datadir);
        if (m_IsLibraryStarted) {
            m_DataDir = datadir;
        }
        return m_IsLibraryStarted;
    }

    // same directory, with or without the last separator
    if (!wxFileName::DirName(datadir).SameAs(wxFileName::DirName(m_DataDir))) {
        wxLogError(_("Unable to use a database in another path than: '%s'\nrestart the program!"), m_DataDir);
        return false;
    }
    return true;
}

bool DataBase::DBConnect() {
    if (!m_IsDatabaseOpened) {
        // without database name: a failed connection can't be used anymore
        if (mysql_real_connect(m_MySQL, NULL, NULL, NULL, NULL, 3309, NULL, CLIENT_MULTI_STATEMENTS) == NULL) {
            wxLogError(DataBaseGetLastError());
            return false;
        }
        m_IsDatabaseOpened = true;
    }
    return true;
}

bool DataBase::DataBaseCreateNew(const wxString& datadir, const wxString& name) {
    DataBaseClearResults();
    m_IsDatabaseConnected = false;
    m_DBName = wxEmptyString;

    // the directory created by MariaDB has another name if there are other characters
    if (!DBIsSimpleName(name)) {
        wxLogError(_("Incorrect database name: '%s'. Use only letters without accents, digits and '_'"), name);
        return false;
    }

    // check if database path already exists
    wxFileName mydb_path(datadir, name);
    if (mydb_path.Exists()) {
        wxLogError(_("Database: '%s' allready exists!"), mydb_path.GetFullPath());
        return false;
    }

    if (!DBPrepareOpen(datadir) || !DBConnect()) {
        return false;
    }

    m_IsDatabaseConnected = true;
    if (!DataBaseQueryNoResults("CREATE DATABASE " + DBQuoteDatabaseName(name) +
                                " DEFAULT CHARACTER SET utf8 COLLATE utf8_general_ci;")) {
        m_IsDatabaseConnected = false;
        wxLogError(_("Error creating database : ") + name);
        return false;
    }

    return DataBaseOpen(datadir, name);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
/// @brief Open a mysql / mariadb database
///  This function performs the following work:
/// 1. Check that the database exists
/// 2. Initialize the mysql library if necessary (will be done only once) or check that the path (datadir)
///    is not different from the previous one
/// 3. Close a possible connection and make a new connection.
///    @param[out] bool  return true if opening is working
///    @param[in] datadir  path of the database (only one path is working for the whole program, mariadb limitation)
///    @param[in] name name of the database
////////////////////////////////////////////////////////////////////////////////////////////////////
bool DataBase::DataBaseOpen(const wxString& datadir, const wxString& name) {
    DataBaseClearResults();
    m_IsDatabaseConnected = false;
    m_DBName = wxEmptyString;

    // check if database path exists (before starting the library: the datadir can't be changed afterwards)
    wxFileName mydb_path(datadir, name);
    if (!mydb_path.Exists()) {
        wxLogError(_("Database: '%s' didn't exists!"), mydb_path.GetFullPath());
        return false;
    }

    if (!DBPrepareOpen(datadir) || !DBConnect()) {
        return false;
    }

    m_IsDatabaseConnected = true;
    if (!DataBaseQueryNoResults("USE " + DBQuoteDatabaseName(name))) {
        m_IsDatabaseConnected = false;
        return false;
    }
    wxLogDebug(_("Opening database : ") + name);
    m_DBName = name;
    m_DBPath = datadir;
    return true;
}

bool DataBase::DataBaseDelete() {
    if (DBIsDataBaseReady() == false) return false;
    wxLogMessage(_T("DROP DATABASE ") + DataBaseGetName());
    if (DataBaseQuery(_T("DROP DATABASE ") + DBQuoteDatabaseName(DataBaseGetName())) == false) return false;

    long ldeltables = wxNOT_FOUND;
    if (DataBaseGetNextResult(ldeltables) == true) {
        wxLogDebug(_T("%ld tables deleted"), ldeltables);
    }

    DataBaseClearResults();
    return true;
}

wxString DataBase::DataBaseGetName() {
    return m_DBName;
}

wxString DataBase::DataBaseGetPath() {
    if (!m_IsDatabaseConnected) {
        return wxEmptyString;
    }
    return m_DBPath;
}

wxString DataBase::DataBaseGetSize(int precision, const wxString& failmsg) {
    if (DBIsDataBaseReady() == false) return failmsg;

    wxFileName myDBFileName(DataBaseGetPath(), DataBaseGetName());
    if (myDBFileName.IsOk() == false) return failmsg;

    wxArrayString mySkipedFiles;
    wxULongLong myDBDirSize = wxDir::GetTotalSize(myDBFileName.GetFullPath(), &mySkipedFiles);
    if (mySkipedFiles.GetCount() > 0) {
        wxLogMessage(_T("%d files skipped, size may not be 100% accurate"), mySkipedFiles.GetCount());
    }

    wxString myDBStringSize = wxFileName::GetHumanReadableSize(myDBDirSize, failmsg, precision);
    return myDBStringSize;
}

wxString DataBase::DataBaseGetVersion() {
    return wxString(mysql_get_client_info(), wxConvUTF8);
}

/***************************************************************************/ /**
  @brief Init internal variables for new thread
  @details Call this function to init internal values for each new
  thread.
  @return TRUE if thread init success, FALSE in case of faillure. An
  LogDebug message is also issued
  @author Lucien Schreiber (c) CREALP 2008
  @date 24 July 2008
  *******************************************************************************/
bool DataBase::DataBaseThreadInit() {
    if (mysql_thread_init() == 0) {
        return true;
    } else {
        // try to get the last error
        wxLogError(DataBaseGetLastError());
        return false;
    }
}

/***************************************************************************/ /**
  @brief End internal variables for new thread
  @details Call this function for each thread you have called
  DataBase::DataBaseNewThreadInit()
  @author Lucien Schreiber (c) CREALP 2008
  @date 24 July 2008
  *******************************************************************************/
void DataBase::DataBaseThreadEnd() {
    mysql_thread_end();
}

bool DataBase::DataBaseHasResults() {
    if (DBResultsNotNull() == false) return false;

    long lrow = 0;
    if (DataBaseGetResultSize(NULL, &lrow) == false) {
        wxLogError(_T("Unable to compute number of results"));
    }

    if (lrow <= 0) {
        DataBaseClearResults();
        return false;
    }

    return true;
}

void DataBase::DataBaseClearResults() {
    if (m_MySQLRes != NULL) {
        mysql_free_result(m_MySQLRes);
        m_MySQLRes = NULL;
    }
}

bool DataBase::DataBaseGetResultSize(unsigned int* pcols, long* prows) {
    if (DBIsDataBaseReady() == false) return false;

    if (DBResultsNotNull() == false) return false;

    if (pcols != NULL) *pcols = mysql_num_fields(m_MySQLRes);

    if (prows != NULL) *prows = mysql_num_rows(m_MySQLRes);

    return true;
}

bool DataBase::DataBaseGetNextResult(wxString& result) {
    result = wxEmptyString;

    MYSQL_ROW record = NULL;
    if (DBGetNextRecord(record) == false) return false;

    result = wxString(record[0], wxConvUTF8);
    return true;
}

bool DataBase::DataBaseGetNextResult(wxArrayString& results) {
    results.Clear();

    MYSQL_ROW record = NULL;
    if (DBGetNextRecord(record) == false) return false;

    unsigned int myCols = 0;
    DataBaseGetResultSize(&myCols, NULL);
    if (myCols == 1) {
        wxLogDebug(
            _T("Only one columns returned, use the ")
            _T("DataBaseGetNextResult(wxString) function instead of this one"));
    }

    for (unsigned int i = 0; i < myCols; i++) {
        results.Add(wxString(record[i], wxConvUTF8));
    }
    return true;
}

bool DataBase::DataBaseGetNextResult(long& result) {
    result = wxNOT_FOUND;

    MYSQL_ROW record = NULL;
    if (DBGetNextRecord(record) == false) return false;

    result = ValueToLong(record[0]);
    return true;
}

bool DataBase::DataBaseGetNextResult(wxArrayLong& results) {
    results.Clear();

    MYSQL_ROW record = NULL;
    if (DBGetNextRecord(record) == false) return false;

    unsigned int myCols = 0;
    DataBaseGetResultSize(&myCols, NULL);
    if (myCols == 1) {
        wxLogDebug(
            _T("Only one columns returned, use the ")
            _T("DataBaseGetNextResult(long) function instead of this one"));
    }

    for (unsigned int i = 0; i < myCols; i++) {
        results.Add(ValueToLong(record[i]));
    }
    return true;
}

bool DataBase::DataBaseGetNextResult(wxDouble& result) {
    result = 0.0;

    MYSQL_ROW record = NULL;
    if (DBGetNextRecord(record) == false) return false;
    wxString myStringDouble(record[0]);
    myStringDouble.ToCDouble(&result);
    return true;
}

bool DataBase::DataBaseGetNextResult(wxArrayDouble& results) {
    results.Clear();

    MYSQL_ROW record = NULL;
    if (DBGetNextRecord(record) == false) return false;

    unsigned int myCols = 0;
    DataBaseGetResultSize(&myCols, NULL);
    if (myCols == 1) {
        wxLogDebug(
            _T("Only one columns returned, use the ")
            _T("DataBaseGetNextResult(double) function instead of this one"));
    }

    for (unsigned int i = 0; i < myCols; i++) {
        wxDouble myDouble = 0.0;
        wxString myDoubleString(record[i]);
        myDoubleString.ToCDouble(&myDouble);
        results.Add(myDouble);
    }
    return true;
}

bool DataBase::DataBaseGetNextRowResult(MYSQL_ROW& row, tmArrayULong& lengths) {
    row = NULL;
    lengths.Clear();

    if (DBGetNextRecord(row) == false) return false;

    unsigned int myNumFields = mysql_field_count(m_MySQL);
    wxASSERT(myNumFields > 0);

    unsigned long* myTempLength = mysql_fetch_lengths(m_MySQLRes);
    wxASSERT(*myTempLength != 0);

    for (unsigned int i = 0; i < myNumFields; i++) lengths.Add(myTempLength[i]);

    // delete [] myTempLength; (not needed ?)
    return true;
}

bool DataBase::DataBaseGetResults(wxArrayString& results) {
    results.Clear();
    MYSQL_ROW record = NULL;

    while (1) {
        if (DBGetNextRecord(record) == false) break;

        results.Add(wxString(record[0], wxConvUTF8));
    }

    DataBaseClearResults();
    switch (results.GetCount()) {
        case 0:
            return false;
            break;

        case 1:
            // wxLogDebug(_T("Only one value returned, maybe should use the")
            //		   _T(" DataBaseGetNextResult(wxString) function instead ?"));
            break;

        default:
            break;
    }
    return true;
}

bool DataBase::DataBaseGetResults(wxArrayLong& results) {
    results.Clear();
    MYSQL_ROW record = NULL;

    while (1) {
        if (DBGetNextRecord(record) == false) break;

        results.Add(ValueToLong(record[0]));
    }

    DataBaseClearResults();
    switch (results.GetCount()) {
        case 0:
            return false;
            break;

        case 1:
            // wxLogDebug(_T("Only one value returned, maybe should use the")
            //		   _T(" DataBaseGetNextResult(long) function instead ?"));
            break;

        default:
            break;
    }
    return true;
}

bool DataBase::DataBaseGetResults(wxArrayDouble& results) {
    results.Clear();
    MYSQL_ROW record = NULL;

    while (1) {
        if (DBGetNextRecord(record) == false) break;

        results.Add(ValueToDouble(record[0]));
    }

    DataBaseClearResults();
    switch (results.GetCount()) {
        case 0:
            return false;
            break;

        case 1:
            // wxLogDebug(_T("Only one value returned, maybe should use the")
            //		   _T(" DataBaseGetNextResult(double) function instead ?"));
            break;

        default:
            break;
    }
    return true;
}

bool DataBase::DataBaseGetResults(DataBaseResult* results) {
    if (DBIsDataBaseReady() == false) return false;

    if (DBResultsNotNull() == false) return false;

    wxASSERT(results);
    wxASSERT(m_MySQLRes);
    // results are now owned by DataBaseResult, other queries can be run
    results->Create(m_MySQLRes);
    m_MySQLRes = NULL;
    return true;
}

bool DataBase::DataBaseQueryNoResults(const wxString& query, bool logerror) {
    if (DBIsDataBaseReady() == false) return false;

    if (DBResultsNotNull()) {
        wxASSERT_MSG(0, _T("Not able to run query, results were not cleared"));
        wxLogError(_("Not able to run query, results were not cleared"));
        return false;
    }

    if (query.IsEmpty()) {
        wxLogError(_("Trying to run empty query"));
        return false;
    }

    wxString error;
    if (!DBRunQuery(query, &m_MySQLRes, error)) {
        if (logerror == true) {
            wxLogError(error);
        } else {
            wxLogMessage(error);
        }
        return false;
    }

    DataBaseClearResults();
    return true;
}

bool DataBase::DataBaseQuery(const wxString& query, bool logerror) {
    if (DBIsDataBaseReady() == false) return false;

    if (DBResultsNotNull()) {
        wxASSERT_MSG(0, _T("Not able to run query, results were not cleared"));
        wxLogError(_("Not able to run query, results were not cleared"));
        return false;
    }

    wxString error;
    if (!DBRunQuery(query, &m_MySQLRes, error)) {
        if (logerror == true) {
            wxLogError(error);
        }
        return false;
    }
    return true;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
/// @brief Run one or multiple statements and check the errors of all of them
///    @param[in] query one or multiple statements separated by ;
///    @param[out] result first result set returned by the statements, NULL if there are no results
///    @param[out] error message if one statement failed (the following statements aren't executed)
///    @return true if all the statements were executed
////////////////////////////////////////////////////////////////////////////////////////////////////
bool DataBase::DBRunQuery(const wxString& query, MYSQL_RES** result, wxString& error) {
    *result = NULL;
    int statement = 1;
    bool is_ok = mysql_query(m_MySQL, query.mb_str(wxConvUTF8)) == 0;
    while (is_ok) {
        MYSQL_RES* statement_result = mysql_store_result(m_MySQL);
        if (statement_result == NULL && mysql_field_count(m_MySQL) > 0) {
            is_ok = false;
            break;
        }

        if (*result == NULL) {
            *result = statement_result;
        } else if (statement_result != NULL) {
            mysql_free_result(statement_result);
        }

        // mysql_next_result() resets the number of affected rows: not called after the last statement
        if (!mysql_more_results(m_MySQL)) {
            return true;
        }
        statement++;
        is_ok = mysql_next_result(m_MySQL) == 0;
    }

    error = DataBaseGetLastError();
    if (statement > 1) {
        error << "\n" << wxString::Format(_("Statement %d failed, the previous ones were executed"), statement);
    }
    if (*result != NULL) {
        mysql_free_result(*result);
        *result = NULL;
    }
    return false;
}

int DataBase::DataBaseQueriesNumber(const wxString& query) {
    wxStringTokenizer tokenizer(query, _T(";"), wxTOKEN_DEFAULT);
    return tokenizer.CountTokens();
}

long DataBase::DataBaseGetLastInsertedID() {
    long myIID = wxNOT_FOUND;
    if (DBIsDataBaseReady() == false) {
        return myIID;
    }

    myIID = mysql_insert_id(m_MySQL);
    if (myIID == 0) {
        myIID = wxNOT_FOUND;
    }

    return myIID;
}

long DataBase::DataBaseGetAffectedRows() {
    long myAffected = wxNOT_FOUND;
    if (DBIsDataBaseReady() == false) {
        return myAffected;
    }

    myAffected = mysql_affected_rows(m_MySQL);
    return myAffected;
}

/// Quote a table or column name, needed for reserved words, spaces, etc.
wxString DataBase::DataBaseQuoteName(const wxString& name) {
    wxString quoted_name(name);
    quoted_name.Replace("`", "``");
    return "`" + quoted_name + "`";
}

/// Quote and escape a text value
wxString DataBase::DataBaseQuoteValue(const wxString& value) {
    wxString quoted_value;
    quoted_value.reserve(value.length() + 2);
    quoted_value += '\'';
    for (wxUniChar c : value) {
        switch (c.GetValue()) {
            case 0:
                quoted_value += "\\0";
                break;
            case '\n':
                quoted_value += "\\n";
                break;
            case '\r':
                quoted_value += "\\r";
                break;
            case 0x1A:
                quoted_value += "\\Z";
                break;
            case '\\':
            case '\'':
                quoted_value += '\\';
                quoted_value += c;
                break;
            default:
                quoted_value += c;
        }
    }
    quoted_value += '\'';
    return quoted_value;
}

/// Characters used as is by MariaDB for the name of the database directory
bool DataBase::DBIsSimpleName(const wxString& name) {
    for (wxUniChar c : name) {
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_')) {
            return false;
        }
    }
    return !name.IsEmpty();
}

/// The name of a database is the name of its directory: the #mysql50# prefix disables the encoding
/// of the special characters (accents, spaces, ...) done by MariaDB.
wxString DataBase::DBQuoteDatabaseName(const wxString& name) {
    return DataBaseQuoteName(DBIsSimpleName(name) ? name : "#mysql50#" + name);
}

bool DataBase::DataBaseStringEscapeQuery(const wxString& query, wxString& results) {
    results.Clear();

    if (query.IsEmpty()) {
        wxLogError(_("Trying to escape an empty query !"));
        return false;
    }

    results = query;
    results.Replace(_T("'"), _T("\\'"));
    results.Replace(_T("\""), _T("\\\""));
    return true;
}

bool DataBase::DBIsDataBaseReady() {
    if (!m_IsLibraryStarted) {
        wxLogError(_("MySQL library not started"));
        return false;
    }

    if (!m_IsDatabaseOpened) {
        wxLogError(_("No database open"));
        return false;
    }

    if (!m_IsDatabaseConnected) {
        wxLogError(_("No database connected!"));
        return false;
    }
    return true;
}

bool DataBase::DBGetNextRecord(MYSQL_ROW& record) {
    if (DBIsDataBaseReady() == false) return false;

    if (DBResultsNotNull() == false) return false;

    record = mysql_fetch_row(m_MySQLRes);
    if (record == NULL) return false;

    return true;
}

bool DataBase::DBResultsNotNull() {
    if (m_MySQLRes == NULL) {
        return false;
    }

    return true;
}
