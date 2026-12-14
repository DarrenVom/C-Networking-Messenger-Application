///////////////////////////////////////////////////////////////////////////
// C++ code generated with wxFormBuilder (version 4.2.1-52-g73f12a06)
// http://www.wxformbuilder.org/
#include "GUIFrame.h"

///////////////////////////////////////////////////////////////////////////

Frame::Frame( wxWindow* parent, wxWindowID id, const wxString& title, const wxPoint& pos, const wxSize& size, long style ) : wxFrame( parent, id, title, pos, size, style )
{
	this->SetSizeHints( wxDefaultSize, wxDefaultSize );

	wxBoxSizer* bMainHorizontal;
	bMainHorizontal = new wxBoxSizer( wxHORIZONTAL );

	m_panelTree = new wxPanel( this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL );
	wxBoxSizer* bSizerTree;
	bSizerTree = new wxBoxSizer( wxVERTICAL );

	m_treeCtrl2 = new wxTreeCtrl( m_panelTree, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxTR_EDIT_LABELS|wxTR_HAS_BUTTONS|wxTR_HIDE_ROOT|wxTR_NO_LINES|wxTR_SINGLE );
	bSizerTree->Add( m_treeCtrl2, 1, wxEXPAND, 5 );

	wxBoxSizer* bSizer12;
	bSizer12 = new wxBoxSizer( wxHORIZONTAL );

	m_connectButton = new wxButton( m_panelTree, wxID_ANY, _("Connect"), wxDefaultPosition, wxDefaultSize, 0);
	m_hostButton = new wxButton( m_panelTree, wxID_ANY, _("Host"), wxDefaultPosition, wxDefaultSize,  0 );
	bSizer12->Add( m_connectButton, 1, wxALIGN_CENTER|wxALL, 5 );
	bSizer12->Add( m_hostButton, 1, wxALIGN_CENTER|wxALL, 5 );

	m_disconnectButton = new wxButton( m_panelTree, wxID_ANY, _("m_disconnectButton"), wxDefaultPosition, wxDefaultSize, 0 );
	m_disconnectButton->Hide();

	bSizer12->Add( m_disconnectButton, 1, wxALIGN_CENTER|wxALL, 5 );


	bSizerTree->Add( bSizer12, 0, wxEXPAND, 5 );

	wxBoxSizer* bSizer81;
	bSizer81 = new wxBoxSizer( wxHORIZONTAL );

	m_addConnection = new wxButton( m_panelTree, wxID_ANY, _("+"), wxDefaultPosition, wxDefaultSize, 0 );
	bSizer81->Add( m_addConnection, 1, wxALL, 5 );

	m_removeConnection = new wxButton( m_panelTree, wxID_ANY, _("-"), wxDefaultPosition, wxDefaultSize, 0 );
	bSizer81->Add( m_removeConnection, 1, wxALL, 5 );


	bSizerTree->Add( bSizer81, 0, wxEXPAND, 5 );


	m_panelTree->SetSizer( bSizerTree );
	m_panelTree->Layout();
	bSizerTree->Fit( m_panelTree );
	bMainHorizontal->Add( m_panelTree, 1, wxEXPAND | wxALL, 5 );

	m_panelVideoArea = new wxPanel( this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL );
	m_panelVideoArea->Hide();

	wxBoxSizer* bSizerVideo;
	bSizerVideo = new wxBoxSizer( wxVERTICAL );

	m_panelVideoCanvas = new wxPanel( m_panelVideoArea, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL );
	m_panelVideoCanvas->SetBackgroundColour( wxColour( 51, 51, 51 ) );

	bSizerVideo->Add( m_panelVideoCanvas, 1, wxEXPAND, 5 );

	wxBoxSizer* bSizer5;
	bSizer5 = new wxBoxSizer( wxHORIZONTAL );

	m_muteMicrophone = new wxButton( m_panelVideoArea, wxID_ANY, _("MyButton"), wxDefaultPosition, wxDefaultSize, 0 );
	bSizer5->Add( m_muteMicrophone, 0, wxALL, 5 );

	m_endStream = new wxButton( m_panelVideoArea, wxID_ANY, _("MyButton"), wxDefaultPosition, wxDefaultSize, 0 );
	bSizer5->Add( m_endStream, 0, wxALL, 5 );

	m_toggleCamera = new wxButton( m_panelVideoArea, wxID_ANY, _("MyButton"), wxDefaultPosition, wxDefaultSize, 0 );
	bSizer5->Add( m_toggleCamera, 0, wxALL, 5 );

	m_FPS = new wxStaticText( m_panelVideoArea, wxID_ANY, _("MyLabel"), wxDefaultPosition, wxDefaultSize, 0 );
	m_FPS->Wrap( -1 );
	bSizer5->Add( m_FPS, 0, wxALL, 5 );

	m_Speed = new wxStaticText( m_panelVideoArea, wxID_ANY, _("MyLabel"), wxDefaultPosition, wxDefaultSize, 0 );
	m_Speed->Wrap( -1 );
	bSizer5->Add( m_Speed, 0, wxALL, 5 );


	bSizerVideo->Add( bSizer5, 0, wxEXPAND, 5 );


	m_panelVideoArea->SetSizer( bSizerVideo );
	m_panelVideoArea->Layout();
	bSizerVideo->Fit( m_panelVideoArea );
	bMainHorizontal->Add( m_panelVideoArea, 2, wxEXPAND, 5 );

	m_panelMessaging = new wxPanel( this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL );
	wxBoxSizer* bSizerChat;
	bSizerChat = new wxBoxSizer( wxVERTICAL );

	wxBoxSizer* b_chatHeader;
	b_chatHeader = new wxBoxSizer( wxHORIZONTAL );

	m_chatTarget = new wxTextCtrl( m_panelMessaging, wxID_ANY, _(""), wxDefaultPosition, wxDefaultSize, wxHSCROLL);
	m_chatTarget->SetEditable(false);
	b_chatHeader->Add( m_chatTarget, 1, wxALIGN_CENTER_VERTICAL|wxALL, 5 );

	m_toggleVideo = new wxButton( m_panelMessaging, wxID_ANY, _("Start Video"), wxDefaultPosition, wxDefaultSize, 0 );
	b_chatHeader->Add( m_toggleVideo, 0, wxALL, 5 );


	bSizerChat->Add( b_chatHeader, 0, wxEXPAND, 5 );

	m_chatHistory = new wxTextCtrl( m_panelMessaging, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_MULTILINE|wxTE_READONLY );
	bSizerChat->Add( m_chatHistory, 1, wxEXPAND|wxLEFT|wxRIGHT, 5 );

	wxBoxSizer* bSizer8;
	bSizer8 = new wxBoxSizer( wxHORIZONTAL );

	m_textMessage = new wxTextCtrl( m_panelMessaging, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER );
	bSizer8->Add( m_textMessage, 1, wxALL|wxEXPAND, 5 );

	m_Send = new wxButton( m_panelMessaging, wxID_ANY, _("Send"), wxDefaultPosition, wxDefaultSize, 0 );
	bSizer8->Add( m_Send, 0, wxALL, 5 );


	bSizerChat->Add( bSizer8, 0, wxEXPAND, 5 );


	m_panelMessaging->SetSizer( bSizerChat );
	m_panelMessaging->Layout();
	bSizerChat->Fit( m_panelMessaging );
	bMainHorizontal->Add( m_panelMessaging, 1, wxEXPAND, 5 );


	this->SetSizer( bMainHorizontal );
	this->Layout();

	this->Centre( wxBOTH );
}

Frame::~Frame()
{
}
