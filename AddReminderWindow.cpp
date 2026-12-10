#include "rem_file_helper.cpp"
#include "AddReminderWindow.h"
#include "IconMenuItem.h"
#include "Lang.h"
#include <LayoutBuilder.h>
#include <Button.h>
#include <MenuItem.h>
#include <Alert.h>
#include <Box.h>
#include <Path.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>

enum {
	MSG_SAVE_REM    = 'svrm',
	MSG_DEL_REM     = 'dlrm',
	MSG_UPDATE_PREV = 'uppr',
	MSG_DATE_PART   = 'dtpt'
};

AddReminderWindow::AddReminderWindow(BWindow* target, int year, int month, int day,
	const BString& remFile, const BString& editDesc, int initialHour)
	: BWindow(BRect(120, 60, 780, 700), "Przypomnienie", B_TITLED_WINDOW_LOOK,
		B_NORMAL_WINDOW_FEEL, B_NOT_RESIZABLE | B_ASYNCHRONOUS_CONTROLS | B_AUTO_UPDATE_SIZE_LIMITS),
	fTarget(target), fYear(year), fMonth(month), fDay(day), fOrigYear(year), fOrigMonth(month), fOrigDay(day),
	fRemFile(remFile), fIsEditMode(editDesc.Length() > 0), fBaseYear(year - 5)
{
	BString title;
	title.SetToFormat(fIsEditMode
		? TR("Edytuj przypomnienie (%02d %s %d)", "Edit reminder (%02d %s %d)")
		: TR("Nowe przypomnienie (%02d %s %d)", "Add reminder (%02d %s %d)"),
		fDay, MonthName(fMonth), fYear);
	SetTitle(title.String());

	struct tm dt = {}; dt.tm_year = fYear - 1900; dt.tm_mon = fMonth - 1; dt.tm_mday = fDay; mktime(&dt);

	BBox* dateBox = new BBox("date_box");
	dateBox->SetLabel(TR("Reguła daty", "Date specification"));

	fModeExactRadio = new BRadioButton("m_exact", TR("Data:", "Date:"), new BMessage(MSG_UPDATE_PREV));
	fModeExactRadio->SetValue(B_CONTROL_ON);

	fDayMenu = new BPopUpMenu("Dzień");
	for (int d = 1; d <= 31; d++) {
		char dbuf[8]; snprintf(dbuf, sizeof(dbuf), "%02d", d);
		fDayMenu->AddItem(new BMenuItem(dbuf, new BMessage(MSG_DATE_PART)));
	}
	fDayMenu->ItemAt(fDay - 1)->SetMarked(true);
	BMenuField* dayField = new BMenuField("day_f", "", fDayMenu);
	dayField->SetDivider(0.0f);
	dayField->SetExplicitMinSize(BSize(54, B_SIZE_UNSET));
	dayField->SetExplicitMaxSize(BSize(54, B_SIZE_UNSET));

	fMonthMenu = new BPopUpMenu("Miesiąc");
	for (int m = 1; m <= 12; m++) {
		fMonthMenu->AddItem(new BMenuItem(MonthName(m), new BMessage(MSG_DATE_PART)));
	}
	fMonthMenu->ItemAt(fMonth - 1)->SetMarked(true);
	BMenuField* monthField = new BMenuField("mon_f", "", fMonthMenu);
	monthField->SetDivider(0.0f);
	monthField->SetExplicitMinSize(BSize(112, B_SIZE_UNSET));
	monthField->SetExplicitMaxSize(BSize(112, B_SIZE_UNSET));

	fYearMenu = new BPopUpMenu("Rok");
	for (int i = 0; i <= 25; i++) {
		char ybuf[12]; snprintf(ybuf, sizeof(ybuf), "%d", fBaseYear + i);
		fYearMenu->AddItem(new BMenuItem(ybuf, new BMessage(MSG_DATE_PART)));
	}
	fYearMenu->ItemAt(5)->SetMarked(true);
	BMenuField* yearField = new BMenuField("yr_f", "", fYearMenu);
	yearField->SetDivider(0.0f);
	yearField->SetExplicitMinSize(BSize(68, B_SIZE_UNSET));
	yearField->SetExplicitMaxSize(BSize(68, B_SIZE_UNSET));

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
	afterWdField->SetDivider(0.0f); afterWdField->SetExplicitMinSize(BSize(130, B_SIZE_UNSET));

	fModeNthInMonthRadio = new BRadioButton("m_nth", TR("Wybrany tydzień w miesiącu:", "Ordinal weekday in month:"), new BMessage(MSG_UPDATE_PREV));
	const char* nthPl[] = { "Pierwszy", "Drugi", "Trzeci", "Czwarty", "Ostatni" };
	const char* nthEn[] = { "First", "Second", "Third", "Fourth", "Last" };
	fNthMenu = new BPopUpMenu("Który");
	for (int i = 0; i < 5; i++) fNthMenu->AddItem(new BMenuItem(TR(nthPl[i], nthEn[i]), new BMessage(MSG_UPDATE_PREV)));
	int nthIdx = (fDay - 1) / 7; if (nthIdx > 4) nthIdx = 4;
	fNthMenu->ItemAt(nthIdx)->SetMarked(true);
	BMenuField* nthField = new BMenuField("nth", "", fNthMenu);
	nthField->SetDivider(0.0f); nthField->SetExplicitMinSize(BSize(105, B_SIZE_UNSET));

	fNthWeekdayMenu = new BPopUpMenu("DzieńM");
	for (int i = 0; i < 7; i++) fNthWeekdayMenu->AddItem(new BMenuItem(FullWeekdayName(i), new BMessage(MSG_UPDATE_PREV)));
	fNthWeekdayMenu->ItemAt(dt.tm_wday)->SetMarked(true);
	BMenuField* nthWdField = new BMenuField("nthwd", "", fNthWeekdayMenu);
	nthWdField->SetDivider(0.0f); nthWdField->SetExplicitMinSize(BSize(130, B_SIZE_UNSET));

	BLayoutBuilder::Group<>(dateBox, B_VERTICAL, 6)
		.SetInsets(12, 20, 12, 10)
		.AddGroup(B_HORIZONTAL, 5)
			.Add(fModeExactRadio).Add(dayField).Add(monthField).Add(yearField)
			.AddStrut(6).Add(fRepeatEveryCheck).Add(fEveryDaysControl)
			.Add(new BStringView("days_lbl", TR("dni", "day(s)"))).AddGlue()
		.End()
		.AddGroup(B_HORIZONTAL, 6).Add(fModeOnOrAfterRadio).AddGlue().Add(afterWdField).End()
		.AddGroup(B_HORIZONTAL, 6).Add(fModeNthInMonthRadio).AddGlue().Add(nthField).Add(nthWdField).End();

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
		.AddGroup(B_HORIZONTAL, 6).Add(fAdvanceCheck).Add(fAdvanceDaysControl).Add(fAdvanceWorkdaysCheck).AddGlue().End()
		.AddGroup(B_HORIZONTAL, 6).Add(fExpireCheck).Add(fExpireControl).AddGlue().End()
		.AddGroup(B_HORIZONTAL, 6)
			.Add(new BStringView("wk_lbl", TR("Dni weekendu:", "Weekend days:")))
			.Add(fWeekendChecks[0]).Add(fWeekendChecks[1]).Add(fWeekendChecks[2]).Add(fWeekendChecks[3])
			.Add(fWeekendChecks[4]).Add(fWeekendChecks[5]).Add(fWeekendChecks[6]).AddGlue()
		.End();

	BBox* holBox = new BBox("hol_box");
	holBox->SetLabel(TR("W święta lub weekendy", "On holidays or weekends"));
	fHolidayAsUsualRadio = new BRadioButton("h_usual", TR("Wyświetl normalnie", "Issue reminder as usual"), new BMessage(MSG_UPDATE_PREV));
	fHolidayAsUsualRadio->SetValue(B_CONTROL_ON);
	fHolidaySkipRadio = new BRadioButton("h_skip", TR("Pomiń przypomnienie (SKIP)", "Skip reminder (SKIP)"), new BMessage(MSG_UPDATE_PREV));
	fHolidayBeforeRadio = new BRadioButton("h_bef", TR("Przesuń przed święto/weekend (BEFORE)", "Move before holiday/weekend (BEFORE)"), new BMessage(MSG_UPDATE_PREV));
	fHolidayAfterRadio = new BRadioButton("h_aft", TR("Przesuń po święcie/weekendzie (AFTER)", "Move after holiday/weekend (AFTER)"), new BMessage(MSG_UPDATE_PREV));

	BLayoutBuilder::Group<>(holBox, B_VERTICAL, 3).SetInsets(12, 20, 12, 8)
		.Add(fHolidayAsUsualRadio).Add(fHolidaySkipRadio).Add(fHolidayBeforeRadio).Add(fHolidayAfterRadio);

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

	fAvailableFiles = GetAvailableRemFiles(fRemFile);
	fFileMenu = new BPopUpMenu("Plik");
	BString defTarget = ResolveWriteTargetFile(fRemFile);
	for (size_t i = 0; i < fAvailableFiles.size(); i++) {
		BPath fp(fAvailableFiles[i].String());
		rgb_color col = GetCategoryColorForFile(fAvailableFiles[i]);
		BBitmap* swatch = new BBitmap(BRect(0, 0, 13, 13), B_RGBA32, true);
		BView* sv = new BView(swatch->Bounds(), "sw", B_FOLLOW_NONE, B_WILL_DRAW);
		swatch->Lock(); swatch->AddChild(sv);
		sv->SetHighColor(col); sv->FillRoundRect(BRect(1, 1, 12, 12), 2, 2);
		sv->SetHighColor(220, 220, 220); sv->StrokeRoundRect(BRect(1, 1, 12, 12), 2, 2);
		sv->Sync(); swatch->RemoveChild(sv); delete sv; swatch->Unlock();
		IconMenuItem* fi = new IconMenuItem(fp.Leaf(), new BMessage(MSG_UPDATE_PREV), swatch);
		if (fAvailableFiles[i] == defTarget) fi->SetMarked(true);
		fFileMenu->AddItem(fi);
	}
	BMenuField* fileField = new BMenuField("file_f", TR("Plik:", "File:"), fFileMenu);
	fileField->SetExplicitMinSize(BSize(175, B_SIZE_UNSET));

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
		.Add(dateBox).Add(optBox).Add(holBox)
		.AddGroup(B_HORIZONTAL, 6).Add(fBodyControl, 1.0f).Add(typeField).Add(fileField).End()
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

	if (FindReminderInTree(fRemFile, cleanDesc, fOrigYear, fOrigMonth, fOrigDay, fMatchedFile, fOriginalLine)) {
		for (size_t i = 0; i < fAvailableFiles.size(); i++) {
			if (fAvailableFiles[i] == fMatchedFile && fFileMenu->ItemAt(i))
				fFileMenu->ItemAt(i)->SetMarked(true);
		}
		const char* line = fOriginalLine.String();
		if (strstr(line, " MSF ") != NULL) fTypeMenu->ItemAt(1)->SetMarked(true);
		else if (strstr(line, " CAL ") != NULL) fTypeMenu->ItemAt(2)->SetMarked(true);
		else if (strstr(line, " RUN ") != NULL) fTypeMenu->ItemAt(3)->SetMarked(true);
		if (strstr(line, " SKIP ") != NULL) fHolidaySkipRadio->SetValue(B_CONTROL_ON);
		else if (strstr(line, " BEFORE ") != NULL) fHolidayBeforeRadio->SetValue(B_CONTROL_ON);
		else if (strstr(line, " AFTER ") != NULL) fHolidayAfterRadio->SetValue(B_CONTROL_ON);
	}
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
	Hide();
	Sync();

	int fIdx = fFileMenu->IndexOf(fFileMenu->FindMarked());
	BString chosenFile = (fIdx >= 0 && fIdx < (int)fAvailableFiles.size()) ? fAvailableFiles[fIdx] : ResolveWriteTargetFile(fRemFile);

	if (fIsEditMode && fOriginalLine.Length() > 0) {
		BString srcFile = (fMatchedFile.Length() > 0) ? fMatchedFile : chosenFile;
		BString origTrim(fOriginalLine); origTrim.RemoveAll("\r"); origTrim.RemoveAll("\n");
		BString tmpFile(srcFile); tmpFile += ".tmp";
		FILE* in = fopen(srcFile.String(), "r"); FILE* out = fopen(tmpFile.String(), "w");
		if (in && out) {
			char line[2048]; bool replaced = false;
			while (fgets(line, sizeof(line), in)) {
				BString curTrim(line); curTrim.RemoveAll("\r"); curTrim.RemoveAll("\n");
				if (!replaced && origTrim == curTrim) {
					if (srcFile == chosenFile) fputs(newRule.String(), out);
					replaced = true;
				} else fputs(line, out);
			}
			if (!replaced && srcFile == chosenFile) fputs(newRule.String(), out);
			fclose(in); fclose(out);
			rename(tmpFile.String(), srcFile.String());
		}
		if (srcFile != chosenFile) {
			FILE* f = fopen(chosenFile.String(), "a");
			if (f) { fputs(newRule.String(), f); fclose(f); }
		}
	} else {
		FILE* f = fopen(chosenFile.String(), "a");
		if (f) { fputs(newRule.String(), f); fclose(f); }
	}
	if (fTarget) fTarget->PostMessage(MSG_REMINDER_ADDED);
	PostMessage(B_QUIT_REQUESTED);
}

