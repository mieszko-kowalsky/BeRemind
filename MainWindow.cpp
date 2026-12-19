#include <File.h>
#include <AboutWindow.h>
#include "MainWindow.h"
#include "AddReminderWindow.h"
#include "CategoryColorsWindow.h"
#include "SearchWindow.h"
#include "TrayReplicant.h"
#include <Deskbar.h>
#include "IconMenuItem.h"
#include "Lang.h"
#include <Application.h>
#include <LayoutBuilder.h>
#include <GroupView.h>
#include <Box.h>
#include <Path.h>
#include <FindDirectory.h>
#include <Roster.h>
#include <Entry.h>
#include <Node.h>
#include <NodeMonitor.h>
#include <Notification.h>
#include <View.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>

extern BString ResolveWriteTargetFile(const BString& remRoot);
extern std::vector<BString> GetAvailableRemFiles(const BString& remRoot);
extern rgb_color GetCategoryColorForFile(const BString& filePath);
extern std::map<BString, rgb_color> gCustomCategoryColors;
extern bool FindReminderInTree(const BString& remRoot, const BString& cleanDesc,
	int origYear, int origMonth, int origDay, BString& outFile, BString& outLine);

enum {
	MSG_PREV_MONTH = 'prvm', MSG_NEXT_MONTH = 'nxtm', MSG_PREV_YEAR = 'prvy', MSG_NEXT_YEAR = 'nxty',
	MSG_MONTH_CHOSEN = 'mchs', MSG_YEAR_CHANGED = 'ychg', MSG_TODAY = 'tdy ', MSG_OPEN_ADV = 'opad',
	MSG_EDIT_FILE = 'edfl', MSG_CHECK_ALARMS = 'chal', MSG_TEST_NOTIFY = 'tstn', MSG_TOGGLE_SUN = 'tgsn',
	MSG_VIEW_MONTH = 'vwmn', MSG_VIEW_WEEK = 'vwwk', MSG_VIEW_DAY = 'vwdy', MSG_LANG_PL = 'lnpl', MSG_LANG_EN = 'lnen', MSG_ABOUT = 'abou', MSG_TOGGLE_MOON = 'tgmn', MSG_OPEN_COLORS = 'opcl', MSG_OPEN_SEARCH = 'opsr', MSG_TOGGLE_TRAY = 'tgtr', MSG_UNDO = 'undo', MSG_REDO = 'redo'
};

BBitmap* MainWindow::MakeNavArrowIcon(bool right) const {
	BBitmap* bmp = new BBitmap(BRect(0, 0, 15, 15), B_RGBA32, true);
	BView* v = new BView(bmp->Bounds(), "arr_icon", B_FOLLOW_NONE, B_WILL_DRAW);
	bmp->Lock(); bmp->AddChild(v);
	v->SetHighColor(0, 0, 0, 0); v->FillRect(v->Bounds());
	v->SetDrawingMode(B_OP_ALPHA);
	v->SetHighColor(ui_color(B_CONTROL_TEXT_COLOR));
	if (right) {
		v->FillTriangle(BPoint(5, 3), BPoint(12, 8), BPoint(5, 13));
	} else {
		v->FillTriangle(BPoint(11, 3), BPoint(4, 8), BPoint(11, 13));
	}
	v->Sync(); bmp->RemoveChild(v); delete v; bmp->Unlock();
	return bmp;
}

