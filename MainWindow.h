#ifndef MAIN_WINDOW_H
#define MAIN_WINDOW_H

#include <Window.h>
#include <Button.h>
#include <StringView.h>
#include <TextControl.h>
#include <PopUpMenu.h>
#include <MenuField.h>
#include <MenuBar.h>
#include <MessageRunner.h>
#include <Bitmap.h>
#include <String.h>
#include <vector>
#include <map>
#include <set>
#include "CalendarView.h"
#include "ToolBarView.h"

class MainWindow : public BWindow {
public:
	MainWindow();
	virtual ~MainWindow();
	virtual void MessageReceived(BMessage* message);
	virtual bool QuitRequested();

private:
	void RebuildMenuBar();
	void LoadRemindersForMonth();
	void UpdateBottomBoxes();
	void SyncDateControls();
	void DeleteLastReminderForSelectedDay();
	void OpenAddDialog();
	void CheckTimedAlarms(bool forceShowToday = false);
	void SetupNodeMonitor();
	void LoadSettings();
	void SaveSettings();
	BBitmap* MakeSmallIcon(int type) const;
	BBitmap* MakeAppIcon() const;
	BString GetRemindersFilePath() const;

	BMenuBar* fMenuBar;
	BMenuItem* fSundayFirstItem;
	BMenuItem* fViewMonthItem;
	BMenuItem* fViewWeekItem;
	BMenuItem* fViewDayItem;
	BMenuItem* fShowMoonItem;
	BMenuItem* fLangPlItem;
	BMenuItem* fLangEnItem;
	BMenuItem* fTestNotifyItem;
	ToolBarView* fToolBar;
	BStringView* fHeaderLabel;
	CalendarView* fCalendarView;
	BButton* fTodayBtn;
	BPopUpMenu* fMonthMenu;
	BMenuField* fMonthField;
	BTextControl* fYearControl;
	BStringView* fClockBox;
	BStringView* fQueueBox;
	BMessageRunner* fAlarmRunner;
	bigtime_t fAlarmCooldownUntil;
	bool fShowMoon;
	bigtime_t fIgnoreMonitorUntil;
	std::map<int, std::vector<CalendarEvent> > fDayEvents;
	std::map<int, MoonPhaseInfo> fMoonPhases;
	std::set<BString> fTriggeredAlarms;
};

#endif
