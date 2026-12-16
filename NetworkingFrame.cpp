#include <wx/wx.h>
#include "NetworkingFrame.h"

using boost::asio::ip::tcp;

namespace {
wxWindow* findHostButton(wxWindow* parent) {
    return wxWindow::FindWindowByLabel("Host", parent);
}
}

NetworkingFrame::NetworkingFrame( wxWindow* parent )
:
Frame( parent )
{
    /* This constructor block runs when the object is created. The functions written in this C++ file 
    are linked to events occurring on the widgets. (wxEVT_TREE_SEL_CHANGED, wxEVT_BUTTON, wxEVT_TREE_ITEM_MENU) 
    */

    m_treeCtrl2->AddRoot("Connections");
    m_addConnection->Bind(wxEVT_BUTTON, &NetworkingFrame::addTreeNode, this);
    m_removeConnection->Bind(wxEVT_BUTTON, &NetworkingFrame::removeTreeNode, this);
    m_treeCtrl2->Bind(wxEVT_TREE_SEL_CHANGED, &NetworkingFrame::onTreeItemSelected, this);
    m_treeCtrl2->Bind(wxEVT_TREE_ITEM_MENU, &NetworkingFrame::onTreeItemRightClick, this);
    m_connectButton->Bind(wxEVT_BUTTON, &NetworkingFrame::makeConnection, this);
    if (auto* hostButton = findHostButton(this)) {
        hostButton->Bind(wxEVT_BUTTON, &NetworkingFrame::hostServer, this);
    }

    m_disconnectButton->Bind(wxEVT_BUTTON, &NetworkingFrame::disconnectServer, this);
    localIP = NetworkingFrame::getLocalIPAddress(); 
    m_chatTarget->SetValue("IP:" + localIP + ":8080"); // Your local IP is revealed.
    m_Send->Bind(wxEVT_BUTTON, &NetworkingFrame::sendMessage, this);

    sockets.reserve(64); // reserves 64 seats on the vector. 

    populateTreeFromSaveFiles(); // this function populates the selection tree with past connections.


}

/* This function gets the itemID from the event passed as an argument and assesses whether the 
item ID is valid. It also checks if the itemId of the event is the same as the root item hidden by default. 
Endpoint information is gathered and converted to a string and displayed. The file manipulation class sets
the working directory. Chat history is also cleared to make room for the new working directory information. 

*/
void NetworkingFrame::onTreeItemSelected( wxTreeEvent& event )
    {
        wxTreeItemId itemId = event.GetItem();
        if(!itemId.IsOk() || itemId == m_treeCtrl2->GetRootItem()) return;
        
        //std::string ipPort = m_treeCtrl2->GetItemText(itemId).ToStdString();
        std::string ipPort = getNodeIpPort(itemId).ToStdString();

        m_chatTarget->SetLabel(m_treeCtrl2->GetItemText(itemId)); // displays the target IP and Port
        fileManip.setRoom(ipPort); // sets the directory to pull data related to the IP and Port
        m_chatHistory->Clear(); // the chat history box is cleared to pull information related to IP and port 
        for (const std::string& line : fileManip.loadAllLines()) {
            m_chatHistory->AppendText(wxString::FromUTF8(line) + "\n"); //Chat history is appended to history box. 
        }

    }