BBitmap* MainWindow::MakeSmallIcon(int type) const {
	BBitmap* bmp = new BBitmap(BRect(0, 0, 15, 15), B_RGBA32, true);
	BView* v = new BView(bmp->Bounds(), "m_icon", B_FOLLOW_NONE, B_WILL_DRAW);
	bmp->Lock(); bmp->AddChild(v);
	v->SetHighColor(0, 0, 0, 0); v->FillRect(v->Bounds()); v->SetDrawingMode(B_OP_OVER);

	if (type == 0) {
		v->SetHighColor(46, 160, 67); v->FillEllipse(BPoint(8, 8), 6, 6);
		v->SetHighColor(255, 255, 255); v->FillRect(BRect(7, 4, 9, 12)); v->FillRect(BRect(4, 7, 12, 9));
	} else if (type == 1) {
		v->SetHighColor(55, 115, 200); v->FillRoundRect(BRect(3, 1, 13, 14), 2, 2);
		v->SetHighColor(255, 255, 255); v->FillRect(BRect(5, 4, 11, 5)); v->FillRect(BRect(5, 7, 11, 8));
	} else if (type == 2) {
		v->SetHighColor(210, 50, 50); v->FillRect(BRect(2, 2, 13, 5));
		v->SetHighColor(150, 150, 150); v->StrokeRect(BRect(2, 2, 13, 13));
	} else if (type == 3) {
		v->SetHighColor(225, 150, 30); v->FillEllipse(BPoint(8, 7), 5, 5); v->FillRect(BRect(3, 8, 13, 11));
	} else if (type == 4) {
		v->SetHighColor(120, 160, 210); v->StrokeRect(BRect(2, 2, 13, 13));
		v->StrokeLine(BPoint(2, 6), BPoint(13, 6)); v->StrokeLine(BPoint(2, 10), BPoint(13, 10));
		v->StrokeLine(BPoint(6, 2), BPoint(6, 13)); v->StrokeLine(BPoint(10, 2), BPoint(10, 13));
	} else if (type == 5) {
		v->SetHighColor(120, 160, 210); v->StrokeRect(BRect(2, 2, 13, 13));
		v->StrokeLine(BPoint(5, 2), BPoint(5, 13)); v->StrokeLine(BPoint(8, 2), BPoint(8, 13)); v->StrokeLine(BPoint(11, 2), BPoint(11, 13));
	} else if (type == 6) {
		v->SetHighColor(120, 160, 210); v->StrokeRect(BRect(3, 2, 12, 13));
		v->StrokeLine(BPoint(5, 5), BPoint(10, 5)); v->StrokeLine(BPoint(5, 8), BPoint(10, 8)); v->StrokeLine(BPoint(5, 11), BPoint(8, 11));
	} else if (type == 7) {
		v->SetHighColor(200, 60, 60); v->SetPenSize(2.0f);
		v->StrokeLine(BPoint(4, 4), BPoint(11, 11)); v->StrokeLine(BPoint(11, 4), BPoint(4, 11));
	} else if (type == 8) {
		v->SetHighColor(140, 170, 210); v->SetPenSize(2.0f);
		v->StrokeLine(BPoint(10, 3), BPoint(5, 8)); v->StrokeLine(BPoint(5, 8), BPoint(10, 13));
	} else if (type == 9) {
		v->SetHighColor(140, 170, 210); v->SetPenSize(2.0f);
		v->StrokeLine(BPoint(5, 3), BPoint(10, 8)); v->StrokeLine(BPoint(10, 8), BPoint(5, 13));
	} else if (type == 10) {
		v->SetHighColor(245, 245, 245); v->FillRect(BRect(2, 3, 13, 8));
		v->SetHighColor(215, 40, 40); v->FillRect(BRect(2, 8, 13, 13));
		v->SetHighColor(120, 120, 120); v->StrokeRect(BRect(2, 3, 13, 13));
	} else if (type == 11) {
		v->SetHighColor(30, 70, 160); v->FillRect(BRect(2, 3, 13, 13));
		v->SetHighColor(245, 245, 245); v->FillRect(BRect(6, 3, 9, 13)); v->FillRect(BRect(2, 7, 13, 9));
		v->SetHighColor(215, 40, 40); v->FillRect(BRect(7, 3, 8, 13)); v->FillRect(BRect(2, 8, 13, 8));
	} else if (type == 12) {
		v->SetHighColor(200, 45, 50);  v->FillRect(BRect(2, 2, 7, 7));
		v->SetHighColor(40, 150, 85);  v->FillRect(BRect(8, 2, 13, 7));
		v->SetHighColor(45, 125, 200); v->FillRect(BRect(2, 8, 7, 13));
		v->SetHighColor(225, 130, 30); v->FillRect(BRect(8, 8, 13, 13));
	} else if (type == 13) {
		v->SetHighColor(120, 160, 210); v->SetPenSize(1.5f);
		v->StrokeEllipse(BPoint(6, 6), 4, 4);
		v->StrokeLine(BPoint(9, 9), BPoint(13, 13));
	} else if (type == 14) {
		v->SetHighColor(55, 135, 215); v->SetPenSize(1.6f);
		v->StrokeArc(BPoint(9, 9), 5, 4, 20, 160);
		v->FillTriangle(BPoint(2, 8), BPoint(6, 4), BPoint(6, 11));
	} else if (type == 15) {
		v->SetHighColor(55, 135, 215); v->SetPenSize(1.6f);
		v->StrokeArc(BPoint(7, 9), 5, 4, 0, 160);
		v->FillTriangle(BPoint(14, 8), BPoint(10, 4), BPoint(10, 11));
	}
	v->Sync(); bmp->RemoveChild(v); delete v; bmp->Unlock();
	return bmp;
}

BBitmap* MainWindow::MakeAppIcon() const {
	BBitmap* bmp = new BBitmap(BRect(0, 0, 31, 31), B_RGBA32, true);
	BView* v = new BView(bmp->Bounds(), "app_icon", B_FOLLOW_NONE, B_WILL_DRAW);
	bmp->Lock(); bmp->AddChild(v);
	v->SetHighColor(0, 0, 0, 0); v->FillRect(v->Bounds()); v->SetDrawingMode(B_OP_OVER);
	v->SetHighColor(245, 245, 245); v->FillRoundRect(BRect(3, 3, 28, 28), 4, 4);
	v->SetHighColor(210, 50, 50); v->FillRect(BRect(3, 3, 28, 10));
	v->SetHighColor(70, 70, 70); v->StrokeRoundRect(BRect(3, 3, 28, 28), 4, 4);
	v->FillRect(BRect(12, 15, 19, 22));
	v->Sync(); bmp->RemoveChild(v); delete v; bmp->Unlock();
	return bmp;
}

