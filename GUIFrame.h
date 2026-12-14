///////////////////////////////////////////////////////////////////////////
// C++ code generated with wxFormBuilder (version 4.2.1-52-g73f12a06)
// http://www.wxformbuilder.org/
//
// PLEASE DO *NOT* EDIT THIS FILE!
///////////////////////////////////////////////////////////////////////////

#pragma once

#include <wx/artprov.h>
#include <wx/xrc/xmlres.h>
#include <wx/intl.h>
#include <wx/treectrl.h>
#include <wx/gdicmn.h>
#include <wx/font.h>
#include <wx/colour.h>
#include <wx/settings.h>
#include <wx/string.h>
#include <wx/button.h>
#include <wx/bitmap.h>
#include <wx/image.h>
#include <wx/icon.h>
#include <wx/sizer.h>
#include <wx/panel.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>
#include <wx/frame.h>
#include <wx/wx.h>

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class Frame
///////////////////////////////////////////////////////////////////////////////
class Frame : public wxFrame
{
	private:

	protected:
		wxPanel* m_panelTree;
		wxTreeCtrl* m_treeCtrl2;
		wxButton* m_connectButton;

		wxButton* m_disconnectButton;
		wxButton* m_addConnection;
		wxButton* m_hostButton;
		wxButton* m_removeConnection;
		wxPanel* m_panelVideoArea;
		wxPanel* m_panelVideoCanvas;
		wxButton* m_muteMicrophone;
		wxButton* m_endStream;
		wxButton* m_toggleCamera;
		wxStaticText* m_FPS;
		wxStaticText* m_Speed;
		wxPanel* m_panelMessaging;
		wxTextCtrl* m_chatTarget;
		wxButton* m_toggleVideo;
		wxTextCtrl* m_chatHistory;
		wxTextCtrl* m_textMessage;
		wxButton* m_Send;

	public:

		Frame( wxWindow* parent, wxWindowID id = wxID_ANY, const wxString& title = _("Networking Application"), const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize( 500,300 ), long style = wxDEFAULT_FRAME_STYLE|wxTAB_TRAVERSAL );

		~Frame();

};

