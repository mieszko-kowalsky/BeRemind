#include "AddReminderWindow.h"
#include "Lang.h"
#include <LayoutBuilder.h>
#include <Button.h>
#include <MenuItem.h>
#include <Alert.h>
#include <Box.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>

enum { MSG_SAVE_REM = 'svrm', MSG_DEL_REM = 'dlrm', MSG_UPDATE_PREV = 'uppr' };

AddReminderWindow::AddReminderWindow(BWindow* target, int year, int month, int day,
	const BString& remFile, const BString& editDesc, int initialHour)
	: BWindow(BRect(120, 60, 780, 680), "Przypomnienie", B_TITLED_WINDOW_LOOK,
		B_NORMAL_WINDOW_FEEL, B_NOT_RESIZABLE | B_ASYNCHRONOUS_CONTROLS | B_AUTO_UPDATE_SIZE_LIMITS),
	fTarget(target), fYear(year), fMonth(month), fDay(day), fRemFile(remFile),
	fIsEditMode(editDesc.Length() > 0)
{
	BString title;
	title.SetToFormat(fIsEditMode
		? TR("Edytuj przypomnienie (%02d %s %d)", "Edit reminder (%02d %s %d)")
		: TR("Nowe przypomnienie (%02d %s %d)", "Add reminder (%02d %s %d)"),
		fDay, MonthName(fMonth), fYear);
	SetTitle(title.String());

	struct tm dt = {}; dt.tm_year = fYear - 1900; dt.tm_mon = fMonth - 1; dt.tm_mday = fDay; mktime(&dt);

	// 1. Sekcja: Regula daty
	BBox* dateBox = new BBox("date_box");
	dateBox->SetLabel(TR("Reguła daty", "Date specification"));

	BString exactLbl; exactLbl.SetToFormat("%02d %s %d", fDay, MonthName(fMonth), fYear);
	fModeExactRadio = new BRadioButton("m_exact", exactLbl.String(), new BMessage(MSG_UPDATE_PREV));
	fModeExactRadio->SetValue(B_CONTROL_ON);
	fModeExactRadio->SetExplicitMinSize(BSize(160, B_SIZE_UNSET));

	fRepeatEveryCheck = new BCheckBox("rep_ev", TR("powtarzaj co", "repeating every"), new BMessage(MSG_UPDATE_PREV));
	fEveryDaysControl = new BTextControl("ev_d", "", "1", new BMessage(MSG_UPDATE_PREV));
	fEveryDaysControl->SetDivider(0.0f);
	fEveryDaysControl->SetExplicitMinSize(BSize(38, B_SIZE_UNSET));
	fEveryDaysControl->SetExplicitMaxSize(BSize(38, B_SIZE_UNSET));
	fEveryDaysControl->SetModificationMessage(new BMessage(MSG_UPDATE_PREV));

	fModeOnOrAfterRadio = new BRadioButton("m_after", TR("Najbliższy dzień tygodnia od daty:", "Day of week on or after date:"), new BMessage(MSG_UPDATE_PREV));
	fAfterWeekdayMenu = new BPopUpMenu("Dzień");
	for (int i = 0; i < 7; i++) fAfterWeekdayMenu->AddItem(new BMenuItem(FullWeekdayName(i), new BMessage(MSG_UPDATE_PREV)));
	fAfterWeekdayMenu->ItemAt(dt.tm_wday)->SetMarked(true);
	BMenuField* afterWdField = new BMenuField("awd", "", fAfterWeekdayMenu);
	afterWdField->SetDivider(0.0f);
	afterWdField->SetExplicitMinSize(BSize(130, B_SIZE_UNSET));

	fModeNthInMonthRadio = new BRadioButton("m_nth", TR("Wybrany tydzień w miesiącu:", "Ordinal weekday in month:"), new BMessage(MSG_UPDATE_PREV));
	const char* nthPl[] = { "Pierwszy", "Drugi", "Trzeci", "Czwarty", "Ostatni" };
	const char* nthEn[] = { "First", "Second", "Third", "Fourth", "Last" };
	fNthMenu = new BPopUpMenu("Który");
	for (int i = 0; i < 5; i++) fNthMenu->AddItem(new BMenuItem(TR(nthPl[i], nthEn[i]), new BMessage(MSG_UPDATE_PREV)));
	int nthIdx = (fDay - 1) / 7; if (nthIdx > 4) nthIdx = 4;
	fNthMenu->ItemAt(nthIdx)->SetMarked(true);
	BMenuField* nthField = new BMenuField("nth", "", fNthMenu);
	nthField->SetDivider(0.0f);
	nthField->SetExplicitMinSize(BSize(105, B_SIZE_UNSET));

	fNthWeekdayMenu = new BPopUpMenu("DzieńM");
	for (int i = 0; i < 7; i++) fNthWeekdayMenu->AddItem(new BMenuItem(FullWeekdayName(i), new BMessage(MSG_UPDATE_PREV)));
	fNthWeekdayMenu->ItemAt(dt.tm_wday)->SetMarked(true);
	BMenuField* nthWdField = new BMenuField("nthwd", "", fNthWeekdayMenu);
	nthWdField->SetDivider(0.0f);
	nthWdField->SetExplicitMinSize(BSize(130, B_SIZE_UNSET));

	BLayoutBuilder::Group<>(dateBox, B_VERTICAL, 6)
		.SetInsets(12, 20, 12, 10)
		.AddGroup(B_HORIZONTAL, 6)
			.Add(fModeExactRadio).Add(fRepeatEveryCheck).Add(fEveryDaysControl)
			.Add(new BStringView("days_lbl", TR("dni", "day(s)"))).AddGlue()
		.End()
		.AddGroup(B_HORIZONTAL, 6)
			.Add(fModeOnOrAfterRadio).AddGlue().Add(afterWdField)
		.End()
		.AddGroup(B_HORIZONTAL, 6)
			.Add(fModeNthInMonthRadio).AddGlue().Add(nthField).Add(nthWdField)
		.End();

	// 2. Sekcja: Opcje czasu i powiadomien
	BBox* optBox = new BBox("opt_box");
	optBox->SetLabel(TR("Czas, wyprzedzenie i dni wolne", "Timing, advance notice & weekends"));

	fExpireCheck = new BCheckBox("exp_chk", TR("Wygasa po:", "Expire after:"), new BMessage(MSG_UPDATE_PREV));
	BString expDef; expDef.SetToFormat("%04d-12-31", fYear);
	fExpireControl = new BTextControl("exp_txt", "", expDef.String(), new BMessage(MSG_UPDATE_PREV));
	fExpireControl->SetDivider(0.0f);
	fExpireControl->SetExplicitMinSize(BSize(95, B_SIZE_UNSET));
	fExpireControl->SetExplicitMaxSize(BSize(95, B_SIZE_UNSET));
	fExpireControl->SetModificationMessage(new BMessage(MSG_UPDATE_PREV));

	fAdvanceCheck = new BCheckBox("adv_chk", TR("Powiadom", "Issue"), new BMessage(MSG_UPDATE_PREV));
	fAdvanceDaysControl = new BTextControl("adv_d", "", "3", new BMessage(MSG_UPDATE_PREV));
	fAdvanceDaysControl->SetDivider(0.0f);
	fAdvanceDaysControl->SetExplicitMinSize(BSize(36, B_SIZE_UNSET));
	fAdvanceDaysControl->SetExplicitMaxSize(BSize(36, B_SIZE_UNSET));
	fAdvanceDaysControl->SetModificationMessage(new BMessage(MSG_UPDATE_PREV));
	fAdvanceWorkdaysCheck = new BCheckBox("adv_wd", TR("dni wcześniej (bez świąt i weekendów)", "day(s) in advance (excluding holidays/weekends)"), new BMessage(MSG_UPDATE_PREV));

	const char* wkPl[] = { "Nd", "Pn", "Wt", "Śr", "Cz", "Pt", "Sb" };
	const char* wkEn[] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
	for (int i = 0; i < 7; i++) {
		fWeekendChecks[i] = new BCheckBox(wkEn[i], TR(wkPl[i], wkEn[i]), new BMessage(MSG_UPDATE_PREV));
		if (i == 0 || i == 6) fWeekendChecks[i]->SetValue(B_CONTROL_ON);
	}

	fTimedCheck = new BCheckBox("tm_chk", TR("Godzina:", "Time:"), new BMessage(MSG_UPDATE_PREV));
	fTimeControl = new BTextControl("tm_txt", "", "12:00", new BMessage(MSG_UPDATE_PREV));
	fTimeControl->SetDivider(0.0f);
	fTimeControl->SetExplicitMinSize(BSize(54, B_SIZE_UNSET));
	fTimeControl->SetExplicitMaxSize(BSize(54, B_SIZE_UNSET));
	fTimeControl->SetModificationMessage(new BMessage(MSG_UPDATE_PREV));

	fWarnCheck = new BCheckBox("wrn_chk", TR("ostrzeż", "warn"), new BMessage(MSG_UPDATE_PREV));
	fWarnMinsControl = new BTextControl("wrn_m", "", "15", new BMessage(MSG_UPDATE_PREV));
	fWarnMinsControl->SetDivider(0.0f);
	fWarnMinsControl->SetExplicitMinSize(BSize(36, B_SIZE_UNSET));
	fWarnMinsControl->SetExplicitMaxSize(BSize(36, B_SIZE_UNSET));
	fWarnMinsControl->SetModificationMessage(new BMessage(MSG_UPDATE_PREV));

	fRepeatMinsCheck = new BCheckBox("rpm_chk", TR("powtarzaj co", "repeat every"), new BMessage(MSG_UPDATE_PREV));
	fRepeatMinsControl = new BTextControl("rpm_m", "", "5", new BMessage(MSG_UPDATE_PREV));
	fRepeatMinsControl->SetDivider(0.0f);
	fRepeatMinsControl->SetExplicitMinSize(BSize(36, B_SIZE_UNSET));
	fRepeatMinsControl->SetExplicitMaxSize(BSize(36, B_SIZE_UNSET));
	fRepeatMinsControl->SetModificationMessage(new BMessage(MSG_UPDATE_PREV));

	BLayoutBuilder::Group<>(optBox, B_VERTICAL, 6)
		.SetInsets(12, 20, 12, 10)
		.AddGroup(B_HORIZONTAL, 6)
			.Add(fTimedCheck).Add(fTimeControl)
			.AddStrut(6).Add(fWarnCheck).Add(fWarnMinsControl).Add(new BStringView("m1", "min"))
			.AddStrut(6).Add(fRepeatMinsCheck).Add(fRepeatMinsControl).Add(new BStringView("m2", "min"))
			.AddGlue()
		.End()
		.AddGroup(B_HORIZONTAL, 6)
			.Add(fAdvanceCheck).Add(fAdvanceDaysControl).Add(fAdvanceWorkdaysCheck).AddGlue()
		.End()
		.AddGroup(B_HORIZONTAL, 6)
			.Add(fExpireCheck).Add(fExpireControl).AddGlue()
		.End()
		.AddGroup(B_HORIZONTAL, 6)
			.Add(new BStringView("wk_lbl", TR("Dni weekendu:", "Weekend days:")))
			.Add(fWeekendChecks[0]).Add(fWeekendChecks[1]).Add(fWeekendChecks[2]).Add(fWeekendChecks[3])
			.Add(fWeekendChecks[4]).Add(fWeekendChecks[5]).Add(fWeekendChecks[6]).AddGlue()
		.End();

	// 3. Sekcja: Zachowanie w swieta lub weekendy
	BBox* holBox = new BBox("hol_box");
	holBox->SetLabel(TR("W święta lub weekendy", "On holidays or weekends"));
	fHolidayAsUsualRadio = new BRadioButton("h_usual", TR("Wyświetl normalnie", "Issue reminder as usual"), new BMessage(MSG_UPDATE_PREV));
	fHolidayAsUsualRadio->SetValue(B_CONTROL_ON);
	fHolidaySkipRadio = new BRadioButton("h_skip", TR("Pomiń przypomnienie (SKIP)", "Skip reminder (SKIP)"), new BMessage(MSG_UPDATE_PREV));
	fHolidayBeforeRadio = new BRadioButton("h_bef", TR("Przesuń przed święto/weekend (BEFORE)", "Move before holiday/weekend (BEFORE)"), new BMessage(MSG_UPDATE_PREV));
	fHolidayAfterRadio = new BRadioButton("h_aft", TR("Przesuń po święcie/weekendzie (AFTER)", "Move after holiday/weekend (AFTER)"), new BMessage(MSG_UPDATE_PREV));

	BLayoutBuilder::Group<>(holBox, B_VERTICAL, 3).SetInsets(12, 20, 12, 8)
		.Add(fHolidayAsUsualRadio).Add(fHolidaySkipRadio).Add(fHolidayBeforeRadio).Add(fHolidayAfterRadio);

	// 4. Tresc i typ wpisu
	fTypeMenu = new BPopUpMenu("MSG");
	fTypeMenu->AddItem(new BMenuItem("MSG", new BMessage(MSG_UPDATE_PREV)));
	fTypeMenu->AddItem(new BMenuItem("MSF", new BMessage(MSG_UPDATE_PREV)));
	fTypeMenu->AddItem(new BMenuItem("CAL", new BMessage(MSG_UPDATE_PREV)));
	fTypeMenu->AddItem(new BMenuItem("RUN", new BMessage(MSG_UPDATE_PREV)));
	fTypeMenu->ItemAt(0)->SetMarked(true);
	BMenuField* typeField = new BMenuField("type_f", "", fTypeMenu);
	typeField->SetDivider(0.0f);
	typeField->SetExplicitMinSize(BSize(68, B_SIZE_UNSET));
	typeField->SetExplicitMaxSize(BSize(68, B_SIZE_UNSET));

	fBodyControl = new BTextControl("body", TR("Treść:", "Description:"), "", new BMessage(MSG_UPDATE_PREV));
	fBodyControl->SetModificationMessage(new BMessage(MSG_UPDATE_PREV));

	fPreviewLabel = new BStringView("preview", "REM ...");
	BFont monoFont(be_fixed_font); monoFont.SetSize(monoFont.Size() * 0.88f);
	fPreviewLabel->SetFont(&monoFont);
	fPreviewLabel->SetHighColor(tint_color(ui_color(B_PANEL_TEXT_COLOR), B_LIGHTEN_1_TINT));

	BButton* delBtn = new BButton("del", TR("Usuń wpis", "Delete"), new BMessage(MSG_DEL_REM));
	delBtn->SetEnabled(fIsEditMode);
	BButton* cancelBtn = new BButton("cancel", TR("Anuluj", "Cancel"), new BMessage('cncl'));
	BButton* saveBtn = new BButton("save", fIsEditMode ? TR("Zapisz zmiany", "Save changes") : TR("Dodaj przypomnienie", "Add reminder"), new BMessage(MSG_SAVE_REM));
	saveBtn->MakeDefault(true);

	BLayoutBuilder::Group<>(this, B_VERTICAL, 8).SetInsets(12, 12, 12, 12)
		.Add(dateBox)
		.Add(optBox)
		.Add(holBox)
		.AddGroup(B_HORIZONTAL, 6).Add(fBodyControl, 1.0f).Add(typeField).End()
		.Add(fPreviewLabel)
		.AddGroup(B_HORIZONTAL, 6).Add(delBtn).AddGlue().Add(cancelBtn).Add(saveBtn).End();

	if (fIsEditMode) ParseExistingRule(editDesc);
	else if (initialHour >= 0 && initialHour <= 23) {
		fTimedCheck->SetValue(B_CONTROL_ON);
		BString hStr; hStr.SetToFormat("%02d:00", initialHour);
		fTimeControl->SetText(hStr.String());
	}
	UpdatePreview();
}

