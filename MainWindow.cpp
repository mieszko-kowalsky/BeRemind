#include <AboutWindow.h>
#include "MainWindow.h"
#include "AddReminderWindow.h"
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

enum {
	MSG_PREV_MONTH = 'prvm', MSG_NEXT_MONTH = 'nxtm', MSG_PREV_YEAR = 'prvy', MSG_NEXT_YEAR = 'nxty',
	MSG_MONTH_CHOSEN = 'mchs', MSG_YEAR_CHANGED = 'ychg', MSG_TODAY = 'tdy ', MSG_OPEN_ADV = 'opad',
	MSG_EDIT_FILE = 'edfl', MSG_CHECK_ALARMS = 'chal', MSG_TEST_NOTIFY = 'tstn', MSG_TOGGLE_SUN = 'tgsn',
	MSG_VIEW_MONTH = 'vwmn', MSG_VIEW_WEEK = 'vwwk', MSG_VIEW_DAY = 'vwdy', MSG_LANG_PL = 'lnpl', MSG_LANG_EN = 'lnen', MSG_ABOUT = 'abou', MSG_TOGGLE_MOON = 'tgmn'
};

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
	: BWindow(BRect(60, 40, 1860, 980), "HaikuRemind", B_TITLED_WINDOW,
		B_ASYNCHRONOUS_CONTROLS | B_AUTO_UPDATE_SIZE_LIMITS), fAlarmRunner(NULL), fAlarmCooldownUntil(0), fShowMoon(true)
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

	BFont barFont(be_plain_font); barFont.SetSize(barFont.Size() * 0.92f);

	BButton* prevBtn = new BButton("prev", "<", new BMessage(MSG_PREV_MONTH));
	prevBtn->SetFont(&barFont); prevBtn->SetExplicitMinSize(BSize(24, 24)); prevBtn->SetExplicitMaxSize(BSize(24, 24));
	fTodayBtn = new BButton("today", TR("Dzis", "Today"), new BMessage(MSG_TODAY));
	fTodayBtn->SetFont(&barFont); fTodayBtn->SetExplicitMinSize(BSize(58, 24)); fTodayBtn->SetExplicitMaxSize(BSize(58, 24));
	BButton* nextBtn = new BButton("next", ">", new BMessage(MSG_NEXT_MONTH));
	nextBtn->SetFont(&barFont); nextBtn->SetExplicitMinSize(BSize(24, 24)); nextBtn->SetExplicitMaxSize(BSize(24, 24));

	BGroupView* navGroup = new BGroupView(B_HORIZONTAL, 0);
	BLayoutBuilder::Group<>(navGroup).SetInsets(0).Add(prevBtn).Add(fTodayBtn).Add(nextBtn);

	fMonthMenu = new BPopUpMenu("Miesiac"); fMonthMenu->SetFont(&barFont);
	for (int i = 0; i < 12; i++) {
		BMessage* msg = new BMessage(MSG_MONTH_CHOSEN); msg->AddInt32("month", i + 1);
		fMonthMenu->AddItem(new BMenuItem(MonthName(i + 1), msg));
	}
	fMonthField = new BMenuField("month_field", "", fMonthMenu);
	fMonthField->SetFont(&barFont); fMonthField->SetDivider(0.0f);
	fMonthField->SetExplicitMinSize(BSize(115, 24)); fMonthField->SetExplicitMaxSize(BSize(115, 24));

	BButton* prevYearBtn = new BButton("prev_y", "<", new BMessage(MSG_PREV_YEAR));
	prevYearBtn->SetFont(&barFont); prevYearBtn->SetExplicitMinSize(BSize(24, 24)); prevYearBtn->SetExplicitMaxSize(BSize(24, 24));
	fYearControl = new BTextControl("year_ctrl", "", "2026", new BMessage(MSG_YEAR_CHANGED));
	fYearControl->SetFont(&barFont); fYearControl->SetDivider(0.0f);
	fYearControl->SetExplicitMinSize(BSize(46, 24)); fYearControl->SetExplicitMaxSize(BSize(46, 24));
	BButton* nextYearBtn = new BButton("next_y", ">", new BMessage(MSG_NEXT_YEAR));
	nextYearBtn->SetFont(&barFont); nextYearBtn->SetExplicitMinSize(BSize(24, 24)); nextYearBtn->SetExplicitMaxSize(BSize(24, 24));

	BGroupView* yearGroup = new BGroupView(B_HORIZONTAL, 0);
	BLayoutBuilder::Group<>(yearGroup).SetInsets(0).Add(prevYearBtn).Add(fYearControl).Add(nextYearBtn);

	fClockBox = new BStringView("clock_box", ""); fClockBox->SetFont(&barFont); fClockBox->SetAlignment(B_ALIGN_CENTER);
	BBox* clockFrame = new BBox("clock_frame"); BLayoutBuilder::Group<>(clockFrame).SetInsets(8, 2, 8, 2).Add(fClockBox);

	fQueueBox = new BStringView("queue_box", ""); fQueueBox->SetFont(&barFont); fQueueBox->SetAlignment(B_ALIGN_CENTER);
	BBox* queueFrame = new BBox("queue_frame"); BLayoutBuilder::Group<>(queueFrame).SetInsets(8, 2, 8, 2).Add(fQueueBox);

	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.Add(fMenuBar).Add(fToolBar)
		.AddGroup(B_VERTICAL, 6).SetInsets(8, 4, 8, 6)
			.Add(fHeaderLabel).Add(fCalendarView, 1.0f)
			.AddGroup(B_HORIZONTAL, 0)
				.Add(navGroup).AddStrut(16).Add(fMonthField).AddStrut(16).Add(yearGroup)
				.AddGlue().Add(clockFrame).AddStrut(4).Add(queueFrame)
			.End()
		.End();

	RebuildMenuBar(); SyncDateControls(); LoadRemindersForMonth(); UpdateBottomBoxes(); SetupNodeMonitor();
	BMessage alarmMsg(MSG_CHECK_ALARMS);
	fAlarmRunner = new BMessageRunner(BMessenger(this), &alarmMsg, 5000000LL);
	CheckTimedAlarms(false);
}

