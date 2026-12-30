/***************************************************************************
 databaseresult.cpp

 -------------------
 copyright            : (C) 2010 CREALP Lucien Schreiber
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

#include "databaseresult.h"

DataBaseResult::DataBaseResult() {
    m_ResultSet = NULL;
    m_RowIndex = wxNOT_FOUND;
    m_RowLengths.Clear();
    m_Row = NULL;
    m_Field = NULL;
}

void DataBaseResult::Create(MYSQL_RES* results) {
    Clear();
    m_ResultSet = results;
    if (m_ResultSet != NULL) {
        m_Field = mysql_fetch_fields(m_ResultSet);
    }
}

void DataBaseResult::Clear() {
    if (m_ResultSet != NULL) {
        mysql_free_result(m_ResultSet);
    }
    m_ResultSet = NULL;
    m_RowIndex = wxNOT_FOUND;
    m_RowLengths.Clear();
    m_Row = NULL;
    m_Field = NULL;
}

DataBaseResult::~DataBaseResult() {
    Clear();
}

bool DataBaseResult::HasResults() {
    return m_ResultSet != NULL && GetRowCount() > 0;
}

int DataBaseResult::GetColCount() {
    if (m_ResultSet == NULL) {
        wxLogError(_("Result set not inited or not valid"));
        return wxNOT_FOUND;
    }

    return mysql_num_fields(m_ResultSet);
}

long DataBaseResult::GetRowCount() {
    if (m_ResultSet == NULL) {
        wxLogError(_("Result set not inited or not valid"));
        return wxNOT_FOUND;
    }

    return mysql_num_rows(m_ResultSet);
}

bool DataBaseResult::GetColName(wxArrayString& fields) {
    fields.Clear();
    if (m_ResultSet == NULL) {
        wxLogError(_("Result set not inited or not valid"));
        return false;
    }

    int num_fields = GetColCount();
    wxASSERT(num_fields != wxNOT_FOUND);

    MYSQL_FIELD* pfields = mysql_fetch_fields(m_ResultSet);
    wxASSERT(pfields != NULL);
    for (int i = 0; i < num_fields; i++) {
        fields.Add(wxString(pfields[i].name, wxConvUTF8));
    }

    return true;
}

bool DataBaseResult::GetValue(int col, wxString& value) {
    if (m_ResultSet == NULL) {
        wxLogError(_("Result set not inited or not valid"));
        return false;
    }

    if (IsRowOk() == false) {
        wxLogError(_("No data to retrive"));
        return false;
    }

    wxASSERT(m_Row);
    wxASSERT(col >= 0 && col < GetColCount());

    value = wxString(m_Row[col], wxConvUTF8);
    return true;
}

bool DataBaseResult::GetValue(int col, long& value) {
    wxString myValue = wxEmptyString;
    if (GetValue(col, myValue) == false) {
        return false;
    }

    if (myValue.ToLong(&value) == false) {
        wxLogError(_("Error converting '%s' to long"), myValue.c_str());
        return false;
    }

    return true;
}

bool DataBaseResult::GetSQLValue(int col, wxString& value) {
    value = "NULL";
    if (m_ResultSet == NULL || IsRowOk() == false) {
        wxLogError(_("No data to retrive"));
        return false;
    }

    if (m_Row[col] == NULL) {
        return true;
    }

    const unsigned long length = mysql_fetch_lengths(m_ResultSet)[col];
    const MYSQL_FIELD& field = m_Field[col];
    bool is_binary = false;
    switch (field.type) {
        case MYSQL_TYPE_BIT:
        case MYSQL_TYPE_GEOMETRY:
            is_binary = true;
            break;
        case MYSQL_TYPE_STRING:
        case MYSQL_TYPE_VAR_STRING:
        case MYSQL_TYPE_TINY_BLOB:
        case MYSQL_TYPE_BLOB:
        case MYSQL_TYPE_MEDIUM_BLOB:
        case MYSQL_TYPE_LONG_BLOB:
            is_binary = field.charsetnr == 63;  // BINARY, VARBINARY and BLOB, not the texts
            break;
        default:
            break;
    }

    if (is_binary && length > 0) {
        static const char digits[] = "0123456789ABCDEF";
        std::string hexa = "0x";
        hexa.reserve(length * 2 + 2);
        for (unsigned long i = 0; i < length; i++) {
            const unsigned char c = m_Row[col][i];
            hexa += digits[c >> 4];
            hexa += digits[c & 0x0F];
        }
        value = wxString::FromAscii(hexa.c_str());
    } else if (IsNumField(col)) {
        value = wxString::FromAscii(m_Row[col]);
    } else {
        value = DataBase::DataBaseQuoteValue(wxString::FromUTF8(m_Row[col], length));
    }
    return true;
}

bool DataBaseResult::_GetRowLength() {
    wxASSERT(m_ResultSet);

    // if length was allready computed
    if (m_RowLengths.GetCount() > 0) {
        return true;
    }

    // if length wasn't computed
    unsigned long* myLengths = mysql_fetch_lengths(m_ResultSet);
    wxASSERT(myLengths != NULL);

    for (int i = 0; i < GetColCount(); i++) {
        m_RowLengths.Add(myLengths[i]);
    }
    return true;
}

bool DataBaseResult::GetValue(int col, OGRGeometry** geometry) {
    if (m_ResultSet == NULL) {
        wxLogError(_("Result set not inited or not valid"));
        return false;
    }

    if (IsRowOk() == false) {
        wxLogError(_("No data to retrive"));
        return false;
    }

    // compute lengths is buggy
    //_GetRowLength();
    // wxASSERT(m_RowLengths.GetCount() > 0);

    // Use SELECT AsWKB(OBJECT_GEOMETRY) queries
    unsigned char* myChar = ((unsigned char*)m_Row[col]);
    OGRErr myError = OGRGeometryFactory::createFromWkb(myChar, NULL, geometry, -1);
    switch (myError) {
        case OGRERR_NOT_ENOUGH_DATA:
            wxLogMessage(_("Not enough data for creating geometry"));
            break;

        case OGRERR_UNSUPPORTED_GEOMETRY_TYPE:
            wxLogMessage(_("Unsupported geometry"));
            break;

        case OGRERR_CORRUPT_DATA:
            wxLogMessage(_("Corrupted data returned"));
            break;

        default:
            break;
    }

    return true;
}

bool DataBaseResult::IsNumField(int col) {
    wxASSERT(m_Field);
    return IS_NUM(m_Field[col].type);
}

bool DataBaseResult::IsTextField(int col) {
    wxASSERT(m_Field);

    if (m_Field[col].type == MYSQL_TYPE_VAR_STRING || m_Field[col].type == MYSQL_TYPE_STRING) {
        return true;
    }
    return false;
}

bool DataBaseResult::IsGeomField(int col) {
    if (m_Field[col].type == MYSQL_TYPE_GEOMETRY) {
        return true;
    }
    return false;
}

bool DataBaseResult::NextRow() {
    if (m_ResultSet == NULL) {
        wxLogError(_("Result set not inited or not valid"));
        return false;
    }

    m_Row = mysql_fetch_row(m_ResultSet);

    if (!m_Row) {
        return false;
    }

    m_RowIndex++;

    return true;
}

bool DataBaseResult::IsRowOk() {
    if (m_RowIndex == wxNOT_FOUND) {
        wxLogError(_("Move to first row using NextRow()"));
        return false;
    }

    if (!m_Row) {
        return false;
    }

    return true;
}

bool DataBaseResult::GotoRow(long row) {
    if (row >= (signed)mysql_num_rows(m_ResultSet)) {
        wxLogError(_("Row: %ld is outside the resultset!"), row);
        return false;
    }

    mysql_data_seek(m_ResultSet, row);
    return true;
}