MainWindow::MainWindow()
	: BWindow(BRect(60, 40, 1860, 980), "BeRemind", B_TITLED_WINDOW,
		B_ASYNCHRONOUS_CONTROLS | B_AUTO_UPDATE_SIZE_LIMITS), fAlarmRunner(NULL), fAlarmCooldownUntil(0), fShowMoon(true), fIgnoreMonitorUntil(0)
{
	SetSizeLimits(1450, 4096, 750, 4096);
	fMenuBar = new BMenuBar("menu_bar");
	fToolBar = new ToolBarView("toolbar");

	fHeaderLabel = new BStringView("header_label", "");
	BFont headerFont(be_bold_font); headerFont.SetSize(headerFont.Size() * 1.25f);
	fHeaderLabel->SetFont(&headerFont); fHeaderLabel->SetAlignment(B_ALIGN_CENTER);

	fCalendarView = new CalendarView("calendar");
	fCalendarView->SetExplicitMinSize(BSize(1300, 660));
	fCalendarView->SetExplicitPreferredSize(BSize(1580, 780));

	BFont barFont(be_plain_font);

	BButton* prevBtn = new BButton("prev", "", new BMessage(MSG_PREV_MONTH));
	prevBtn->SetIcon(MakeNavArrowIcon(false));
	prevBtn->SetExplicitMinSize(BSize(28, 28)); prevBtn->SetExplicitMaxSize(BSize(28, 28));
	fTodayBtn = new BButton("today", TR("Dziś", "Today"), new BMessage(MSG_TODAY));
	fTodayBtn->SetFont(&barFont); fTodayBtn->SetExplicitMinSize(BSize(68, 28)); fTodayBtn->SetExplicitMaxSize(BSize(68, 28));
	BButton* nextBtn = new BButton("next", "", new BMessage(MSG_NEXT_MONTH));
	nextBtn->SetIcon(MakeNavArrowIcon(true));
	nextBtn->SetExplicitMinSize(BSize(28, 28)); nextBtn->SetExplicitMaxSize(BSize(28, 28));

	BGroupView* navGroup = new BGroupView(B_HORIZONTAL, 2);
	BLayoutBuilder::Group<>(navGroup).SetInsets(0).Add(prevBtn).Add(fTodayBtn).Add(nextBtn);

	fMonthMenu = new BPopUpMenu("Month"); fMonthMenu->SetFont(&barFont);
	for (int i = 0; i < 12; i++) {
		BMessage* msg = new BMessage(MSG_MONTH_CHOSEN); msg->AddInt32("month", i + 1);
		fMonthMenu->AddItem(new BMenuItem(MonthName(i + 1), msg));
	}
	fMonthField = new BMenuField("month_field", "", fMonthMenu);
	fMonthField->SetFont(&barFont); fMonthField->SetDivider(0.0f);
	fMonthField->SetExplicitMinSize(BSize(128, 28)); fMonthField->SetExplicitMaxSize(BSize(128, 28));

	BButton* prevYearBtn = new BButton("prev_y", "", new BMessage(MSG_PREV_YEAR));
	prevYearBtn->SetIcon(MakeNavArrowIcon(false));
	prevYearBtn->SetExplicitMinSize(BSize(28, 28)); prevYearBtn->SetExplicitMaxSize(BSize(28, 28));
	fYearControl = new BTextControl("year_ctrl", "", "2026", new BMessage(MSG_YEAR_CHANGED));
	fYearControl->SetFont(&barFont); fYearControl->SetDivider(0.0f); fYearControl->SetAlignment(B_ALIGN_CENTER, B_ALIGN_CENTER);
	fYearControl->SetExplicitMinSize(BSize(54, 28)); fYearControl->SetExplicitMaxSize(BSize(54, 28));
	BButton* nextYearBtn = new BButton("next_y", "", new BMessage(MSG_NEXT_YEAR));
	nextYearBtn->SetIcon(MakeNavArrowIcon(true));
	nextYearBtn->SetExplicitMinSize(BSize(28, 28)); nextYearBtn->SetExplicitMaxSize(BSize(28, 28));

	BGroupView* yearGroup = new BGroupView(B_HORIZONTAL, 2);
	BLayoutBuilder::Group<>(yearGroup).SetInsets(0).Add(prevYearBtn).Add(fYearControl).Add(nextYearBtn);

	fClockBox = new BStringView("clock_box", ""); fClockBox->SetFont(&barFont); fClockBox->SetAlignment(B_ALIGN_CENTER);
	BBox* clockFrame = new BBox("clock_frame");
	clockFrame->SetExplicitMinSize(BSize(175, 28)); clockFrame->SetExplicitMaxSize(BSize(175, 28));
	BLayoutBuilder::Group<>(clockFrame).SetInsets(6, 2, 6, 2).Add(fClockBox);

	fQueueBox = new BStringView("queue_box", ""); fQueueBox->SetFont(&barFont); fQueueBox->SetAlignment(B_ALIGN_CENTER);
	BBox* queueFrame = new BBox("queue_frame");
	fQueueFrame = queueFrame;
	queueFrame->SetExplicitMinSize(BSize(210, 28)); queueFrame->SetExplicitMaxSize(BSize(210, 28));
	BLayoutBuilder::Group<>(queueFrame).SetInsets(6, 2, 6, 2).Add(fQueueBox);

	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.Add(fMenuBar).Add(fToolBar)
		.AddGroup(B_VERTICAL, 6).SetInsets(8, 4, 8, 8)
			.Add(fHeaderLabel).Add(fCalendarView, 1.0f)
			.AddGroup(B_HORIZONTAL, 0)
				.Add(navGroup).AddStrut(14).Add(fMonthField).AddStrut(14).Add(yearGroup)
				.AddGlue().Add(clockFrame).AddStrut(8).Add(queueFrame)
			.End()
		.End();

	LoadSettings(); CacheAllFilesState(); RebuildMenuBar(); SyncDateControls(); LoadRemindersForMonth(); UpdateBottomBoxes(); SetupNodeMonitor();
	BMessage alarmMsg(MSG_CHECK_ALARMS);
	fAlarmRunner = new BMessageRunner(BMessenger(this), &alarmMsg, 5000000LL);
	CheckTimedAlarms(false);
}

MainWindow::~MainWindow() { delete fAlarmRunner; stop_watching(BMessenger(this)); }
bool MainWindow::QuitRequested() { SaveSettings(); be_app->PostMessage(B_QUIT_REQUESTED); return true; }

