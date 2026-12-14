#include <wx/wx.h>
#include "NetworkingFrame.h"

class MyApp : public wxApp {
public:
    bool OnInit() override {
        NetworkingFrame* frame = new NetworkingFrame(nullptr);
        frame->Show(true);
        return true;
    }
};

wxIMPLEMENT_APP(MyApp);