AddReminderWindow::~AddReminderWindow() {}

void AddReminderWindow::ParseExistingRule(const BString& searchDesc) {
	BString cleanDesc(searchDesc);
	int spaceIdx = cleanDesc.FindFirst(' ');
	if (spaceIdx > 0 && cleanDesc.FindFirst(':') > 0 && cleanDesc.FindFirst(':') < spaceIdx) {
		BString timePart; cleanDesc.CopyInto(timePart, 0, spaceIdx); cleanDesc.Remove(0, spaceIdx + 1);
		int hh = 0, mm = 0;
		if (sscanf(timePart.String(), "%d:%d", &hh, &mm) == 2) {
			if ((timePart.FindFirst("pm") >= 0 || timePart.FindFirst("PM") >= 0) && hh < 12) hh += 12;
			else if ((timePart.FindFirst("am") >= 0 || timePart.FindFirst("AM") >= 0) && hh == 12) hh = 0;
			BString t24; t24.SetToFormat("%02d:%02d", hh, mm);
			fTimedCheck->SetValue(B_CONTROL_ON); fTimeControl->SetText(t24.String());
		}
	}
	fBodyControl->SetText(cleanDesc.String());

	FILE* f = fopen(fRemFile.String(), "r");
	if (!f) return;
	char line[2048];
	while (fgets(line, sizeof(line), f)) {
		if (strstr(line, cleanDesc.String()) != NULL) {
			fOriginalLine = line;
			if (strstr(line, " MSF ") != NULL) fTypeMenu->ItemAt(1)->SetMarked(true);
			else if (strstr(line, " CAL ") != NULL) fTypeMenu->ItemAt(2)->SetMarked(true);
			else if (strstr(line, " RUN ") != NULL) fTypeMenu->ItemAt(3)->SetMarked(true);
			if (strstr(line, " SKIP ") != NULL) fHolidaySkipRadio->SetValue(B_CONTROL_ON);
			else if (strstr(line, " BEFORE ") != NULL) fHolidayBeforeRadio->SetValue(B_CONTROL_ON);
			else if (strstr(line, " AFTER ") != NULL) fHolidayAfterRadio->SetValue(B_CONTROL_ON);
			break;
		}
	}
	fclose(f);
}