/* This function prompts the user to enter the IP and port to host or join. It also assesses the input if it's valid or not.
The IP and Port are extracted from user input and put into their respective variables. The function calls on the file 
manipulative properties of the fileManipulation object to create a folder containing information about nicknames and 
chat history if not already. 
*/

    void NetworkingFrame::addTreeNode(wxCommandEvent& event)
    {
        wxString newNodeText = wxGetTextFromUser("Enter the local IP address of your host.", "Add Node");
        if (!newNodeText.IsEmpty())
        {
            wxTreeItemId rootId = m_treeCtrl2->GetRootItem();
            newNodeText.Trim(true).Trim(false);
            int colonPos = newNodeText.Find(":");
            if (colonPos == wxNOT_FOUND) {
                m_chatHistory->AppendText("Invalid format. Please include a port using 'IP:port' (e.g., 127.0.0.1:8080)\n");
                return;
            }
    
            wxString ipStr = newNodeText.Left(colonPos);
            wxString portStr = newNodeText.Mid(colonPos + 1);

            long port = 0;
            if(!portStr.ToLong(&port) || port < 1 || port > 65535) {
                m_chatHistory->AppendText("Invalid Port Number: " + portStr + "'. Port range: (1-65535)\n");

            }

            wxTreeItemIdValue cookie;
            // this for-loop loops through the children of the tree and checks if the endpoint already exists in the list of connections. 
            for (wxTreeItemId child = m_treeCtrl2->GetFirstChild(rootId, cookie);
                    child.IsOk();
                    child = m_treeCtrl2->GetNextChild(rootId, cookie))
                {
                    if (m_treeCtrl2->GetItemText(child) == newNodeText) {
                        m_treeCtrl2->SelectItem(child);
                        m_chatHistory->AppendText("That IP:Port is already in your connections list.\n");
                        return;
                    }
                }
            // checks to see if a nickname is saved for the endpoint and makes display changes accordingly. 
            std::string savedNickname = fileManip.loadNickname(newNodeText.ToStdString());
            wxString displayLabel = savedNickname.empty()
                ? newNodeText
                : wxString::FromUTF8(savedNickname) + " (" + newNodeText + ")";

            wxTreeItemId addedNode = m_treeCtrl2->AppendItem(rootId, displayLabel, -1, -1, new nodeData(newNodeText));
            m_treeCtrl2->Expand(rootId);
            m_treeCtrl2->SelectItem(addedNode);
            fileManip.makeFolder(newNodeText.ToStdString());
        } 
    }
    // This function removes a selected tree node. 
    void NetworkingFrame::removeTreeNode(wxCommandEvent& event)
    {
        wxTreeItemId selectedItem = m_treeCtrl2->GetSelection();
        if (selectedItem.IsOk() && selectedItem != m_treeCtrl2->GetRootItem())
        {
            m_treeCtrl2->Delete(selectedItem);
        }
        else
        {
            wxMessageBox("Please select a valid node to remove.", "Invalid Selection", wxOK | wxICON_ERROR);
        }
    }
    // This function attempts to make a connection as a client. 
    void NetworkingFrame::makeConnection(wxCommandEvent& event)
    {
        closeConnection();
        // We attempt to get the selected endpoint and store the results in a structured class. 
        connectionInfo serverPortInfo = NetworkingFrame::getSelectedTreeNode();
        if (serverPortInfo.ipPortString.IsEmpty()) {
            m_chatHistory->AppendText("Select a node or valid IPv4 address.\n");
            return;
        };
        if (!m_treeCtrl2->GetSelection().IsOk()) {
            m_chatHistory->AppendText("Select a IPv4 address\n");
            return;
        }
        m_chatHistory->AppendText("Attempting to connect to: " + serverPortInfo.ipPortString + "\n");
        // The directory is set.
        fileManip.setRoom(serverPortInfo.ipPortString.ToStdString());
        // Threads are used to prevent the program from crashing. 
        networkThread = std::thread([this, serverPortInfo]() {
            try {
                // The resolver returns an endpoint object for connection operations. 
                /* io_context is the core execution engine that manages asynchronous networking operations. 
                   It connects your C++ program to the networking hardware on your operating system. 
                */
                boost::asio::ip::tcp::resolver resolver(io_context);
                endpoints = resolver.resolve(serverPortInfo.ipAddress.ToStdString(), std::to_string(serverPortInfo.port));

                // constructs a socket and registers it with io_context so the event loop can monitor incoming and outgoing data.
                // std::make_shared allocates the socket in dynamic memory (heap) and wraps it in a smart pointer.
                // Smart pointers are wrappers around pointers that automatically controls the lifetime of dynamically allocated memory.
                // This means that pointer management is safer and automatically managed. 
                // make_shared makes it so that it is thread safe. Shared_ptr shares ownership of an object and keeps a reference count.
                auto newSocket = std::make_shared<tcp::socket>(io_context);
                // Allows the connection to be set. NewSocket is basically the telephone. Endpoints is the phone number.
                // A socket is a software endpoint that lets two programs communicate over a network. 
                boost::asio::connect(*newSocket, endpoints);

                {
                    // prevents two threads from accessing and modifying the same shared data at the same time. 
                    // std::lock_guard is an automatic wrapper that locks the mutex at creation and unlocks it when it goes out of scope.
                    // prevents the data race bug. 
                    // lock_guard helps manage the lock automatically because it is easy to forget mutex.lock() and mutex.unlock(); 
                    std::lock_guard<std::mutex> lock(socketsMutex);
                    // pushes the newly created socket into the list or vector of sockets. 
                    sockets.push_back(newSocket);
                }
                // schedules a function or lambda to run asynchronously on the main UI/event thread as soon as the current event loop is done.
                // It helps update the graphical user interface from a background networking thread without crashing the program. 
                // GUI frameworks are generally not thread safe. Only the main thread is allowed to modify or update changes to the GUI.
                // This sends a task onto the main UI thread's inbox. 
                CallAfter([this, serverPortInfo]() {
                    m_chatHistory->AppendText("Successfully connected to: " + serverPortInfo.ipPortString + "\n");
                    m_connectButton->Show();
                    m_hostButton->Hide();
                    m_disconnectButton->Show();
                    this->Layout();
            
                });
                // Starts the receiveLoop function 
                receiveLoop(*newSocket);
            }
            catch (std::exception& e) // catches the error and appends the result to m_chatHistory and makes changes to the GUI. 
            {
                std::string err = e.what();
                CallAfter([this, err]() {
                    m_chatHistory->AppendText("Connection failed: " + wxString::FromUTF8(err) + "\n");
                    m_connectButton->Show();
                    if (auto* hostButton = findHostButton(this)) hostButton->Show();
                    m_disconnectButton->Hide();
                    this->Layout(); // updates and recalculates the positions and sizes of child managed by a sizer. 
                });
            }
        });
            

    }