MainWindow::~MainWindow() { delete fAlarmRunner; stop_watching(BMessenger(this)); }
bool MainWindow::QuitRequested() { be_app->PostMessage(B_QUIT_REQUESTED); return true; }

void MainWindow::RebuildMenuBar() {
	while (fMenuBar->CountItems() > 0) delete fMenuBar->RemoveItem((int32)0);

	BMenu* fileMenu = new BMenu(TR("Plik", "File"));
	fileMenu->AddItem(new IconMenuItem(TR("Nowe przypomnienie...", "New reminder..."), new BMessage(MSG_OPEN_ADV), MakeSmallIcon(0), 'N'));
	fileMenu->AddItem(new IconMenuItem(TR("Edytuj plik ~/.reminders...", "Edit ~/.reminders file..."), new BMessage(MSG_EDIT_FILE), MakeSmallIcon(1), 'E'));
	fileMenu->AddSeparatorItem();
	fileMenu->AddItem(new IconMenuItem(TR("O HaikuRemind...", "About HaikuRemind..."), new BMessage(MSG_ABOUT), MakeSmallIcon(2)));
	fileMenu->AddSeparatorItem();
	fileMenu->AddItem(new IconMenuItem(TR("Zakoncz", "Quit"), new BMessage(B_QUIT_REQUESTED), MakeSmallIcon(7), 'Q'));
	fMenuBar->AddItem(fileMenu);

	BMenu* navMenu = new BMenu(TR("Nawigacja", "Navigation"));
	navMenu->AddItem(new IconMenuItem(TR("Dzisiaj", "Today"), new BMessage(MSG_TODAY), MakeSmallIcon(2), 'T'));
	navMenu->AddItem(new IconMenuItem(TR("Poprzedni krok", "Previous step"), new BMessage(MSG_PREV_MONTH), MakeSmallIcon(8), B_LEFT_ARROW));
	navMenu->AddItem(new IconMenuItem(TR("Nastepny krok", "Next step"), new BMessage(MSG_NEXT_MONTH), MakeSmallIcon(9), B_RIGHT_ARROW));
	navMenu->AddSeparatorItem();
	fTestNotifyItem = new IconMenuItem(TR("Pokaz alarmy na dzis", "Show today's alarms"), new BMessage(MSG_TEST_NOTIFY), MakeSmallIcon(3), 'A');
	fTestNotifyItem->SetEnabled(system_time() >= fAlarmCooldownUntil);
	navMenu->AddItem(fTestNotifyItem);
	navMenu->AddSeparatorItem();
	fSundayFirstItem = new IconMenuItem(TR("Tydzien zaczyna sie od Niedzieli", "Week starts on Sunday"), new BMessage(MSG_TOGGLE_SUN), MakeSmallIcon(5), 'W');
	fSundayFirstItem->SetMarked(fCalendarView->IsSundayFirst());
	navMenu->AddItem(fSundayFirstItem);
	fMenuBar->AddItem(navMenu);

	BMenu* viewMenu = new BMenu(TR("Widok", "View"));
	fViewMonthItem = new IconMenuItem(TR("Miesiac", "Month"), new BMessage(MSG_VIEW_MONTH), MakeSmallIcon(4), '1');
	fViewMonthItem->SetMarked(fCalendarView->ViewMode() == CAL_VIEW_MONTH);
	fViewWeekItem = new IconMenuItem(TR("Tydzien", "Week"), new BMessage(MSG_VIEW_WEEK), MakeSmallIcon(5), '2');
	fViewWeekItem->SetMarked(fCalendarView->ViewMode() == CAL_VIEW_WEEK);
	fViewDayItem = new IconMenuItem(TR("Dzien", "Day"), new BMessage(MSG_VIEW_DAY), MakeSmallIcon(6), '3');
	fViewDayItem->SetMarked(fCalendarView->ViewMode() == CAL_VIEW_DAY);
	viewMenu->AddItem(fViewMonthItem); viewMenu->AddItem(fViewWeekItem); viewMenu->AddItem(fViewDayItem);
	viewMenu->AddSeparatorItem();
	fShowMoonItem = new IconMenuItem(TR("Pokazuj fazy ksiezyca", "Show moon phases"), new BMessage(MSG_TOGGLE_MOON), MakeSmallIcon(2), 'M');
	fShowMoonItem->SetMarked(fShowMoon);
	viewMenu->AddItem(fShowMoonItem);
	fMenuBar->AddItem(viewMenu);

	BMenu* langMenu = new BMenu(TR("Jezyk / Language", "Language / Jezyk"));
	fLangPlItem = new IconMenuItem("Polski", new BMessage(MSG_LANG_PL), MakeSmallIcon(10)); fLangPlItem->SetMarked(gLang == LANG_PL);
	fLangEnItem = new IconMenuItem("English", new BMessage(MSG_LANG_EN), MakeSmallIcon(11)); fLangEnItem->SetMarked(gLang == LANG_EN);
	langMenu->AddItem(fLangPlItem); langMenu->AddItem(fLangEnItem);
	fMenuBar->AddItem(langMenu);
}

