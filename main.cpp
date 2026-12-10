#include <Application.h>
#include "MainWindow.h"

class HaikuRemindApp : public BApplication {
public:
	HaikuRemindApp() : BApplication("application/x-vnd.HaikuRemind") {
		MainWindow* window = new MainWindow();
		window->Show();
	}
};

int main() {
	HaikuRemindApp app;
	app.Run();
	return 0;
}
