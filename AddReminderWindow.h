#ifndef ADD_REMINDER_WINDOW_H
#define ADD_REMINDER_WINDOW_H

#include <Window.h>
#include <TextControl.h>
#include <MenuField.h>
#include <PopUpMenu.h>
#include <CheckBox.h>
#include <RadioButton.h>
#include <StringView.h>
#include <String.h>

#define MSG_REMINDER_ADDED 'rmad'

class AddReminderWindow : public BWindow {
public:
	AddReminderWindow(BWindow* target, int year, int month, int day, const BString& remFile,
		const BString& editDesc = "", int initialHour = -1);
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
	BString fRemFile;
	BString fOriginalLine;
	bool fIsEditMode;

	// 3 tryby daty z TkRemind
	BRadioButton* fModeExactRadio;
	BCheckBox* fRepeatEveryCheck;
	BTextControl* fEveryDaysControl;

	BRadioButton* fModeOnOrAfterRadio;
	BPopUpMenu* fAfterWeekdayMenu;

	BRadioButton* fModeNthInMonthRadio;
	BPopUpMenu* fNthMenu;
	BPopUpMenu* fNthWeekdayMenu;

	// Wygasniecie (Expire after / UNTIL)
	BCheckBox* fExpireCheck;
	BTextControl* fExpireControl;

	// Wyprzedzenie (Issue N days in advance + not counting holidays/weekend)
	BCheckBox* fAdvanceCheck;
	BTextControl* fAdvanceDaysControl;
	BCheckBox* fAdvanceWorkdaysCheck;

	// Dni weekendu (Weekend is: Sun..Sat)
	BCheckBox* fWeekendChecks[7];

	// Przypomnienie czasowe
	BCheckBox* fTimedCheck;
	BTextControl* fTimeControl;
	BCheckBox* fWarnCheck;
	BTextControl* fWarnMinsControl;
	BCheckBox* fRepeatMinsCheck;
	BTextControl* fRepeatMinsControl;

	// Zachowanie w swieta/weekendy (4 opcje radiowe)
	BRadioButton* fHolidayAsUsualRadio;
	BRadioButton* fHolidaySkipRadio;
	BRadioButton* fHolidayBeforeRadio;
	BRadioButton* fHolidayAfterRadio;

	// Typ wpisu i tresc (Body)
	BPopUpMenu* fTypeMenu;
	BTextControl* fBodyControl;
	BStringView* fPreviewLabel;
};

#endif
