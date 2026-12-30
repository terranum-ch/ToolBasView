/*!
@file dlg_operation.h
@brief   definition of all dialogs class
@author Lucien Schreiber (c) CREALP 2007
*/

#ifndef __DLG_OPERATION_H__
#define __DLG_OPERATION_H__

#include "wx/wxprec.h"
#ifndef WX_PRECOMP
#include <wx/wx.h>
#endif

//----------------------------------------------------------------------------
// NEWDBASE_OP2
//----------------------------------------------------------------------------
class NEWDBASE_OP2 : public wxDialog {
  public:
    // constructors and destructors
    NEWDBASE_OP2(wxWindow* parent, wxWindowID id, const wxString& title, const wxPoint& pos = wxDefaultPosition,
                 const wxSize& size = wxDefaultSize, long style = wxDEFAULT_DIALOG_STYLE);
    // virtual ~NEWDBASE_OP2();

    virtual bool TransferDataFromWindow();

    wxString m_DLG_DB_NAME;
    wxString m_DLG_DB_PATH;

  private:
    void OnOk(wxCommandEvent& event);
    void OnCancel(wxCommandEvent& event);
    void OnDisplayDirectory(wxCommandEvent& event);

  private:
    DECLARE_EVENT_TABLE()
};

#endif