void MainWindow::SyncDateControls() {
	int m = fCalendarView->Month(), y = fCalendarView->Year();
	fTodayBtn->SetLabel(TR("Dzis", "Today"));
	for (int i = 0; i < 12; i++) if (fMonthMenu->ItemAt(i)) fMonthMenu->ItemAt(i)->SetLabel(MonthName(i + 1));
	if (m >= 1 && m <= 12) {
		fMonthMenu->ItemAt(m - 1)->SetMarked(true);
		BString hdr; hdr.SetToFormat("%s %d", MonthName(m), y); fHeaderLabel->SetText(hdr.String());
		BString winTitle; winTitle.SetToFormat("HaikuRemind - %s %d", MonthName(m), y); SetTitle(winTitle.String());
	}
	BString yStr; yStr.SetToFormat("%d", y); fYearControl->SetText(yStr.String());
}

BString MainWindow::GetRemindersFilePath() const {
	BPath path; find_directory(B_USER_DIRECTORY, &path); path.Append(".reminders");
	return BString(path.Path());
}

void MainWindow::SetupNodeMonitor() {
	BString remFile = GetRemindersFilePath();
	BEntry testEntry(remFile.String());
	if (!testEntry.Exists()) {
		FILE* initFile = fopen(remFile.String(), "w");
		if (initFile) {
			fputs("# Plik konfiguracji przypomnien HaikuRemind (~/.reminders)\n# Przyklad: REM Dec 25 MSG Boze Narodzenie\n\n", initFile);
			fclose(initFile);
		}
	}
	BEntry entry(remFile.String()); node_ref nref;
	if (entry.GetNodeRef(&nref) == B_OK) watch_node(&nref, B_WATCH_STAT, BMessenger(this));
}