BString AddReminderWindow::BuildRuleString() const {
	const char* engMonths[] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
	const char* remWeekdays[] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
	const char* nthTokens[] = { "1", "8", "15", "22", "Last" };

	BString rule("REM "), part;
	if (fModeExactRadio->Value() == B_CONTROL_ON) {
		part.SetToFormat("%d %s %d ", fDay, engMonths[fMonth - 1], fYear); rule += part;
		if (fRepeatEveryCheck->Value() == B_CONTROL_ON) {
			int n = atoi(fEveryDaysControl->Text()); if (n < 1) n = 1;
			part.SetToFormat("*%d ", n); rule += part;
		}
	} else if (fModeOnOrAfterRadio->Value() == B_CONTROL_ON) {
		int wd = fAfterWeekdayMenu->IndexOf(fAfterWeekdayMenu->FindMarked());
		part.SetToFormat("%s %d %s %d ", remWeekdays[wd], fDay, engMonths[fMonth - 1], fYear); rule += part;
	} else if (fModeNthInMonthRadio->Value() == B_CONTROL_ON) {
		int nth = fNthMenu->IndexOf(fNthMenu->FindMarked());
		int wd = fNthWeekdayMenu->IndexOf(fNthWeekdayMenu->FindMarked());
		if (nth == 4) part.SetToFormat("Last %s %s %d ", remWeekdays[wd], engMonths[fMonth - 1], fYear);
		else part.SetToFormat("%s %s %s %d ", remWeekdays[wd], nthTokens[nth], engMonths[fMonth - 1], fYear);
		rule += part;
	}
	if (fExpireCheck->Value() == B_CONTROL_ON) {
		int uy, um, ud;
		if (sscanf(fExpireControl->Text(), "%d-%d-%d", &uy, &um, &ud) == 3 && um >= 1 && um <= 12) {
			part.SetToFormat("UNTIL %d %s %d ", ud, engMonths[um - 1], uy); rule += part;
		}
	}
	if (fAdvanceCheck->Value() == B_CONTROL_ON) {
		int adv = atoi(fAdvanceDaysControl->Text());
		if (adv > 0) { part.SetToFormat("%s%d ", (fAdvanceWorkdaysCheck->Value() == B_CONTROL_ON) ? "++" : "+", adv); rule += part; }
	}
	BString omitDays;
	for (int i = 0; i < 7; i++) {
		if (fWeekendChecks[i]->Value() == B_CONTROL_ON) { if (omitDays.Length() > 0) omitDays += " "; omitDays += remWeekdays[i]; }
	}
	if (omitDays.Length() > 0 && (fHolidaySkipRadio->Value() == B_CONTROL_ON ||
		fHolidayBeforeRadio->Value() == B_CONTROL_ON || fHolidayAfterRadio->Value() == B_CONTROL_ON ||
		fAdvanceWorkdaysCheck->Value() == B_CONTROL_ON)) {
		rule += "OMIT "; rule += omitDays; rule += " ";
	}
	if (fHolidaySkipRadio->Value() == B_CONTROL_ON) rule += "SKIP ";
	else if (fHolidayBeforeRadio->Value() == B_CONTROL_ON) rule += "BEFORE ";
	else if (fHolidayAfterRadio->Value() == B_CONTROL_ON) rule += "AFTER ";

	if (fTimedCheck->Value() == B_CONTROL_ON && strlen(fTimeControl->Text()) > 0) {
		part.SetToFormat("AT %s ", fTimeControl->Text()); rule += part;
		if (fWarnCheck->Value() == B_CONTROL_ON && atoi(fWarnMinsControl->Text()) > 0) {
			part.SetToFormat("+%d ", atoi(fWarnMinsControl->Text())); rule += part;
		}
		if (fRepeatMinsCheck->Value() == B_CONTROL_ON && atoi(fRepeatMinsControl->Text()) > 0) {
			part.SetToFormat("*%d ", atoi(fRepeatMinsControl->Text())); rule += part;
		}
	}
	int typeIdx = fTypeMenu->IndexOf(fTypeMenu->FindMarked());
	const char* keywords[] = { "MSG", "MSF", "CAL", "RUN" };
	const char* body = fBodyControl->Text();
	part.SetToFormat("%s %s", keywords[typeIdx], (body && strlen(body) > 0) ? body : "<treść>");
	rule += part;
	return rule;
}