void AddReminderWindow::DeleteReminder() {
	if (!fIsEditMode) return;
	Hide();
	Sync();

	BString srcFile = (fMatchedFile.Length() > 0) ? fMatchedFile : ResolveWriteTargetFile(fRemFile);
	BString origTrim(fOriginalLine); origTrim.RemoveAll("\r"); origTrim.RemoveAll("\n");
	BString bodyTxt(fBodyControl->Text());

	BString tmpFile(srcFile); tmpFile += ".tmp";
	FILE* in = fopen(srcFile.String(), "r"); FILE* out = fopen(tmpFile.String(), "w");
	if (in && out) {
		char line[2048]; bool deleted = false;
		while (fgets(line, sizeof(line), in)) {
			BString curTrim(line); curTrim.RemoveAll("\r"); curTrim.RemoveAll("\n");
			bool matchExact = (origTrim.Length() > 0 && origTrim == curTrim);
			bool matchBody = (origTrim.Length() == 0 && bodyTxt.Length() > 0 && strstr(line, bodyTxt.String()) != NULL);
			if (!deleted && (matchExact || matchBody)) { deleted = true; continue; }
			fputs(line, out);
		}
		fclose(in); fclose(out);
		rename(tmpFile.String(), srcFile.String());
	}
	if (fTarget) fTarget->PostMessage(MSG_REMINDER_ADDED);
	PostMessage(B_QUIT_REQUESTED);
}