void MainWindow::RebuildMenuBar() {
	while (fMenuBar->CountItems() > 0) delete fMenuBar->RemoveItem((int32)0);

	BMenu* fileMenu = new BMenu(TR("Plik", "File"));
	fileMenu->AddItem(new IconMenuItem(TR("Nowe przypomnieńie...", "New reminder..."), new BMessage(MSG_OPEN_ADV), MakeSmallIcon(0), 'N'));
	fileMenu->AddSeparatorItem();
	fileMenu->AddItem(new IconMenuItem(TR("O BeRemind...", "About BeRemind..."), new BMessage(MSG_ABOUT), MakeSmallIcon(2)));
	fileMenu->AddSeparatorItem();
	fileMenu->AddItem(new IconMenuItem(TR("Zakończ", "Quit"), new BMessage(B_QUIT_REQUESTED), MakeSmallIcon(7), 'Q'));
	fMenuBar->AddItem(fileMenu);

	BMenu* editMenu = new BMenu(TR("Edycja", "Edit"));
	BMenuItem* undoItem = new IconMenuItem(TR("Cofnij", "Undo"), new BMessage(MSG_UNDO), MakeSmallIcon(14), 'Z');
	undoItem->SetEnabled(!fUndoStack.empty());
	BMenuItem* redoItem = new IconMenuItem(TR("Ponów", "Redo"), new BMessage(MSG_REDO), MakeSmallIcon(15), 'Y');
	redoItem->SetEnabled(!fRedoStack.empty());
	editMenu->AddItem(undoItem);
	editMenu->AddItem(redoItem);
	editMenu->AddSeparatorItem();
	editMenu->AddItem(new IconMenuItem(TR("Edytuj plik ~/.reminders...", "Edit ~/.reminders file..."), new BMessage(MSG_EDIT_FILE), MakeSmallIcon(1), 'E'));
	fMenuBar->AddItem(editMenu);

	BMenu* navMenu = new BMenu(TR("Nawigacja", "Navigation"));
	navMenu->AddItem(new IconMenuItem(TR("Dzisiaj", "Today"), new BMessage(MSG_TODAY), MakeSmallIcon(2), 'T'));
	navMenu->AddItem(new IconMenuItem(TR("Szukaj przypomnień...", "Search reminders..."), new BMessage(MSG_OPEN_SEARCH), MakeSmallIcon(13), 'F'));
	navMenu->AddItem(new IconMenuItem(TR("Poprzedni krok", "Previous step"), new BMessage(MSG_PREV_MONTH), MakeSmallIcon(8), B_LEFT_ARROW));
	navMenu->AddItem(new IconMenuItem(TR("Następny krok", "Next step"), new BMessage(MSG_NEXT_MONTH), MakeSmallIcon(9), B_RIGHT_ARROW));
	navMenu->AddSeparatorItem();
	fTestNotifyItem = new IconMenuItem(TR("Pokaż alarmy na dziś", "Show today's alarms"), new BMessage(MSG_TEST_NOTIFY), MakeSmallIcon(3), 'A');
	fTestNotifyItem->SetEnabled(system_time() >= fAlarmCooldownUntil);
	navMenu->AddItem(fTestNotifyItem);
	navMenu->AddSeparatorItem();
	fSundayFirstItem = new IconMenuItem(TR("Tydzień zaczyna sie od Niedzieli", "Week starts on Sunday"), new BMessage(MSG_TOGGLE_SUN), MakeSmallIcon(5), 'W');
	fSundayFirstItem->SetMarked(fCalendarView->IsSundayFirst());
	navMenu->AddItem(fSundayFirstItem);
	fMenuBar->AddItem(navMenu);

	BMenu* viewMenu = new BMenu(TR("Widok", "View"));
	fViewMonthItem = new IconMenuItem(TR("Miesiąc", "Month"), new BMessage(MSG_VIEW_MONTH), MakeSmallIcon(4), '1');
	fViewMonthItem->SetMarked(fCalendarView->ViewMode() == CAL_VIEW_MONTH);
	fViewWeekItem = new IconMenuItem(TR("Tydzień", "Week"), new BMessage(MSG_VIEW_WEEK), MakeSmallIcon(5), '2');
	fViewWeekItem->SetMarked(fCalendarView->ViewMode() == CAL_VIEW_WEEK);
	fViewDayItem = new IconMenuItem(TR("Dzień", "Day"), new BMessage(MSG_VIEW_DAY), MakeSmallIcon(6), '3');
	fViewDayItem->SetMarked(fCalendarView->ViewMode() == CAL_VIEW_DAY);
	viewMenu->AddItem(fViewMonthItem); viewMenu->AddItem(fViewWeekItem); viewMenu->AddItem(fViewDayItem);
	viewMenu->AddSeparatorItem();
	fShowMoonItem = new IconMenuItem(TR("Pokazuj fazy księżyca", "Show moon phases"), new BMessage(MSG_TOGGLE_MOON), MakeSmallIcon(2), 'M');
	fShowMoonItem->SetMarked(fShowMoon);
	viewMenu->AddItem(fShowMoonItem);
	viewMenu->AddSeparatorItem();
	viewMenu->AddItem(new IconMenuItem(TR("Kolory kategorii...", "Category colors..."), new BMessage(MSG_OPEN_COLORS), MakeSmallIcon(12)));
	BDeskbar db;
	BMenuItem* trayItem = new IconMenuItem(TR("Ikona w zasobniku Deskbar", "Deskbar tray icon"), new BMessage(MSG_TOGGLE_TRAY), MakeSmallIcon(2));
	viewMenu->AddItem(trayItem);
	trayItem->SetMarked(db.HasItem("BeRemindTray"));
	fMenuBar->AddItem(viewMenu);

	BMenu* langMenu = new BMenu(TR("Język / Language", "Language / Język"));
	fLangPlItem = new IconMenuItem("Polski", new BMessage(MSG_LANG_PL), MakeSmallIcon(10)); fLangPlItem->SetMarked(gLang == LANG_PL);
	fLangEnItem = new IconMenuItem("English", new BMessage(MSG_LANG_EN), MakeSmallIcon(11)); fLangEnItem->SetMarked(gLang == LANG_EN);
	langMenu->AddItem(fLangPlItem); langMenu->AddItem(fLangEnItem);
	fMenuBar->AddItem(langMenu);
}

void MainWindow::SyncDateControls() {
	int m = fCalendarView->Month(), y = fCalendarView->Year();
	fTodayBtn->SetLabel(TR("Dziś", "Today"));
	for (int i = 0; i < 12; i++) if (fMonthMenu->ItemAt(i)) fMonthMenu->ItemAt(i)->SetLabel(MonthName(i + 1));
	if (m >= 1 && m <= 12) {
		fMonthMenu->ItemAt(m - 1)->SetMarked(true);
		BString hdr; hdr.SetToFormat("%s %d", MonthName(m), y); fHeaderLabel->SetText(hdr.String());
		BString winTitle; winTitle.SetToFormat("BeRemind - %s %d", MonthName(m), y); SetTitle(winTitle.String());
	}
	BString yStr; yStr.SetToFormat("%d", y); fYearControl->SetText(yStr.String());
}

BString MainWindow::GetRemindersFilePath() const {
	BPath path; find_directory(B_USER_DIRECTORY, &path); path.Append(".reminders");
	return BString(path.Path());
}

void MainWindow::SetupNodeMonitor() {
	stop_watching(BMessenger(this));
	BString remFile = GetRemindersFilePath();
	BEntry testEntry(remFile.String());
	if (!testEntry.Exists()) {
		FILE* initFile = fopen(remFile.String(), "w");
		if (initFile) {
			fputs("# BeRemind reminders configuration file (~/.reminders)\n# Example: REM Dec 25 MSG Christmas Day\n\n", initFile);
			fclose(initFile);
		}
	}
	BEntry entry(remFile.String()); node_ref nref;
	if (entry.GetNodeRef(&nref) == B_OK)
		watch_node(&nref, entry.IsDirectory() ? (B_WATCH_DIRECTORY | B_WATCH_STAT) : B_WATCH_STAT, BMessenger(this));
	BString incDir(remFile); incDir += "/include.d";
	BEntry incEntry(incDir.String()); node_ref iref;
	if (incEntry.GetNodeRef(&iref) == B_OK && incEntry.IsDirectory())
		watch_node(&iref, B_WATCH_DIRECTORY | B_WATCH_STAT, BMessenger(this));
}