// Starts the hostServer function.
void NetworkingFrame::hostServer(wxCommandEvent& event)
{
    // Starts the closeConnection method before hosting. 
    closeConnection();
    // Creates an object of class connectionInfo and stores important networking information from the getSelectedTreeNode method. 
    connectionInfo serverPortInfo = NetworkingFrame::getSelectedTreeNode();
    // If the object has empty ipPortString, it gathers the information from the getLocalIPAddress method that returns the local IP address.
    if (serverPortInfo.ipPortString.IsEmpty()) {
        serverPortInfo.ipAddress = wxString(NetworkingFrame::getLocalIPAddress());
        // The port is autmatically assigned 8080. 
        serverPortInfo.port = long(8080);
        // combines both IP and Port into one string seperated by ':' character
        serverPortInfo.ipPortString = serverPortInfo.ipAddress + wxString(":8080");
        m_chatHistory->AppendText("Hosting local IP address\n");
    } else {
        m_chatHistory->AppendText("Attempting to host: " + serverPortInfo.ipPortString + "\n");
    }
    // sets the CWD of fileManip to the file related to the IP and Port located in the serverPortInfo object. 
    fileManip.setRoom(serverPortInfo.ipPortString.ToStdString());
    // assigns a lambda to a thread in networkThread with access to the serverPortInfo object. 
    networkThread = std::thread([this, serverPortInfo]() {
        try {
            //creates a endpoint object with internet protocol version 4. 
            tcp::endpoint endpoint(tcp::v4(), serverPortInfo.port);
            // an acceptor object is made to listen and accept incoming network connections from clients. 
            // std::make_unique makes ownership of the smart pointer exclusive meaning that the pointer cannot be copied, but ownership could be transfered. 
            acceptor = std::make_unique<tcp::acceptor>(io_context, endpoint);

            // Makes updates to the graphical user interface; hiding the connect and host buttons and displaying the disconnect button.
            // m_chatHistory box is updated with new information indicating that the user is hosting on the selected IP and port. 
            CallAfter([this, serverPortInfo]() {
                //host
                m_connectButton->Hide();
                
                if (auto* hostButton = findHostButton(this)) hostButton->Hide();
                m_disconnectButton->Show();
                this->Layout();
                m_chatHistory->AppendText("Hosting on IP: " + serverPortInfo.ipPortString + "\n");
            });

            // A conditional while loop that checks if acceptor is open. 
            // If open, new sockets are made for every client that joins. 
            while(acceptor && acceptor->is_open()) {
                // ownership of this smart pointer is shared, meaning that the socket can be copied or accessed among threads. 
                auto newSocket = std::make_shared<tcp::socket>(io_context);
                acceptor->accept(*newSocket);
                std::shared_ptr<tcp::socket> targetSlot = nullptr;
                {
                    // Mutex is created with std::lock_guard wrapper to manage the mutex. 
                    std::lock_guard<std::mutex> lock(socketsMutex);
                    for (auto& existing : sockets) {
                        // If the socket is not open, then any new socket or two-way connection is placed in the empty sockets place. 
                        if(!existing or !existing->is_open()) {
                            existing = newSocket;
                            targetSlot = existing;
                            break;

                        }
                    }
                    // If targetSlot is nullptr and the size of sockets vector is less than 64, newSocket is added in the sockets vector. 
                    if (!targetSlot && sockets.size() < 64) {
                            sockets.push_back(newSocket);
                            // targetSlot is assigned a reference to the last element in the sockets vector. 
                            targetSlot = sockets.back();
                    }
                }
                    // If targetSlot is not a nullptr, m_chatHistory is updated with the following new text.
                  
                    if(targetSlot) {
                        CallAfter([this]() {
                            m_chatHistory->AppendText("A Client has connected!\n");
                        });
                        // the thread is assigned a lambda to start the receiveLoop function with a pointer to targetSlot
                        std::thread([this, targetSlot]() {
                            receiveLoop(*targetSlot);

                        }).detach(); // the main program continues and forgets about the thread, not keeping track of it. The operating system takes over managing the thread until it finishes.
                        // the memory is cleaned up by the operating system when the task is finished. 
                    
                    }
        
            }
        }

        catch (const boost::system::system_error& e)
        {
            bool normalClose = (
                e.code() == boost::asio::error::operation_aborted ||
                e.code() == boost::asio::error::bad_descriptor
            );
            std::string err = e.what();
            CallAfter([this, normalClose, err]() {
                if(!normalClose) {
                    m_chatHistory->AppendText(wxString("Connection failed: ") + wxString::FromUTF8(err.c_str()) + "\n");
                }
                
                m_connectButton->Show();
                if (auto* hostButton = findHostButton(this)) hostButton->Show();
                m_disconnectButton->Hide();
                this->Layout();
            });
        }
    });
}