void AddReminderWindow::UpdatePreview() {
	bool exactOn = (fModeExactRadio->Value() == B_CONTROL_ON);
	fRepeatEveryCheck->SetEnabled(exactOn);
	fEveryDaysControl->SetEnabled(exactOn && fRepeatEveryCheck->Value() == B_CONTROL_ON);
	fExpireControl->SetEnabled(fExpireCheck->Value() == B_CONTROL_ON);

	bool advOn = (fAdvanceCheck->Value() == B_CONTROL_ON);
	fAdvanceDaysControl->SetEnabled(advOn);
	fAdvanceWorkdaysCheck->SetEnabled(advOn);

	bool tmOn = (fTimedCheck->Value() == B_CONTROL_ON);
	fTimeControl->SetEnabled(tmOn);
	fWarnCheck->SetEnabled(tmOn);
	fWarnMinsControl->SetEnabled(tmOn && fWarnCheck->Value() == B_CONTROL_ON);
	fRepeatMinsCheck->SetEnabled(tmOn);
	fRepeatMinsControl->SetEnabled(tmOn && fRepeatMinsCheck->Value() == B_CONTROL_ON);

	BString prev("REM: "); prev += BuildRuleString();
	fPreviewLabel->SetText(prev.String());
}

void AddReminderWindow::SaveReminder() {
	const char* body = fBodyControl->Text();
	if (!body || strlen(body) == 0) {
		(new BAlert("Uwaga", TR("Wpisz treść przypomnienia.", "Please enter reminder description."), "OK"))->Go();
		return;
	}
	BString newRule = BuildRuleString(); newRule += "\n";

	if (fIsEditMode && fOriginalLine.Length() > 0) {
		BString tmpFile(fRemFile); tmpFile += ".tmp";
		FILE* in = fopen(fRemFile.String(), "r"); FILE* out = fopen(tmpFile.String(), "w");
		if (in && out) {
			char line[2048]; bool replaced = false;
			while (fgets(line, sizeof(line), in)) {
				if (!replaced && fOriginalLine == line) { fputs(newRule.String(), out); replaced = true; }
				else fputs(line, out);
			}
			if (!replaced) fputs(newRule.String(), out);
			fclose(in); fclose(out);
			rename(tmpFile.String(), fRemFile.String());
		}
	} else {
		FILE* f = fopen(fRemFile.String(), "a");
		if (f) { fputs(newRule.String(), f); fclose(f); }
	}
	if (fTarget) fTarget->PostMessage(MSG_REMINDER_ADDED);
	Hide();
	PostMessage(B_QUIT_REQUESTED);
}

void AddReminderWindow::DeleteReminder() {
	if (!fIsEditMode || fOriginalLine.Length() == 0) return;
	BString tmpFile(fRemFile); tmpFile += ".tmp";
	FILE* in = fopen(fRemFile.String(), "r"); FILE* out = fopen(tmpFile.String(), "w");
	if (in && out) {
		char line[2048]; bool deleted = false;
		while (fgets(line, sizeof(line), in)) {
			if (!deleted && fOriginalLine == line) { deleted = true; continue; }
			fputs(line, out);
		}
		fclose(in); fclose(out);
		rename(tmpFile.String(), fRemFile.String());
	}
	if (fTarget) fTarget->PostMessage(MSG_REMINDER_ADDED);
	Hide();
	PostMessage(B_QUIT_REQUESTED);
}

void AddReminderWindow::MessageReceived(BMessage* message) {
	switch (message->what) {
		case 'cncl':
			Hide();
			PostMessage(B_QUIT_REQUESTED);
			break;
		case MSG_UPDATE_PREV: UpdatePreview(); break;
		case MSG_SAVE_REM: SaveReminder(); break;
		case MSG_DEL_REM: DeleteReminder(); break;
		default: BWindow::MessageReceived(message); break;
	}
}
