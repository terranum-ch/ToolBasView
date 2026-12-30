/***************************************************************************
 columntype.h
 Change the type of a column and keep its other attributes
 ***************************************************************************/
#ifndef _COLUMNTYPE_H
#define _COLUMNTYPE_H

// For compilers that support precompilation, includes "wx/wx.h".
#include "wx/wxprec.h"

// Include wxWidgets' headers
#ifndef WX_PRECOMP
#include <wx/wx.h>
#endif

class DataBase;

/// Change the type of a column (e.g. "VARCHAR(20)"). MODIFY COLUMN resets everything which isn't specified: NOT NULL,
/// default value, auto increment, character set, comment, check, etc. are specified again. Fails without changing the
/// column if they aren't supported by the new type.
bool ChangeColumnType(DataBase& database, const wxString& table, const wxString& column, const wxString& type);

#endif