void AddReminderWindow::MessageReceived(BMessage* message) {
	switch (message->what) {
		case 'cncl': Hide(); Sync(); PostMessage(B_QUIT_REQUESTED); break;
		case MSG_DATE_PART: {
			int dIdx = fDayMenu->IndexOf(fDayMenu->FindMarked());
			int mIdx = fMonthMenu->IndexOf(fMonthMenu->FindMarked());
			int yIdx = fYearMenu->IndexOf(fYearMenu->FindMarked());
			if (mIdx >= 0) fMonth = mIdx + 1;
			if (yIdx >= 0) fYear = fBaseYear + yIdx;
			static const int mdays[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
			int maxD = mdays[fMonth - 1];
			if (fMonth == 2 && ((fYear % 4 == 0 && fYear % 100 != 0) || (fYear % 400 == 0))) maxD = 29;
			if (dIdx >= 0) fDay = (dIdx + 1 > maxD) ? maxD : (dIdx + 1);
			if (fDayMenu->ItemAt(fDay - 1)) fDayMenu->ItemAt(fDay - 1)->SetMarked(true);
			UpdatePreview();
			break;
		}
		case MSG_UPDATE_PREV: UpdatePreview(); break;
		case MSG_SAVE_REM: SaveReminder(); break;
		case MSG_DEL_REM: DeleteReminder(); break;
		default: BWindow::MessageReceived(message); break;
	}
}
