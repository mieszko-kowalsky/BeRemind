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
#include <vector>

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
	int fOrigYear;
	int fOrigMonth;
	int fOrigDay;
	BString fRemFile;
	BString fOriginalLine;
	BString fMatchedFile;
	bool fIsEditMode;

	// 3 tryby daty + listy wyboru dnia, miesiaca i roku
	BRadioButton* fModeExactRadio;
	BPopUpMenu* fDayMenu;
	BPopUpMenu* fMonthMenu;
	BPopUpMenu* fYearMenu;
	int fBaseYear;

	BCheckBox* fRepeatEveryCheck;
	BTextControl* fEveryDaysControl;

	BRadioButton* fModeOnOrAfterRadio;
	BPopUpMenu* fAfterWeekdayMenu;

	BRadioButton* fModeNthInMonthRadio;
	BPopUpMenu* fNthMenu;
	BPopUpMenu* fNthWeekdayMenu;

	// Wygasniecie, wyprzedzenie i dni wolne
	BCheckBox* fExpireCheck;
	BTextControl* fExpireControl;

	BCheckBox* fAdvanceCheck;
	BTextControl* fAdvanceDaysControl;
	BCheckBox* fAdvanceWorkdaysCheck;

	BCheckBox* fWeekendChecks[7];

	// Przypomnienie czasowe
	BCheckBox* fTimedCheck;
	BTextControl* fTimeControl;
	BCheckBox* fWarnCheck;
	BTextControl* fWarnMinsControl;
	BCheckBox* fRepeatMinsCheck;
	BTextControl* fRepeatMinsControl;

	// Zachowanie w swieta/weekendy
	BRadioButton* fHolidayAsUsualRadio;
	BRadioButton* fHolidaySkipRadio;
	BRadioButton* fHolidayBeforeRadio;
	BRadioButton* fHolidayAfterRadio;

	// Typ wpisu i tresc
	BPopUpMenu* fTypeMenu;
	BPopUpMenu* fFileMenu;
	std::vector<BString> fAvailableFiles;
	BTextControl* fBodyControl;
	BStringView* fPreviewLabel;
};

#endif