void MainWindow::LoadRemindersForMonth() {
	fDayEvents.clear();
	fMoonPhases.clear();
	int y = fCalendarView->Year(), m = fCalendarView->Month();
	const char* engM[] = { "Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec" };
	BString cmd;
	if (fShowMoon) {
		cmd.SetToFormat("/boot/system/bin/remind -s+6 -l - 1 %s %d 2>/dev/null << 'EOF'\n"
			"INCLUDE %s\n\n"
			"SET md0 moondate(0, '%04d-%02d-01')\nREM [md0] MSG __MOON__0|[moontime(0, md0)]\nREM [moondate(0, md0+1)] MSG __MOON__0|[moontime(0, moondate(0, md0+1))]\n"
			"SET md1 moondate(1, '%04d-%02d-01')\nREM [md1] MSG __MOON__1|[moontime(1, md1)]\nREM [moondate(1, md1+1)] MSG __MOON__1|[moontime(1, moondate(1, md1+1))]\n"
			"SET md2 moondate(2, '%04d-%02d-01')\nREM [md2] MSG __MOON__2|[moontime(2, md2)]\nREM [moondate(2, md2+1)] MSG __MOON__2|[moontime(2, moondate(2, md2+1))]\n"
			"SET md3 moondate(3, '%04d-%02d-01')\nREM [md3] MSG __MOON__3|[moontime(3, md3)]\nREM [moondate(3, md3+1)] MSG __MOON__3|[moontime(3, moondate(3, md3+1))]\n"
			"EOF",
			engM[m - 1], y, GetRemindersFilePath().String(), y, m, y, m, y, m, y, m);
	} else {
		cmd.SetToFormat("/boot/system/bin/remind -s+6 -l \"%s\" 1 %s %d 2>/dev/null", GetRemindersFilePath().String(), engM[m - 1], y);
	}

	FILE* pipe = popen(cmd.String(), "r");
	if (pipe) {
		char line[1024];
		BString curFileInfo;
		int curLineNo = -1;
		while (fgets(line, sizeof(line), pipe)) {
			if (strncmp(line, "# fileinfo ", 11) == 0) {
				int lno = -1; char fpath[1024] = "";
				if (sscanf(line + 11, "%d %[^\n]", &lno, fpath) == 2) {
					curLineNo = lno; curFileInfo = fpath; curFileInfo.Trim();
				}
				continue;
			}
			int ry = 0, rm = 0, rd = 0;
			if (sscanf(line, "%d/%d/%d", &ry, &rm, &rd) == 3 && ry == y && rm == m && rd >= 1 && rd <= 31) {
				const char* p = line;
				int cols = 0;
				while (*p && cols < 5) {
					while (*p == ' ' || *p == '\t') p++;
					while (*p && *p != ' ' && *p != '\t' && *p != '\n' && *p != '\r') p++;
					cols++;
				}
				while (*p == ' ' || *p == '\t') p++;
				BString evText(p);
				evText.RemoveAll("\r"); evText.RemoveAll("\n"); evText.Trim();
				if (evText.StartsWith("__MOON__")) {
					int ph = evText.ByteAt(8) - '0';
					BString tStr;
					int bar = evText.FindFirst('|');
					if (bar >= 0) evText.CopyInto(tStr, bar + 1, evText.Length() - bar - 1);
					MoonPhaseInfo mpi = { ph, tStr };
					fMoonPhases[rd] = mpi;
				} else if (evText.Length() > 0) {
					BString matchedF(curFileInfo);
					int matchedL = curLineNo;
					if (matchedF.Length() == 0 || matchedF == "-") {
						BString cleanTxt(evText), dummyLine;
						int sp = cleanTxt.FindFirst(' ');
						if (sp > 0 && cleanTxt.FindFirst(':') > 0 && cleanTxt.FindFirst(':') < sp) cleanTxt.Remove(0, sp + 1);
						FindReminderInTree(GetRemindersFilePath(), cleanTxt, y, m, rd, matchedF, dummyLine);
					}
					CalendarEvent cev = { evText, GetCategoryColorForFile(matchedF), matchedF, matchedL };
					fDayEvents[rd].push_back(cev);
				}
			}
		}
		pclose(pipe);
	}
	fCalendarView->SetDayEvents(fDayEvents);
	fCalendarView->SetMoonPhases(fMoonPhases);
	UpdateIfNeeded();
}

void MainWindow::UpdateBottomBoxes() {
	time_t now = time(NULL); struct tm* t = localtime(&now);
	BString clockStr; clockStr.SetToFormat("%d %s %d %02d:%02d",
		t->tm_mday, ShortMonthName(t->tm_mon + 1), t->tm_year + 1900, t->tm_hour, t->tm_min);
	fClockBox->SetText(clockStr.String());

	int d = fCalendarView->SelectedDay(), count = 0;
	std::map<int, std::vector<CalendarEvent> >::const_iterator it = fDayEvents.find(d);
	if (it != fDayEvents.end()) count = (int)it->second.size();

	BString queueStr, tipStr;
	if (count == 0) {
		queueStr.SetToFormat("%02d.%02d: %s", d, fCalendarView->Month(), TR("brak wpisów", "no entries"));
		tipStr.SetToFormat("%02d.%02d.%04d: %s", d, fCalendarView->Month(), fCalendarView->Year(), TR("Brak zaplanowanych wpisów.", "No scheduled entries."));
	} else {
		queueStr.SetToFormat("%02d.%02d: %d %s", d, fCalendarView->Month(), count, TR("wpis(ów)", "item(s)"));
		tipStr.SetToFormat("%02d.%02d.%04d:\n", d, fCalendarView->Month(), fCalendarView->Year());
		for (size_t i = 0; i < it->second.size(); i++) {
			tipStr += "• ";
			tipStr += it->second[i].text;
			if (i + 1 < it->second.size()) tipStr += "\n";
		}
	}
	fQueueBox->SetText(queueStr.String());
	fQueueBox->SetToolTip(tipStr.String());
	if (fQueueFrame) fQueueFrame->SetToolTip(tipStr.String());
}

