#include <Application.h>
#include "MainWindow.h"

class BeRemindApp : public BApplication {
public:
	BeRemindApp() : BApplication("application/x-vnd.BeRemind") {
		MainWindow* window = new MainWindow();
		window->Show();
	}
};

int main() {
	BeRemindApp app;
	app.Run();
	return 0;
}