void NetworkingFrame::onTreeItemRightClick(wxTreeEvent& event) {
    wxTreeItemId itemID = event.GetItem();
    if(!itemID.IsOk() || itemID == m_treeCtrl2->GetRootItem()) {
        return;
    }

    m_treeCtrl2->SelectItem(itemID);
    wxString nodeText = m_treeCtrl2->GetItemText(itemID);
    wxString ipPort = getNodeIpPort(itemID);
    
    wxMenu rightClickMenu;
    enum {
        ID_CONNECT_NODE = wxID_HIGHEST + 100,
        ID_HOST_NODE,
        ID_DELETE_NODE,
        ID_NICKNAME,
        ID_REMOVE_FROM_CONTACTS
    };
    
    rightClickMenu.Append(ID_CONNECT_NODE, "Connect");
    rightClickMenu.Append(ID_HOST_NODE, "Host ");
    rightClickMenu.Append(ID_NICKNAME, "Add nickname");
    rightClickMenu.AppendSeparator();
    rightClickMenu.Append(ID_DELETE_NODE, "Delete");
    rightClickMenu.AppendSeparator();
    rightClickMenu.Append(ID_REMOVE_FROM_CONTACTS, "Remove node from contacts");
    
    // Bind menu actions directly using lambdas
    rightClickMenu.Bind(wxEVT_MENU, [this, itemID](wxCommandEvent&) {
        // Trigger your existing Connect logic
        wxCommandEvent dummyEvent;
        makeConnection(dummyEvent);
    
    }, ID_CONNECT_NODE);

    rightClickMenu.Bind(wxEVT_MENU, [this, itemID](wxCommandEvent&) {
        // Trigger your existing Host logic
        wxCommandEvent dummyEvent;
        hostServer(dummyEvent);

    }, ID_HOST_NODE);

    rightClickMenu.Bind(wxEVT_MENU, [this, itemID](wxCommandEvent&) {
        m_treeCtrl2->Delete(itemID);
    }, ID_DELETE_NODE);

    rightClickMenu.Bind(wxEVT_MENU, [this, itemID](wxCommandEvent&) {
        std::string rawIpPort = getNodeIpPort(itemID).ToStdString();
        if(fileManip.deleteRoom(rawIpPort)) {
            m_chatHistory->AppendText(rawIpPort + " removed from contacts\n");
            m_treeCtrl2->Delete(itemID);
        }


    }, ID_REMOVE_FROM_CONTACTS);

    rightClickMenu.Bind(wxEVT_MENU, [this, itemID, ipPort](wxCommandEvent&) {
        if(ipPort.IsEmpty())  return; 

        std::string currentNickname = fileManip.loadNickname(ipPort.ToStdString());
        wxTextEntryDialog dialog(
            this,
            "Enter a nickname for " + ipPort + "(leave empty to clear)",
            "Set Nickname",
            wxString::FromUTF8(currentNickname)
        );

        if (dialog.ShowModal() != wxID_OK) {
            return;
        }

        wxString newNickname = dialog.GetValue();
        newNickname.Trim(true).Trim(false);
        fileManip.saveNickname(ipPort.ToStdString(), std::string(newNickname.utf8_str()));
        wxString updatedLabel = newNickname.IsEmpty() ? ipPort : newNickname + " (" + ipPort + ")";
        std::cout << ipPort;
        m_treeCtrl2->SetItemText(itemID, updatedLabel);
        if (m_treeCtrl2->GetSelection() == itemID) {
            m_chatTarget->SetLabel(updatedLabel);
        
        }
    }, ID_NICKNAME);



    PopupMenu(&rightClickMenu, event.GetPoint());

}

 NetworkingFrame::connectionInfo NetworkingFrame::getSelectedTreeNode() {
    wxTreeItemId selectedItem = m_treeCtrl2->GetSelection();
        if (!selectedItem.IsOk() || selectedItem == m_treeCtrl2->GetRootItem())
        {
            //m_chatHistory->AppendText("Select a node or valid IPv4 address.\n");
            return connectionInfo();

        }
        wxString ipPortString = getNodeIpPort(selectedItem);
        int colonPos = ipPortString.Find(':');
        if (colonPos == wxNOT_FOUND) 
        {
            m_chatHistory->AppendText("Invalid format. Please use 'IP:Port' format.\n");
            return connectionInfo();

        } else { 
            wxString ipAddress = ipPortString.Left(colonPos);
            wxString portStr = ipPortString.Mid(colonPos + 1);
            long port;
            if (!portStr.ToLong(&port) || port < 1 || port > 65535)
            {
                m_chatHistory->AppendText("Invalid port number. Please use a valid port (1-65535).\n");
                return connectionInfo();
            } else {
                
                connectionInfo info;
                info.ipAddress = ipAddress;
                info.port = port;
                info.ipPortString = ipPortString;
                return info;
            }
 }

 }

 void NetworkingFrame::disconnectServer(wxCommandEvent& event) {

        closeConnection();
        m_chatHistory->AppendText("Server has been disconnected.\n");
        m_connectButton->Show();
        m_disconnectButton->Hide();
        if (auto* hostButton = findHostButton(this)) hostButton->Show();
        this->Layout();
 }

