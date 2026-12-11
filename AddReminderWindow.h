#ifndef ADD_REMINDER_WINDOW_H
#define ADD_REMINDER_WINDOW_H

#include <Window.h>
#include <TextControl.h>
#include <TextView.h>
#include <MenuField.h>
#include <PopUpMenu.h>
#include <CheckBox.h>
#include <RadioButton.h>
#include <StringView.h>
#include <String.h>
#include <vector>

#define MSG_REMINDER_ADDED 'rmad'

class AddReminderWindow : public BWindow {
public:
	AddReminderWindow(BWindow* target, int year, int month, int day, const BString& remFile,
		const BString& editDesc = "", int initialHour = -1, const BString& knownFile = "", int knownLine = -1);
	virtual ~AddReminderWindow();

	virtual void MessageReceived(BMessage* message);

private:
	void ParseExistingRule(const BString& searchDesc);
	BString BuildRuleString() const;
	void UpdatePreview();
	void SaveReminder();
	void DeleteReminder();

	BWindow* fTarget;
	int fYear;
	int fMonth;
	int fDay;
	int fOrigYear;
	int fOrigMonth;
	int fOrigDay;
	int fKnownLine;
	BString fRemFile;
	BString fOriginalLine;
	BString fMatchedFile;
	bool fIsEditMode;

	// 3 tryby daty
	BRadioButton* fModeExactRadio;
	BPopUpMenu* fDayMenu;
	BPopUpMenu* fMonthMenu;
	BPopUpMenu* fYearMenu;
	int fBaseYear;
	bool fEveryDay;
	bool fEveryMonth;
	bool fEveryYear;

	BCheckBox* fRepeatEveryCheck;
	BTextControl* fEveryDaysControl;

	BRadioButton* fModeOnOrAfterRadio;
	BPopUpMenu* fAfterNthMenu;
	BPopUpMenu* fAfterWeekdayMenu;

	BRadioButton* fModeNthInMonthRadio;
	BPopUpMenu* fNthMenu;
	BPopUpMenu* fNthWeekdayMenu;

	// Wygasniecie (3 listy rozwijane)
	BCheckBox* fExpireCheck;
	BPopUpMenu* fExpDayMenu;
	BPopUpMenu* fExpMonthMenu;
	BPopUpMenu* fExpYearMenu;

	// Wyprzedzenie i dni wolne
	BCheckBox* fAdvanceCheck;
	BTextControl* fAdvanceDaysControl;
	BCheckBox* fAdvanceWorkdaysCheck;
	BCheckBox* fWeekendChecks[7];

	// Przypomnienie czasowe + Duration
	BCheckBox* fTimedCheck;
	BTextControl* fTimeHourControl;
	BTextControl* fTimeMinControl;
	BCheckBox* fWarnCheck;
	BTextControl* fWarnMinsControl;
	BCheckBox* fRepeatMinsCheck;
	BTextControl* fRepeatMinsControl;

	BCheckBox* fDurationCheck;
	BTextControl* fDurHourControl;
	BTextControl* fDurMinControl;

	// Sekcja TODO
	BCheckBox* fTodoCheck;
	BTextControl* fCompleteThroughControl;
	BTextControl* fMaxOverdueControl;

	// Zachowanie w swieta/weekendy
	BRadioButton* fHolidayAsUsualRadio;
	BRadioButton* fHolidaySkipRadio;
	BRadioButton* fHolidayBeforeRadio;
	BRadioButton* fHolidayAfterRadio;

	// Typ wpisu, plik, Summary, Location, URL, Description
	BPopUpMenu* fTypeMenu;
	BPopUpMenu* fFileMenu;
	std::vector<BString> fAvailableFiles;
	BTextControl* fSummaryControl;
	BTextControl* fLocationControl;
	BTextControl* fUrlControl;
	BTextView* fDescView;
	BTextView* fPreviewView;
};

#endif
