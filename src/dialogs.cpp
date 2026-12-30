/*!
    @file dialogs.h
    @brief code of ressources dialogs
    @author Lucien Schreiber (c) CREALP 2007
*/

#if defined(__GNUG__) && !defined(NO_GCC_PRAGMA)
#pragma implementation "../include/dialogs.h"
#endif

// For compilers that support precompilation
#include "wx/wxprec.h"

#ifdef __BORLANDC__
#pragma hdrstop
#endif

// Include private header
#include "dialogs.h"

// Implement window functions

wxSizer* NEWDBASE(wxWindow* parent, bool call_fit, bool set_sizer) {
    wxBoxSizer* item0 = new wxBoxSizer(wxVERTICAL);

    wxStaticBox* item2 = new wxStaticBox(parent, -1, _("New database properties"));
    wxStaticBoxSizer* item1 = new wxStaticBoxSizer(item2, wxHORIZONTAL);

    wxFlexGridSizer* item3 = new wxFlexGridSizer(3, 0, 0);
    item3->AddGrowableCol(1);

    wxStaticText* item4 = new wxStaticText(parent, ID_TEXT2, _("Path :"), wxDefaultPosition, wxDefaultSize, 0);
    item3->Add(item4, 0, wxALIGN_CENTER | wxALL, 5);

    wxTextCtrl* item5 = new wxTextCtrl(parent, ID_TXT_DB_PATH, wxT(""), wxDefaultPosition, wxDefaultSize, 0);
    item3->Add(item5, 0, wxGROW | wxALL, 5);

    wxButton* item6 = new wxButton(parent, ID_BTN_CHOOSE_PATH, _("..."), wxDefaultPosition, wxSize(40, -1), 0);
    item3->Add(item6, 0, wxGROW | wxALL, 5);

    wxStaticText* item7 = new wxStaticText(parent, ID_TEXT2, _("Name"), wxDefaultPosition, wxDefaultSize, 0);
    item3->Add(item7, 0, wxALIGN_CENTER | wxALL, 5);

    wxTextCtrl* item8 = new wxTextCtrl(parent, ID_TXT_DB_NAME, wxT(""), wxDefaultPosition, wxSize(300, -1), 0);
    item3->Add(item8, 0, wxGROW | wxALL, 5);

    item1->Add(item3, 0, wxALIGN_CENTER | wxALL, 5);

    item0->Add(item1, 0, wxALIGN_CENTER | wxALL, 5);

    wxBoxSizer* item9 = new wxBoxSizer(wxHORIZONTAL);

    wxButton* item10 = new wxButton(parent, wxID_OK, _("Create"), wxDefaultPosition, wxDefaultSize, 0);
    item10->SetDefault();
    item9->Add(item10, 0, wxALIGN_CENTER | wxALL, 5);

    wxButton* item11 = new wxButton(parent, wxID_CANCEL, _("Cancel"), wxDefaultPosition, wxDefaultSize, 0);
    item9->Add(item11, 0, wxALIGN_CENTER | wxALL, 5);

    item0->Add(item9, 0, wxALIGN_RIGHT | wxALL, 5);

    if (set_sizer) {
        parent->SetSizer(item0);
        if (call_fit) item0->SetSizeHints(parent);
    }

    return item0;
}