void MainWindow::OpenAddDialog() {
	(new AddReminderWindow(this, fCalendarView->Year(), fCalendarView->Month(),
		fCalendarView->SelectedDay(), GetRemindersFilePath()))->Show();
}

void MainWindow::DeleteLastReminderForSelectedDay() {
	int d = fCalendarView->SelectedDay();
	std::map<int, std::vector<CalendarEvent> >::iterator it = fDayEvents.find(d);
	if (it == fDayEvents.end() || it->second.empty()) return;

	BString targetDesc = it->second.back().text, remFile = GetRemindersFilePath(), tmpFile(remFile);
	tmpFile += ".tmp";
	FILE* in = fopen(remFile.String(), "r"); FILE* out = fopen(tmpFile.String(), "w");
	if (!in || !out) { if (in) fclose(in); if (out) fclose(out); return; }

	char line[2048]; bool deleted = false;
	while (fgets(line, sizeof(line), in)) {
		if (!deleted && strstr(line, targetDesc.String()) != NULL) { deleted = true; continue; }
		fputs(line, out);
	}
	fclose(in); fclose(out);
	if (deleted) { rename(tmpFile.String(), remFile.String()); LoadRemindersForMonth(); UpdateBottomBoxes(); }
	else remove(tmpFile.String());
}

void MainWindow::CheckTimedAlarms(bool forceShowToday) {
	time_t now = time(NULL); struct tm* t = localtime(&now);
	int nowMins = t->tm_hour * 60 + t->tm_min;
	BString cmd; cmd.SetToFormat("remind -s \"%s\" 2>/dev/null", GetRemindersFilePath().String());
	FILE* pipe = popen(cmd.String(), "r"); if (!pipe) return;

	char line[1024]; int shownCount = 0;
	while (fgets(line, sizeof(line), pipe)) {
		int ry, rm, rd; char tag[64], dur[64], minsStr[64], rest[1024];
		if (sscanf(line, "%d/%d/%d %63s %63s %63s %63s %[^\n]", &ry, &rm, &rd, tag, tag, dur, minsStr, rest) == 8) {
			if (strcasecmp(tag, "MOON") != 0 && ry == (t->tm_year + 1900) && rm == (t->tm_mon + 1) && rd == t->tm_mday) {
				bool hasTime = (strcmp(minsStr, "*") != 0);
				int mins = hasTime ? atoi(minsStr) : -1;
				BString key; key.SetToFormat("%04d-%02d-%02d-%s-%s", ry, rm, rd, minsStr, rest);
				if (forceShowToday || (hasTime && mins == nowMins && fTriggeredAlarms.find(key) == fTriggeredAlarms.end())) {
					if (!forceShowToday) fTriggeredAlarms.insert(key);
					BBitmap* icon = MakeAppIcon();
					BNotification note(B_INFORMATION_NOTIFICATION);
					note.SetGroup("BeRemind"); note.SetMessageID(key);
					note.SetTitle(TR("Przypomnienie", "Reminder"));
					note.SetContent(rest); note.SetIcon(icon); note.Send();
					delete icon; shownCount++;
				}
			}
		}
	}
	pclose(pipe);
	if (forceShowToday && shownCount == 0) {
		BBitmap* icon = MakeAppIcon();
		BNotification note(B_INFORMATION_NOTIFICATION);
		note.SetGroup("BeRemind"); note.SetTitle("BeRemind");
		note.SetContent(TR("Brak zaplanowanych przypomnień na dzisiaj.", "No reminders scheduled for today."));
		note.SetIcon(icon); note.Send(); delete icon;
	}
}