std::string NetworkingFrame::getLocalIPAddress() {
    try {
        boost::asio::io_context io_context_temp;
        boost::asio::ip::udp::socket udpSocket(io_context_temp);
        udpSocket.connect(boost::asio::ip::udp::endpoint(boost::asio::ip::make_address("8.8.8.8"), 53));
        return udpSocket.local_endpoint().address().to_string();
    } catch (const std::exception& ) {
        return "127.0.0.1"; // Fallback to localhost if unable to determine
    }

}

void NetworkingFrame::sendMessage(wxCommandEvent& event) {
    
        if (m_textMessage->IsEmpty()) {
            return;
        } else {
            std::string myLabel = getSenderDisplayName(std::string(localIP.utf8_str()));
            wxString message = m_textMessage->GetValue();
            std::string payload = std::string(message.utf8_str()) + "\n";
            std::string formattedText = "Me (" + myLabel + "): " + std::string(message.utf8_str());
            bool sentToAtLeastOne = false;
            {
                std::lock_guard<std::mutex> lock(socketsMutex);
                for (auto& sock : sockets) {
                    if(sock && sock->is_open()) {
                        boost::system::error_code ec;
                        boost::asio::write(*sock, boost::asio::buffer(payload), ec);
                        if(!ec) {
                            sentToAtLeastOne = true;
                        }
                    }
                }
            }

            if(sentToAtLeastOne) {
                m_textMessage->Clear();
                m_chatHistory->AppendText(wxString::FromUTF8(formattedText) + "\n");
                fileManip.writeText("Me: " + std::string(localIP.utf8_str()) + " | " 
                                + std::string(message.utf8_str()));
            } else {
                m_chatHistory->AppendText(wxString("No active connections for sending.\n"));
            }
        }
 }