void MainWindow::LoadRemindersForMonth() {
	fDayEvents.clear();
	fMoonPhases.clear();
	int y = fCalendarView->Year(), m = fCalendarView->Month();
	const char* engM[] = { "Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec" };
	BString cmd;
	if (fShowMoon) {
		FILE* mf = fopen("/tmp/haikuremind_moon.rem", "w");
		if (mf) {
			for (int ph = 0; ph < 4; ph++) {
				fprintf(mf, "SET md%d moondate(%d, '%04d-%02d-01')\n", ph, ph, y, m);
				fprintf(mf, "REM [md%d] MSG __MOON__%d|[moontime(%d, md%d)]\n", ph, ph, ph, ph);
				fprintf(mf, "SET md2_%d moondate(%d, md%d + 1)\n", ph, ph, ph);
				fprintf(mf, "REM [md2_%d] MSG __MOON__%d|[moontime(%d, md2_%d)]\n", ph, ph, ph, ph);
			}
			fclose(mf);
		}
		cmd.SetToFormat("remind -s+5 \"%s\" 1 %s %d 2>/dev/null; remind -s+5 /tmp/haikuremind_moon.rem 1 %s %d 2>/dev/null",
			GetRemindersFilePath().String(), engM[m - 1], y, engM[m - 1], y);
	} else {
		cmd.SetToFormat("remind -s+5 \"%s\" 1 %s %d 2>/dev/null", GetRemindersFilePath().String(), engM[m - 1], y);
	}
	FILE* pipe = popen(cmd.String(), "r"); if (!pipe) return;
	char line[1024];
	while (fgets(line, sizeof(line), pipe)) {
		int ry, rm, rd;
		if (sscanf(line, "%d/%d/%d", &ry, &rm, &rd) == 3 && ry == y && rm == m) {
			if (strstr(line, "__MOON__") != NULL) {
				char* pipePos = strchr(line, '|');
				if (pipePos && pipePos > line) {
					int ph = atoi(pipePos - 1);
					char tStr[64] = "";
					sscanf(pipePos + 1, "%63s", tStr);
					MoonPhaseInfo mi = { ph, BString(tStr) };
					fMoonPhases[rd] = mi;
				}
			} else {
				char c2[64], c3[64], c4[64], c5[64], rest[1024];
				if (sscanf(line, "%d/%d/%d %63s %63s %63s %63s %[^\n]", &ry, &rm, &rd, c2, c3, c4, c5, rest) == 8)
					fDayEvents[rd].push_back(BString(rest));
			}
		}
	}
	pclose(pipe);
	fCalendarView->SetDayEvents(fDayEvents);
	fCalendarView->SetMoonPhases(fMoonPhases);
}

void MainWindow::UpdateBottomBoxes() {
	time_t now = time(NULL); struct tm* t = localtime(&now);
	BString clockStr; clockStr.SetToFormat("%d %s %d %02d:%02d",
		t->tm_mday, ShortMonthName(t->tm_mon + 1), t->tm_year + 1900, t->tm_hour, t->tm_min);
	fClockBox->SetText(clockStr.String());

	int d = fCalendarView->SelectedDay(), count = 0;
	std::map<int, std::vector<BString> >::const_iterator it = fDayEvents.find(d);
	if (it != fDayEvents.end()) count = (int)it->second.size();

	BString queueStr;
	if (count == 0) queueStr.SetToFormat("%02d.%02d: %s", d, fCalendarView->Month(), TR("brak wpisow", "no entries"));
	else queueStr.SetToFormat("%02d.%02d: %d %s", d, fCalendarView->Month(), count, TR("wpis(ow)", "item(s)"));
	fQueueBox->SetText(queueStr.String());
}

void MainWindow::OpenAddDialog() {
	(new AddReminderWindow(this, fCalendarView->Year(), fCalendarView->Month(),
		fCalendarView->SelectedDay(), GetRemindersFilePath()))->Show();
}

void MainWindow::DeleteLastReminderForSelectedDay() {
	int d = fCalendarView->SelectedDay();
	std::map<int, std::vector<BString> >::iterator it = fDayEvents.find(d);
	if (it == fDayEvents.end() || it->second.empty()) return;

	BString targetDesc = it->second.back(), remFile = GetRemindersFilePath(), tmpFile(remFile);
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
					note.SetGroup("HaikuRemind"); note.SetMessageID(key);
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
		note.SetGroup("HaikuRemind"); note.SetTitle("HaikuRemind");
		note.SetContent(TR("Brak zaplanowanych przypomnien na dzisiaj.", "No reminders scheduled for today."));
		note.SetIcon(icon); note.Send(); delete icon;
	}
}

