#ifndef CALENDAR_VIEW_H
#define CALENDAR_VIEW_H

#include <View.h>
#include <Message.h>
#include <String.h>
#include <vector>
#include <map>
#include <ctime>

#define MSG_DATE_SELECTED 'dtsl'
#define MSG_DATE_INVOKED  'dtin'
#define MSG_EVENT_CLICKED 'evcl'
#define MSG_CTX_ADD       'cxad'
#define MSG_CTX_DEL_LAST  'cxdl'
#define MSG_CTX_TODAY     'cxtd'
#define MSG_CTX_EDIT      'cxed'

enum CalendarViewMode {
	CAL_VIEW_MONTH = 0,
	CAL_VIEW_WEEK  = 1,
	CAL_VIEW_DAY   = 2
};

struct MoonPhaseInfo {
	int phase;
	BString timeStr;
};

struct EventHitBox {
	BRect rect;
	int day;
	BString desc;
};

class CalendarView : public BView {
public:
	CalendarView(const char* name);
	virtual ~CalendarView();

	virtual void Draw(BRect updateRect);
	virtual void MouseDown(BPoint where);
	virtual void AttachedToWindow();

	void SetMonth(int year, int month);
	void StepNext();
	void StepPrev();
	void GoToday();

	void SetViewMode(CalendarViewMode mode);
	CalendarViewMode ViewMode() const { return fViewMode; }

	void SetSundayFirst(bool sundayFirst);
	bool IsSundayFirst() const { return fSundayFirst; }

	int Year() const { return fYear; }
	int Month() const { return fMonth; }
	int SelectedDay() const { return fSelectedDay; }

	void SetDayEvents(const std::map<int, std::vector<BString> >& events);
	void SetMoonPhases(const std::map<int, MoonPhaseInfo>& moons);

private:
	int DaysInMonth(int year, int month) const;
	int FirstWeekdayOfMonth(int year, int month) const;
	int ExtractHour(const BString& text) const;
	void ShiftSelectedDays(int deltaDays);
	void DrawMonthView(BRect bounds);
	void DrawWeekView(BRect bounds);
	void DrawDayView(BRect bounds);
	void ShowContextMenu(BPoint screenWhere, bool hasEvents);

	int fYear;
	int fMonth;
	int fSelectedDay;
	int fTodayYear;
	int fTodayMonth;
	int fTodayDay;
	bool fSundayFirst;
	CalendarViewMode fViewMode;
	std::map<int, std::vector<BString> > fDayEvents;
	std::map<int, MoonPhaseInfo> fMoonPhases;
	std::vector<EventHitBox> fEventHitBoxes;
};

#endif
