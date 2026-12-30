/***************************************************************************
 textimport.cpp
 Import of SQL scripts and tab separated text files
 ***************************************************************************/
#include "textimport.h"

#include <wx/buffer.h>
#include <wx/convauto.h>
#include <wx/file.h>
#include <wx/tokenzr.h>

#include <algorithm>
#include <string>

#include "database.h"

bool TextImport::ReadFile(const wxString& filename, wxString& text) {
    text.Clear();
    wxFile file;
    wxMemoryBuffer buffer;
    if (file.Open(filename)) {
        const size_t size = file.Length();
        if (file.Read(buffer.GetWriteBuf(size), size) == static_cast<ssize_t>(size)) {
            buffer.UngetWriteBuf(size);
        }
    }
    if (!file.IsOpened() || buffer.GetDataLen() != static_cast<size_t>(file.Length())) {
        wxLogError(_("Opening file: '%s' failed!"), filename);
        return false;
    }

    const char* data = static_cast<const char*>(buffer.GetData());
    const size_t size = buffer.GetDataLen();
    if (size == 0) {
        return true;
    }

    // UTF-8 or Unicode with BOM. The conversion returns an empty text if it fails.
    text = wxString(data, wxConvAuto(wxFONTENCODING_UTF8), size);
    if (text.IsEmpty()) {
        text = wxString(data, wxCSConv("windows-1252"), size);
    }
    if (text.IsEmpty()) {
        wxLogError(_("Unknown encoding for the file: '%s'"), filename);
        return false;
    }
    return true;
}

wxArrayString TextImport::SplitSQL(const wxString& script) {
    const std::wstring text = script.ToStdWstring();
    const size_t size = text.size();
    wxArrayString statements;
    std::wstring statement;

    auto add_statement = [&]() {
        wxString trimmed(statement);
        trimmed.Trim(true).Trim(false);
        if (!trimmed.IsEmpty()) {
            statements.Add(trimmed);
        }
        statement.clear();
    };

    size_t i = 0;
    while (i < size) {
        const wchar_t c = text[i];
        const wchar_t next = i + 1 < size ? text[i + 1] : L'\0';

        // text or quoted name: copied up to the closing quote (a doubled quote starts a new text)
        if (c == L'\'' || c == L'"' || c == L'`') {
            size_t end = i + 1;
            while (end < size && text[end] != c) {
                end += (text[end] == L'\\' && c != L'`') ? 2 : 1;
            }
            end = std::min(end + 1, size);
            statement.append(text, i, end - i);
            i = end;
            continue;
        }

        // comment up to the end of the line. MySQL needs a space after --, except here at the start of a line
        const bool line_start = i == 0 || text[i - 1] == L'\n' || text[i - 1] == L'\r';
        if (c == L'#' || (c == L'-' && next == L'-' && (line_start || i + 2 >= size || text[i + 2] <= L' '))) {
            while (i < size && text[i] != L'\n' && text[i] != L'\r') {
                i++;
            }
            continue;
        }

        if (c == L'/' && next == L'*') {
            size_t end = text.find(L"*/", i + 2);
            end = end == std::wstring::npos ? size : end + 2;
            if (text.compare(i + 2, 1, L"!") == 0 || text.compare(i + 2, 2, L"M!") == 0) {
                statement.append(text, i, end - i);
            } else {
                statement += L' ';
            }
            i = end;
            continue;
        }

        if (c == L';') {
            add_statement();
        } else {
            statement += c;
        }
        i++;
    }
    add_statement();
    return statements;
}

bool TextImport::ImportTXT(DataBase& database, const wxString& tablename, const wxString& text, Result& result) {
    result = Result();
    wxString content(text);
    content.Replace("\r\n", "\n");
    content.Replace("\r", "\n");

    const wxArrayString lines = wxStringTokenize(content, "\n", wxTOKEN_RET_EMPTY);
    if (lines.IsEmpty() || lines[0].IsEmpty()) {
        wxLogError(_("Nothing to import!"));
        return false;
    }

    size_t max_length = 0;
    for (const wxString& line : lines) {
        max_length = std::max(max_length, line.length());
    }

    // the size of a row is limited to 65535 bytes: 21 columns VARCHAR(1000) in utf8. TEXT is stored elsewhere.
    const wxArrayString columns = wxStringTokenize(lines[0], "\t", wxTOKEN_RET_EMPTY_ALL);
    wxString type = "VARCHAR(1000)";
    if (max_length > 21000) {
        type = "LONGTEXT";
    } else if (columns.GetCount() > 21 || max_length > 1000) {
        type = "TEXT";
    }

    const wxString table = DataBase::DataBaseQuoteName(tablename);
    wxString query;
    for (size_t i = 0; i < columns.GetCount(); i++) {
        const wxString name = columns[i].IsEmpty() ? wxString::Format("column_%zu", i + 1) : columns[i];
        query << (i == 0 ? "" : ",") << DataBase::DataBaseQuoteName(name) << " " << type << " NULL DEFAULT NULL";
    }
    query = "CREATE TABLE " + table + " (" + query + ") ENGINE=MyISAM DEFAULT CHARSET=utf8";
    if (!database.DataBaseQueryNoResults(query)) {
        wxLogMessage(query);
        wxLogError(_("Error creating table for storing TXT file content"));
        return false;
    }

    for (size_t l = 1; l < lines.GetCount(); l++) {
        if (lines[l].IsEmpty()) {
            result.skipped++;
            continue;
        }

        // the last columns may be missing
        wxArrayString values = wxStringTokenize(lines[l], "\t", wxTOKEN_RET_EMPTY_ALL);
        while (values.GetCount() < columns.GetCount()) {
            values.Add(wxEmptyString);
        }

        query = "INSERT INTO " + table + " VALUES (";
        for (size_t i = 0; i < values.GetCount(); i++) {
            query << (i == 0 ? "" : ",")
                  << (values[i].IsEmpty() ? wxString("NULL") : DataBase::DataBaseQuoteValue(values[i]));
        }
        query << ")";
        if (database.DataBaseQueryNoResults(query)) {
            result.imported++;
            continue;
        }

        wxLogError(_("Line %zu not imported"), l + 1);
        if (++result.errors >= 10) {
            wxLogError(_("Too many errors, import stopped"));
            break;
        }
    }
    return true;
}