void MainWindow::MessageReceived(BMessage* message) {
	switch (message->what) {
		case MSG_PREV_MONTH: fCalendarView->StepPrev(); SyncDateControls(); LoadRemindersForMonth(); UpdateBottomBoxes(); break;
		case MSG_NEXT_MONTH: fCalendarView->StepNext(); SyncDateControls(); LoadRemindersForMonth(); UpdateBottomBoxes(); break;
		case MSG_PREV_YEAR:  fCalendarView->SetMonth(fCalendarView->Year() - 1, fCalendarView->Month()); SyncDateControls(); LoadRemindersForMonth(); UpdateBottomBoxes(); break;
		case MSG_NEXT_YEAR:  fCalendarView->SetMonth(fCalendarView->Year() + 1, fCalendarView->Month()); SyncDateControls(); LoadRemindersForMonth(); UpdateBottomBoxes(); break;
		case MSG_MONTH_CHOSEN: {
			int32 m; if (message->FindInt32("month", &m) == B_OK) { fCalendarView->SetMonth(fCalendarView->Year(), m); LoadRemindersForMonth(); UpdateBottomBoxes(); } break;
		}
		case MSG_YEAR_CHANGED: {
			int y = atoi(fYearControl->Text());
			if (y >= 1970 && y <= 2100) { fCalendarView->SetMonth(y, fCalendarView->Month()); LoadRemindersForMonth(); UpdateBottomBoxes(); }
			else SyncDateControls();
			break;
		}
		case MSG_TODAY: case MSG_CTX_TODAY: fCalendarView->GoToday(); SyncDateControls(); LoadRemindersForMonth(); UpdateBottomBoxes(); break;
		case MSG_DATE_SELECTED: UpdateBottomBoxes(); break;
		case MSG_DATE_INVOKED: case MSG_OPEN_ADV: case MSG_CTX_ADD: {
			UpdateBottomBoxes(); int32 hour = -1; message->FindInt32("hour", &hour);
			(new AddReminderWindow(this, fCalendarView->Year(), fCalendarView->Month(),
				fCalendarView->SelectedDay(), GetRemindersFilePath(), "", hour))->Show(); break;
		}
		case MSG_EVENT_CLICKED: {
			BString desc;
			if (message->FindString("desc", &desc) == B_OK) {
				(new AddReminderWindow(this, fCalendarView->Year(), fCalendarView->Month(),
					fCalendarView->SelectedDay(), GetRemindersFilePath(), desc))->Show();
			}
			break;
		}
		case MSG_CTX_DEL_LAST: DeleteLastReminderForSelectedDay(); break;
		case MSG_REMINDER_ADDED: LoadRemindersForMonth(); UpdateBottomBoxes(); break;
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
		case MSG_VIEW_MONTH: fCalendarView->SetViewMode(CAL_VIEW_MONTH); fToolBar->SetActiveViewMode(0); fViewMonthItem->SetMarked(true); fViewWeekItem->SetMarked(false); fViewDayItem->SetMarked(false); break;
		case MSG_VIEW_WEEK:  fCalendarView->SetViewMode(CAL_VIEW_WEEK);  fToolBar->SetActiveViewMode(1); fViewMonthItem->SetMarked(false); fViewWeekItem->SetMarked(true); fViewDayItem->SetMarked(false); break;
		case MSG_VIEW_DAY:   fCalendarView->SetViewMode(CAL_VIEW_DAY);   fToolBar->SetActiveViewMode(2); fViewMonthItem->SetMarked(false); fViewWeekItem->SetMarked(false); fViewDayItem->SetMarked(true); break;
		case MSG_LANG_PL: gLang = LANG_PL; RebuildMenuBar(); SyncDateControls(); UpdateBottomBoxes(); fToolBar->Invalidate(); fCalendarView->Invalidate(); break;
		case MSG_LANG_EN: gLang = LANG_EN; RebuildMenuBar(); SyncDateControls(); UpdateBottomBoxes(); fToolBar->Invalidate(); fCalendarView->Invalidate(); break;
		case B_NODE_MONITOR: LoadRemindersForMonth(); UpdateBottomBoxes(); SetupNodeMonitor(); break;
		case MSG_EDIT_FILE: case MSG_CTX_EDIT: { entry_ref ref; if (get_ref_for_path(GetRemindersFilePath().String(), &ref) == B_OK) be_roster->Launch(&ref); break; }
		case MSG_ABOUT: {
			BAboutWindow* about = new BAboutWindow("HaikuRemind", "application/x-vnd.HaikuRemind");
			about->AddDescription(TR(
				"Natywny interfejs graficzny (C++ / Haiku API) dla silnika kalendarza i przypomnien Remind.",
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
