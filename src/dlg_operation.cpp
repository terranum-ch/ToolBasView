/*!
@file dlg_operation.cpp
@brief   code of all dialogs class
@author Lucien Schreiber (c) CREALP 2007
*/

#include "dlg_operation.h"

#include <wx/dirdlg.h>
#include <wx/filename.h>

#include "dialogs.h"

//----------------------------------------------------------------------------
// NEWDBASE_OP2
//----------------------------------------------------------------------------
BEGIN_EVENT_TABLE(NEWDBASE_OP2, wxDialog)
EVT_BUTTON(wxID_OK, NEWDBASE_OP2::OnOk)
EVT_BUTTON(wxID_CANCEL, NEWDBASE_OP2::OnCancel)
EVT_BUTTON(ID_BTN_CHOOSE_PATH, NEWDBASE_OP2::OnDisplayDirectory)
END_EVENT_TABLE()

NEWDBASE_OP2::NEWDBASE_OP2(wxWindow* parent, wxWindowID id, const wxString& title, const wxPoint& position,
                           const wxSize& size, long style)
    : wxDialog(parent, id, title, position, size, style) {
    NEWDBASE(this, TRUE);
}

// NEWDBASE_OP2::~NEWDBASE_OP2()
//{
// }

bool NEWDBASE_OP2::TransferDataFromWindow() {
    // function called automatically if user click ok...
    wxTextCtrl* myPathCtrl = (wxTextCtrl*)FindWindow(ID_TXT_DB_PATH);
    wxTextCtrl* myNameCtrl = (wxTextCtrl*)FindWindow(ID_TXT_DB_NAME);

    m_DLG_DB_PATH = myPathCtrl->GetValue();
    m_DLG_DB_NAME = myNameCtrl->GetValue();
    return TRUE;
}

void NEWDBASE_OP2::OnOk(wxCommandEvent& event) {
    if (TransferDataFromWindow()) {
        wxFileName myFileName(m_DLG_DB_PATH, wxEmptyString);
        if (myFileName.DirExists() && !m_DLG_DB_NAME.IsEmpty()) {
            event.Skip();
        } else
            wxMessageBox(_("Please fill the database Path and Name\nN.B. The database path must exist"), _("Error"),
                         wxICON_ERROR | wxOK);
    }
}

void NEWDBASE_OP2::OnCancel(wxCommandEvent& event) {
    event.Skip();
}

void NEWDBASE_OP2::OnDisplayDirectory(wxCommandEvent& event) {
    const wxString dir = wxDirSelector(_("Select a path for the new database"));
    if (!dir.IsEmpty()) {
        ((wxTextCtrl*)FindWindow(ID_TXT_DB_PATH))->SetValue(dir);
    }
}