void MainWindow::MessageReceived(BMessage* message) {
	switch (message->what) {
		case MSG_PREV_MONTH: fCalendarView->StepPrev(); SyncDateControls(); LoadRemindersForMonth(); UpdateBottomBoxes(); SetupNodeMonitor(); break;
		case MSG_NEXT_MONTH: fCalendarView->StepNext(); SyncDateControls(); LoadRemindersForMonth(); UpdateBottomBoxes(); SetupNodeMonitor(); break;
		case MSG_PREV_YEAR:  fCalendarView->SetMonth(fCalendarView->Year() - 1, fCalendarView->Month()); SyncDateControls(); LoadRemindersForMonth(); UpdateBottomBoxes(); SetupNodeMonitor(); break;
		case MSG_NEXT_YEAR:  fCalendarView->SetMonth(fCalendarView->Year() + 1, fCalendarView->Month()); SyncDateControls(); LoadRemindersForMonth(); UpdateBottomBoxes(); SetupNodeMonitor(); break;
		case MSG_MONTH_CHOSEN: {
			int32 m; if (message->FindInt32("month", &m) == B_OK) { fCalendarView->SetMonth(fCalendarView->Year(), m); SyncDateControls(); LoadRemindersForMonth(); UpdateBottomBoxes(); } break;
		}
		case MSG_YEAR_CHANGED: {
			int y = atoi(fYearControl->Text());
			if (y >= 1970 && y <= 2100) { fCalendarView->SetMonth(y, fCalendarView->Month()); SyncDateControls(); LoadRemindersForMonth(); UpdateBottomBoxes(); }
			else SyncDateControls();
			break;
		}
		case MSG_TODAY: case MSG_CTX_TODAY: fCalendarView->GoToday(); SyncDateControls(); LoadRemindersForMonth(); UpdateBottomBoxes(); SyncDateControls(); LoadRemindersForMonth(); UpdateBottomBoxes(); SetupNodeMonitor(); break;
		case MSG_DATE_SELECTED: UpdateBottomBoxes(); break;
		case MSG_MONTH_WRAPPED: SyncDateControls(); LoadRemindersForMonth(); UpdateBottomBoxes(); SetupNodeMonitor(); break;
		case MSG_OPEN_SEARCH: (new SearchWindow(this, GetRemindersFilePath(), fCalendarView->Year()))->Show(); break;
		case MSG_JUMP_TO_DATE: {
			int32 jy = 0, jm = 0, jd = 1;
			if (message->FindInt32("year", &jy) == B_OK && message->FindInt32("month", &jm) == B_OK) {
				message->FindInt32("day", &jd);
				fCalendarView->SetDate(jy, jm, jd);
				SyncDateControls(); LoadRemindersForMonth(); UpdateBottomBoxes(); SetupNodeMonitor();
			}
			break;
		}
		case MSG_DATE_INVOKED: case MSG_OPEN_ADV: case MSG_CTX_ADD: {
			UpdateBottomBoxes(); int32 hour = -1; message->FindInt32("hour", &hour);
			(new AddReminderWindow(this, fCalendarView->Year(), fCalendarView->Month(),
				fCalendarView->SelectedDay(), GetRemindersFilePath(), "", hour))->Show(); break;
		}
		case MSG_EVENT_CLICKED: {
			BString desc, fpath; int32 lno = -1;
			if (message->FindString("desc", &desc) == B_OK) {
				message->FindString("file", &fpath);
				message->FindInt32("lineno", &lno);
				(new AddReminderWindow(this, fCalendarView->Year(), fCalendarView->Month(),
					fCalendarView->SelectedDay(), GetRemindersFilePath(), desc, -1, fpath, lno))->Show();
			}
			break;
		}
		case MSG_CTX_DEL_LAST: DeleteLastReminderForSelectedDay(); break;
		case MSG_REMINDER_ADDED: {
			fIgnoreMonitorUntil = system_time() + 1500000LL;
			BString f1, f2;
			if (message->FindString("file1", &f1) == B_OK && f1.Length() > 0) {
				UndoEntry ue;
				ue.file1 = f1; ue.before1 = fLastKnownFiles[f1]; ue.after1 = ReadWholeFile(f1);
				if (message->FindString("file2", &f2) == B_OK && f2.Length() > 0) {
					ue.file2 = f2; ue.before2 = fLastKnownFiles[f2]; ue.after2 = ReadWholeFile(f2);
				}
				fUndoStack.push_back(ue);
				fRedoStack.clear();
				CacheAllFilesState();
				RebuildMenuBar();
			}
			UpdateIfNeeded();
			LoadRemindersForMonth(); UpdateBottomBoxes(); SetupNodeMonitor(); break;
		}
		case MSG_UNDO: PerformUndo(); break;
		case MSG_REDO: PerformRedo(); break;
		case MSG_CHECK_ALARMS:
			if (fAlarmCooldownUntil > 0 && system_time() >= fAlarmCooldownUntil) {
				fAlarmCooldownUntil = 0;
				fToolBar->SetAlarmCooldown(false);
				if (fTestNotifyItem) fTestNotifyItem->SetEnabled(true);
			}
			UpdateBottomBoxes(); CheckTimedAlarms(false); break;
		case MSG_TEST_NOTIFY:
			if (system_time() < fAlarmCooldownUntil) break;
			fAlarmCooldownUntil = system_time() + 10000000LL;
			fToolBar->SetAlarmCooldown(true);
			if (fTestNotifyItem) fTestNotifyItem->SetEnabled(false);
			CheckTimedAlarms(true); break;
		case MSG_TOGGLE_SUN: { bool sun = !fCalendarView->IsSundayFirst(); fCalendarView->SetSundayFirst(sun); fSundayFirstItem->SetMarked(sun); break; }
		case MSG_TOGGLE_MOON: { fShowMoon = !fShowMoon; fShowMoonItem->SetMarked(fShowMoon); LoadRemindersForMonth(); break; }
		case MSG_OPEN_COLORS: (new CategoryColorsWindow(this, GetRemindersFilePath()))->Show(); break;
		case MSG_COLORS_UPDATED: RefreshCategoryColorsOnly(); break;
		case MSG_TOGGLE_TRAY: {
			BDeskbar db;
			if (db.HasItem("BeRemindTray")) {
				db.RemoveItem("BeRemindTray");
			} else {
				app_info info;
				if (be_app->GetAppInfo(&info) == B_OK)
					db.AddItem(&info.ref);
			}
			RebuildMenuBar();
			break;
		}
		case MSG_VIEW_MONTH: fCalendarView->SetViewMode(CAL_VIEW_MONTH); fToolBar->SetActiveViewMode(0); fViewMonthItem->SetMarked(true); fViewWeekItem->SetMarked(false); fViewDayItem->SetMarked(false); break;
		case MSG_VIEW_WEEK:  fCalendarView->SetViewMode(CAL_VIEW_WEEK);  fToolBar->SetActiveViewMode(1); fViewMonthItem->SetMarked(false); fViewWeekItem->SetMarked(true); fViewDayItem->SetMarked(false); break;
		case MSG_VIEW_DAY:   fCalendarView->SetViewMode(CAL_VIEW_DAY);   fToolBar->SetActiveViewMode(2); fViewMonthItem->SetMarked(false); fViewWeekItem->SetMarked(false); fViewDayItem->SetMarked(true); break;
		case MSG_LANG_PL: gLang = LANG_PL; RebuildMenuBar(); SyncDateControls(); UpdateBottomBoxes(); fToolBar->Invalidate(); fCalendarView->Invalidate(); break;
		case MSG_LANG_EN: gLang = LANG_EN; RebuildMenuBar(); SyncDateControls(); UpdateBottomBoxes(); fToolBar->Invalidate(); fCalendarView->Invalidate(); break;
		case B_NODE_MONITOR:
			if (system_time() < fIgnoreMonitorUntil) break;
			LoadRemindersForMonth(); UpdateBottomBoxes(); SetupNodeMonitor(); break;
		case MSG_EDIT_FILE: case MSG_CTX_EDIT: {
			BString p = GetRemindersFilePath();
			BEntry e(p.String());
			if (e.IsDirectory()) p += "/100-tkremind.rem";
			entry_ref ref; if (get_ref_for_path(p.String(), &ref) == B_OK) be_roster->Launch(&ref);
			break;
		}
		case MSG_ABOUT: {
			BAboutWindow* about = new BAboutWindow("BeRemind", "application/x-vnd.BeRemind");
			about->AddDescription(TR(
				TR("Natywny interfejs graficzny (C++ / Haiku API) dla silnika kalendarza i przypomnień Remind.", "Native graphical front-end (C++ / Haiku API) for the Remind calendar and alarm engine."),
				"Native graphical interface (C++ / Haiku API) for the Remind calendar and alarm engine."));
			about->AddCopyright(2026, "Haiku OS Community");
			about->AddExtraInfo(TR(
				"Oparte na programie Remind (Dianne Skoll).\nPlik danych: ~/.reminders",
				"Powered by Remind (Dianne Skoll).\nData file: ~/.reminders"));
			about->Show();
			break;
		}
		default: BWindow::MessageReceived(message); break;
	}
}

