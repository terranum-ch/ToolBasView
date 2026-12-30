/***************************************************************************
 columntype.cpp
 Change the type of a column and keep its other attributes
 ***************************************************************************/
#include "columntype.h"

#include "database.h"
#include "databaseresult.h"

bool ChangeColumnType(DataBase& database, const wxString& table, const wxString& column, const wxString& type) {
    // the default value is a SQL expression, "NULL" included. It is empty for the columns without default value.
    const wxString filter = " WHERE TABLE_NAME = " + DataBase::DataBaseQuoteValue(table);
    if (!database.DataBaseQuery(
            "SELECT IS_NULLABLE, IFNULL(CONCAT(' DEFAULT ', COLUMN_DEFAULT), ''), EXTRA, "
            "COLUMN_COMMENT, IS_GENERATED, IFNULL(CHARACTER_SET_NAME, ''), "
            "IFNULL(COLLATION_NAME, '') FROM information_schema.COLUMNS" +
            filter + " AND TABLE_SCHEMA = DATABASE() AND COLUMN_NAME = " + DataBase::DataBaseQuoteValue(column))) {
        return false;
    }
    wxArrayString attributes;
    const bool is_found = database.DataBaseHasResults() && database.DataBaseGetNextResult(attributes);
    database.DataBaseClearResults();
    if (!is_found) {
        wxLogError(_("Column '%s' not found in the table '%s'"), column, table);
        return false;
    }
    if (attributes[4] == "ALWAYS") {
        wxLogError(_("The type of '%s' can't be changed, this column is computed from other ones"), column);
        return false;
    }

    // a check defined for the column has the name of the column
    if (!database.DataBaseQuery("SELECT CHECK_CLAUSE FROM information_schema.CHECK_CONSTRAINTS" + filter +
                                " AND CONSTRAINT_SCHEMA = DATABASE() AND LEVEL = 'Column' AND CONSTRAINT_NAME = " +
                                DataBase::DataBaseQuoteValue(column))) {
        return false;
    }
    wxString check;
    if (database.DataBaseHasResults()) {
        database.DataBaseGetNextResult(check);
        database.DataBaseClearResults();
    }

    wxString definition = type;
    const wxString upper_type = type.Upper();
    if (!attributes[5].IsEmpty() && upper_type.Contains("CHAR") && !upper_type.Contains("CHARACTER SET") &&
        !upper_type.Contains("COLLATE")) {
        definition << " CHARACTER SET " << attributes[5] << " COLLATE " << attributes[6];
    }
    definition << (attributes[0] == "NO" ? " NOT NULL" : " NULL") << attributes[1];

    // e.g. "auto_increment" or "on update current_timestamp(), INVISIBLE"
    wxString extra = attributes[2];
    extra.Replace(", ", " ");
    definition << " " << extra;
    if (!attributes[3].IsEmpty()) {
        definition << " COMMENT " << DataBase::DataBaseQuoteValue(attributes[3]);
    }
    if (!check.IsEmpty()) {
        definition << " CHECK (" << check << ")";
    }

    const wxString query = "ALTER TABLE " + DataBase::DataBaseQuoteName(table) + " MODIFY COLUMN " +
                           DataBase::DataBaseQuoteName(column) + " " + definition;
    if (!database.DataBaseQueryNoResults(query)) {
        wxLogError(_("Changing columns type failed!"));
        wxLogError("%s", query);
        return false;
    }
    return true;
}
