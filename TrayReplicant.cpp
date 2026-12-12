#include <Window.h>
#include "TrayReplicant.h"
#include "Lang.h"
#include <PopUpMenu.h>
#include <MenuItem.h>
#include <Roster.h>
#include <Deskbar.h>
#include <cstdlib>

enum {
	MSG_TRAY_OPEN  = 'trop',
	MSG_TRAY_TODAY = 'trtd',
	MSG_TRAY_QUIT  = 'trqt'
};

TrayReplicant::TrayReplicant(BRect frame, int32 resizingMode)
	: BView(frame, "BeRemindTray", resizingMode, B_WILL_DRAW)
{
}

TrayReplicant::TrayReplicant(BMessage* archive)
	: BView(archive)
{
}

TrayReplicant::~TrayReplicant() {}

BArchivable* TrayReplicant::Instantiate(BMessage* archive) {
	if (!validate_instantiation(archive, "TrayReplicant"))
		return NULL;
	return new TrayReplicant(archive);
}

status_t TrayReplicant::Archive(BMessage* archive, bool deep) const {
	status_t err = BView::Archive(archive, deep);
	if (err == B_OK)
		err = archive->AddString("add_on", "application/x-vnd.BeRemind");
	return err;
}

void TrayReplicant::AttachedToWindow() {
	if (Parent())
		SetViewColor(Parent()->ViewColor());
	else
		SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
}

void TrayReplicant::Draw(BRect updateRect) {
	BRect b = Bounds();
	float cx = b.Width() / 2.0f, cy = b.Height() / 2.0f;
	SetHighColor(20, 20, 20);
	FillEllipse(BPoint(cx, cy + 1.0f), 5.5f, 6.5f);
	FillEllipse(BPoint(cx, cy - 4.0f), 4.0f, 4.0f);
	SetHighColor(250, 250, 250);
	FillEllipse(BPoint(cx, cy + 1.5f), 3.2f, 4.5f);
	FillEllipse(BPoint(cx - 1.5f, cy - 4.5f), 1.0f, 1.0f);
	FillEllipse(BPoint(cx + 1.5f, cy - 4.5f), 1.0f, 1.0f);
	SetHighColor(240, 165, 25);
	FillTriangle(BPoint(cx - 1.5f, cy - 3.0f), BPoint(cx + 1.5f, cy - 3.0f), BPoint(cx, cy - 1.0f));
}

void TrayReplicant::MouseDown(BPoint where) {
	uint32 buttons = 0;
	if (Window() && Window()->CurrentMessage())
		Window()->CurrentMessage()->FindInt32("buttons", (int32*)&buttons);

	if (buttons & B_PRIMARY_MOUSE_BUTTON) {
		be_roster->Launch("application/x-vnd.BeRemind");
		return;
	}

	BPopUpMenu* menu = new BPopUpMenu("tray_menu", false, false);
	menu->AddItem(new BMenuItem(TR("Otwórz BeRemind", "Open BeRemind"), new BMessage(MSG_TRAY_OPEN)));
	menu->AddItem(new BMenuItem(TR("Pokaż alarmy na dziś", "Show today's alarms"), new BMessage(MSG_TRAY_TODAY)));
	menu->AddSeparatorItem();
	menu->AddItem(new BMenuItem(TR("Usuń ikonę z zasobnika", "Remove tray icon"), new BMessage(MSG_TRAY_QUIT)));
	menu->SetTargetForItems(this);
	menu->Go(ConvertToScreen(where), true, true, true);
}

void TrayReplicant::MessageReceived(BMessage* message) {
	switch (message->what) {
		case MSG_TRAY_OPEN:
			be_roster->Launch("application/x-vnd.BeRemind");
			break;
		case MSG_TRAY_TODAY:
			system("/boot/system/bin/beremind-notify --today &");
			break;
		case MSG_TRAY_QUIT: {
			BDeskbar db;
			db.RemoveItem("BeRemindTray");
			break;
		}
		default:
			BView::MessageReceived(message);
			break;
	}
}

extern "C" BView* instantiate_deskbar_item(float maxWidth, float maxHeight) {
	return new TrayReplicant(BRect(0, 0, maxHeight - 1, maxHeight - 1), B_FOLLOW_LEFT | B_FOLLOW_TOP);
}