void MainWindow::LoadSettings() {
	BPath path;
	if (find_directory(B_USER_SETTINGS_DIRECTORY, &path) != B_OK) return;
	path.Append("BeRemind");
	BFile file(path.Path(), B_READ_ONLY);
	if (file.InitCheck() != B_OK) {
		BPath oldPath;
		if (find_directory(B_USER_SETTINGS_DIRECTORY, &oldPath) == B_OK) {
			oldPath.Append("HaikuRemind");
			file.SetTo(oldPath.Path(), B_READ_ONLY);
		}
	}
	BMessage msg;
	if (file.InitCheck() != B_OK || msg.Unflatten(&file) != B_OK) return;

	int32 lang = 0, viewMode = 0;
	bool sunFirst = false, showMoon = true;
	BRect frame;
	if (msg.FindInt32("lang", &lang) == B_OK) gLang = (AppLanguage)lang;
	if (msg.FindInt32("view_mode", &viewMode) == B_OK) {
		fCalendarView->SetViewMode((CalendarViewMode)viewMode);
		fToolBar->SetActiveViewMode(viewMode);
	}
	if (msg.FindBool("sunday_first", &sunFirst) == B_OK) fCalendarView->SetSundayFirst(sunFirst);
	if (msg.FindBool("show_moon", &showMoon) == B_OK) fShowMoon = showMoon;
	int32 cCount = 0;
	if (msg.FindInt32("cat_count", &cCount) == B_OK) {
		for (int32 i = 0; i < cCount; i++) {
			BString k; rgb_color c;
			if (msg.FindString("cat_name", i, &k) == B_OK && msg.FindColor("cat_col", i, &c) == B_OK)
				gCustomCategoryColors[k] = c;
		}
	}
	if (msg.FindRect("window_frame", &frame) == B_OK && frame.IsValid()) {
		MoveTo(frame.LeftTop());
		ResizeTo(frame.Width(), frame.Height());
	}
}

void MainWindow::SaveSettings() {
	BPath path;
	if (find_directory(B_USER_SETTINGS_DIRECTORY, &path) != B_OK) return;
	path.Append("BeRemind");
	BMessage msg('stng');
	msg.AddInt32("lang", (int32)gLang);
	msg.AddInt32("view_mode", (int32)fCalendarView->ViewMode());
	msg.AddBool("sunday_first", fCalendarView->IsSundayFirst());
	msg.AddBool("show_moon", fShowMoon);
	msg.AddRect("window_frame", Frame());
	msg.AddInt32("cat_count", (int32)gCustomCategoryColors.size());
	for (std::map<BString, rgb_color>::const_iterator it = gCustomCategoryColors.begin(); it != gCustomCategoryColors.end(); ++it) {
		msg.AddString("cat_name", it->first);
		msg.AddColor("cat_col", it->second);
	}
	BFile file(path.Path(), B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
	if (file.InitCheck() == B_OK) msg.Flatten(&file);
}

BString MainWindow::ReadWholeFile(const BString& path) const {
	BString out;
	FILE* f = fopen(path.String(), "r");
	if (!f) return out;
	char buf[4096];
	size_t n;
	while ((n = fread(buf, 1, sizeof(buf) - 1, f)) > 0) {
		buf[n] = '\0';
		out += buf;
	}
	fclose(f);
	return out;
}

void MainWindow::CacheAllFilesState() {
	fLastKnownFiles.clear();
	std::vector<BString> files = GetAvailableRemFiles(GetRemindersFilePath());
	for (size_t i = 0; i < files.size(); i++)
		fLastKnownFiles[files[i]] = ReadWholeFile(files[i]);
}

static void WriteWholeFile(const BString& path, const BString& data) {
	if (path.Length() == 0) return;
	FILE* f = fopen(path.String(), "w");
	if (f) {
		fwrite(data.String(), 1, data.Length(), f);
		fclose(f);
	}
}

void MainWindow::PerformUndo() {
	if (fUndoStack.empty()) return;
	UndoEntry ue = fUndoStack.back();
	fUndoStack.pop_back();
	fIgnoreMonitorUntil = system_time() + 1500000LL;
	WriteWholeFile(ue.file1, ue.before1);
	if (ue.file2.Length() > 0) WriteWholeFile(ue.file2, ue.before2);
	fRedoStack.push_back(ue);
	CacheAllFilesState();
	RebuildMenuBar();
	LoadRemindersForMonth();
	UpdateBottomBoxes();
}

void MainWindow::PerformRedo() {
	if (fRedoStack.empty()) return;
	UndoEntry ue = fRedoStack.back();
	fRedoStack.pop_back();
	fIgnoreMonitorUntil = system_time() + 1500000LL;
	WriteWholeFile(ue.file1, ue.after1);
	if (ue.file2.Length() > 0) WriteWholeFile(ue.file2, ue.after2);
	fUndoStack.push_back(ue);
	CacheAllFilesState();
	RebuildMenuBar();
	LoadRemindersForMonth();
	UpdateBottomBoxes();
}

void MainWindow::RefreshCategoryColorsOnly() {
	for (std::map<int, std::vector<CalendarEvent> >::iterator it = fDayEvents.begin(); it != fDayEvents.end(); ++it) {
		for (size_t i = 0; i < it->second.size(); i++) {
			if (it->second[i].filePath.Length() > 0)
				it->second[i].color = GetCategoryColorForFile(it->second[i].filePath);
		}
	}
	fCalendarView->SetDayEvents(fDayEvents);
}
