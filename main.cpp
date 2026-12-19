#include <Application.h>
#include <FindDirectory.h>
#include <Path.h>
#include <cstdlib>
#include <cstring>
#include "MainWindow.h"
#include "TrayReplicant.h"

class BeRemindApp : public BApplication {
public:
	BeRemindApp()
		: BApplication("application/x-vnd.BeRemind"),
		fWindow(NULL)
	{
		// Upewniamy sie, ze HOME i PATH sa ustawione nawet przy starcie z notification_server
		BPath homePath;
		if (find_directory(B_USER_DIRECTORY, &homePath) == B_OK) {
			setenv("HOME", homePath.Path(), 0);
			setenv("LANG", "en_US.UTF-8", 0);
			setenv("LC_ALL", "en_US.UTF-8", 0);
		}
		const char* curPath = getenv("PATH");
		if (!curPath || strstr(curPath, "/boot/system/bin") == NULL) {
			setenv("PATH", "/boot/system/bin:/boot/home/config/non-packaged/bin:/bin", 1);
		}
	}

	virtual void ReadyToRun()
	{
		if (!fWindow) {
			fWindow = new MainWindow();
			fWindow->Show();
		} else {
			fWindow->PostMessage('tdy ');
			fWindow->Activate(true);
		}
	}

	virtual void RefsReceived(BMessage* message)
	{
		if (fWindow) {
			fWindow->PostMessage('tdy ');
			fWindow->Activate(true);
		}
	}

	virtual void ArgvReceived(int32 argc, char** argv)
	{
		if (fWindow) {
			fWindow->PostMessage('tdy ');
			fWindow->Activate(true);
		}
	}

private:
	MainWindow* fWindow;
};

int main()
{
	BeRemindApp app;
	app.Run();
	return 0;
}
