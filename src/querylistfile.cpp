#include "querylistfile.h"

#include <wx/txtstrm.h>

const wxString NEW_LINE_MARK = "###";

/// Names are on one line and can't contain the separator.
static wxString CleanName(const wxString& name) {
    wxString clean_name(name);
    clean_name.Replace("\t", " ");
    clean_name.Replace("\r", " ");
    clean_name.Replace("\n", " ");
    return clean_name;
}

wxString QueryListFile::ToLine(const QueryListEntry& entry, const wxString& parent_name) {
    // support multi-line query, whatever the end of line. Tabs are allowed: the query is the last field.
    wxString query(entry.query);
    query.Replace("\r\n", "\n");
    query.Replace("\r", "\n");
    query.Replace("\n", NEW_LINE_MARK);

    wxString line = CleanName(parent_name);
    line << "\t" << CleanName(entry.name) << "\t" << (entry.is_query ? 1 : 0) << "\t" << (entry.is_expanded ? 1 : 0)
         << "\t" << query << "\n";
    return line;
}

std::vector<QueryListEntry> QueryListFile::Read(wxInputStream& stream) {
    std::vector<QueryListEntry> entries;
    wxTextInputStream text_stream(stream);

    while (stream.IsOk() && !stream.Eof()) {
        wxString line = text_stream.ReadLine();
        if (line.IsEmpty()) {
            continue;
        }

        // the four first fields, the remaining text is the query (may contain tabs)
        wxString fields[4];
        bool is_valid = true;
        for (wxString& field : fields) {
            int position = line.Find('\t');
            if (position == wxNOT_FOUND) {
                is_valid = false;
                break;
            }
            field = line.Left(position);
            line = line.Mid(position + 1);
        }
        if (!is_valid) {
            wxLogWarning(_("Incorrect data found while loading query list! skipping"));
            continue;
        }

        QueryListEntry entry;
        entry.name = fields[1];
        entry.is_query = fields[2] == "1";
        entry.is_expanded = fields[3] == "1";
        if (entry.is_query) {
            entry.query = line;
            entry.query.Replace(NEW_LINE_MARK, "\n");
        }

        // The parent is the previous item or one of its ancestors
        const wxString& parent_name = fields[0];
        if (!parent_name.IsEmpty()) {
            int parent = static_cast<int>(entries.size()) - 1;
            while (parent != wxNOT_FOUND && (entries[parent].is_query || entries[parent].name != parent_name)) {
                parent = entries[parent].parent;
            }
            if (parent == wxNOT_FOUND) {
                wxLogWarning(_("Parent not found for: '%s', using Root"), entry.name);
            }
            entry.parent = parent;
        }
        entries.push_back(entry);
    }
    return entries;
}
