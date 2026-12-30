/*!
    @file dialogs.h
    @brief definition of ressources dialogs
    @author Lucien Schreiber (c) CREALP 2007
*/

#ifndef __dialogs_H__
#define __dialogs_H__

#if defined(__GNUG__) && !defined(NO_GCC_PRAGMA)
#pragma interface "dialogs.h"
#endif

#ifndef WX_PRECOMP
#include <wx/wx.h>
#endif

#include <wx/grid.h>
#include <wx/image.h>
#include <wx/listctrl.h>
#include <wx/notebook.h>
#include <wx/spinbutt.h>
#include <wx/spinctrl.h>
#include <wx/splitter.h>
#include <wx/statline.h>
#include <wx/tglbtn.h>
#include <wx/toolbar.h>
#include <wx/treectrl.h>

const int ID_TEXT2 = 10007;
const int ID_TXT_DB_PATH = 10008;
const int ID_BTN_CHOOSE_PATH = 10009;
const int ID_TXT_DB_NAME = 10010;
wxSizer* NEWDBASE(wxWindow* parent, bool call_fit = TRUE, bool set_sizer = TRUE);

#endif