void NetworkingFrame::receiveLoop(tcp::socket& activeSocket) {
    boost::asio::streambuf buffer;

    boost::system::error_code ep_ec;
    tcp::endpoint remoteEp = activeSocket.remote_endpoint(ep_ec);
    std::string senderIP = ep_ec ? "Uknown IP"  : remoteEp.address().to_string();

    try {
        while (activeSocket.is_open()) {
            boost::asio::read_until(activeSocket, buffer, '\n');

            std::istream is(&buffer);
            std::string message;
            std::getline(is, message);

            if(!message.empty() && message.back() == '\r') {
                message.pop_back();
            }

            fileManip.writeText(senderIP + ": " + message);


            CallAfter([this, message, senderIP]() {
                std::string displaySender = getSenderDisplayName(senderIP);

                m_chatHistory->AppendText(displaySender + ": " + message + "\n");
            });

            // If hosting, forward the message to all other connected clients
            if (acceptor && acceptor->is_open()) {
                std::lock_guard<std::mutex> lock(socketsMutex);
                for (auto& sock : sockets) {
                    if (sock && sock->is_open() && sock.get() != &activeSocket) {
                        boost::system::error_code ec;
                        boost::asio::write(*sock, boost::asio::buffer(senderIP + ":" + message + "\n"), ec);
                        
                    }                     

                    
                }
            }
        }
    } catch (const boost::system::system_error& e) {
        bool normalDisconnect = (
            e.code() == boost::asio::error::eof ||
            e.code() == boost::asio::error::operation_aborted ||
            e.code() == boost::asio::error::connection_reset

        );
        std::string statusMsg = normalDisconnect ? (senderIP + " disconnected.\n")
                        : ("Error: " + std::string(e.what()) + "\n");
    
        CallAfter([this, statusMsg]() {
            m_chatHistory->AppendText(wxString::FromUTF8(statusMsg));
        });

    } catch (const std::exception& e) {
        std::string error = e.what();
        CallAfter([this, error]() {
            m_chatHistory->AppendText(wxString("Error: ") + wxString::FromUTF8(error) + "\n");
        });
    }
}

void NetworkingFrame::closeConnection() {
    boost::system::error_code ec;
    std::unique_ptr<tcp::acceptor> localAcceptor;
    {
        std::lock_guard<std::mutex> lock(socketsMutex);
        localAcceptor = std::move(acceptor);
    }

    if (localAcceptor && localAcceptor->is_open()) {
        localAcceptor->cancel(ec);
        localAcceptor->close(ec);
    }

    {
        std::lock_guard<std::mutex> lock(socketsMutex);
        for (auto& sock : sockets) {
            if (sock->is_open()) {
                sock->shutdown(tcp::socket::shutdown_both, ec);
                sock->close(ec);
            }
        }
        sockets.clear();
    }

    if (networkThread.joinable()) {
        networkThread.join();
    }

    acceptor.reset();
}

void NetworkingFrame::populateTreeFromSaveFiles() {
    wxTreeItemId root = m_treeCtrl2->GetRootItem();
    for(const std::string& savedIpPort : fileManip.loadEndpoints()) {
        wxString ipPortWx = wxString::FromUTF8(savedIpPort);
        std::string savedNickname = fileManip.loadNickname(savedIpPort);

        wxString displayLabel = savedNickname.empty() ? ipPortWx : wxString::FromUTF8(savedNickname) + " ("
                + ipPortWx + ")";
        m_treeCtrl2->AppendItem(root, savedIpPort);

    }
    m_treeCtrl2->ExpandAll();
}

wxString NetworkingFrame::getNodeIpPort(wxTreeItemId item) const {
    if (!item.IsOk() || item == m_treeCtrl2->GetRootItem()) {
        return "";
    }
    if (auto* data = dynamic_cast<nodeData*>(m_treeCtrl2->GetItemData(item))) {
        return data->ipPort;
    }
    return m_treeCtrl2->GetItemText(item);
}

std::string NetworkingFrame::getSenderDisplayName(const std::string& senderIP) {
    wxTreeItemId root = m_treeCtrl2->GetRootItem();
    if(!root.IsOk()) return senderIP;
    wxTreeItemIdValue cookie;
    for (wxTreeItemId child = m_treeCtrl2->GetFirstChild(root, cookie);
         child.IsOk();
         child = m_treeCtrl2->GetNextChild(root, cookie))
    {
        wxString ipPort = getNodeIpPort(child);
        int colonPos = ipPort.Find(':');
        wxString nodeIP = (colonPos != wxNOT_FOUND) ? ipPort.Left(colonPos) : ipPort;

        if (nodeIP.ToStdString() == senderIP) {
            std::string nick = fileManip.loadNickname(ipPort.ToStdString());
            if (!nick.empty()) {
                return nick + " (" + senderIP + ")";
            }
            break;
        }
    }
    return senderIP;
}

NetworkingFrame::~NetworkingFrame()
{
    closeConnection();
};
