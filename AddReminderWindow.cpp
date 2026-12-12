#include "rem_file_helper.cpp"
#include "AddReminderWindow.h"
#include "IconMenuItem.h"
#include "Lang.h"
#include <LayoutBuilder.h>
#include <Button.h>
#include <MenuItem.h>
#include <ScrollView.h>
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

static BTextControl* MakeCompactNumField(const char* name, const char* defVal, float width) {
	BTextControl* tc = new BTextControl(name, "", defVal, new BMessage(MSG_UPDATE_PREV));
	tc->SetDivider(0.0f);
	tc->SetExplicitMinSize(BSize(width, B_SIZE_UNSET));
	tc->SetExplicitMaxSize(BSize(width, B_SIZE_UNSET));
	tc->SetModificationMessage(new BMessage(MSG_UPDATE_PREV));
	return tc;
}

AddReminderWindow::AddReminderWindow(BWindow* target, int year, int month, int day,
	const BString& remFile, const BString& editDesc, int initialHour, const BString& knownFile, int knownLine)
	: BWindow(BRect(90, 35, 850, 770), "Reminder", B_TITLED_WINDOW_LOOK,
		B_NORMAL_WINDOW_FEEL, B_NOT_RESIZABLE | B_ASYNCHRONOUS_CONTROLS | B_AUTO_UPDATE_SIZE_LIMITS),
	fTarget(target), fYear(year), fMonth(month), fDay(day), fOrigYear(year), fOrigMonth(month), fOrigDay(day), fKnownLine(knownLine),
	fRemFile(remFile), fMatchedFile(knownFile), fIsEditMode(editDesc.Length() > 0), fBaseYear(year - 5), fEveryDay(false), fEveryMonth(false), fEveryYear(false)
{
	BString title;
	title.SetToFormat(fIsEditMode
		? TR("Edytuj przypomnienie (%02d %s %d)", "Edit reminder (%02d %s %d)")
		: TR("Nowe przypomnienie (%02d %s %d)", "Add reminder (%02d %s %d)"),
		fDay, MonthName(fMonth), fYear);
	SetTitle(title.String());

	struct tm dt = {}; dt.tm_year = fYear - 1900; dt.tm_mon = fMonth - 1; dt.tm_mday = fDay; mktime(&dt);
	const char* nthPl[] = { "Pierwszy", "Drugi", "Trzeci", "Czwarty", "Ostatni" };
	const char* nthEn[] = { "First", "Second", "Third", "Fourth", "Last" };
	int nthIdx = (fDay - 1) / 7; if (nthIdx > 4) nthIdx = 4;

	// 1. Regula daty
	BBox* dateBox = new BBox("date_box");
	dateBox->SetLabel(TR("Reguła daty", "Date specification"));

	fModeExactRadio = new BRadioButton("m_exact", "", new BMessage(MSG_UPDATE_PREV));
	fModeExactRadio->SetExplicitMinSize(BSize(20, 24)); fModeExactRadio->SetExplicitAlignment(BAlignment(B_ALIGN_LEFT, B_ALIGN_VERTICAL_CENTER));
	fModeExactRadio->SetValue(B_CONTROL_ON);

	fDayMenu = new BPopUpMenu("Day");
	fDayMenu->AddItem(new BMenuItem(TR("każdy dzień", "every day"), new BMessage(MSG_DATE_PART)));
	for (int d = 1; d <= 31; d++) {
		char dbuf[8]; snprintf(dbuf, sizeof(dbuf), "%02d", d);
		fDayMenu->AddItem(new BMenuItem(dbuf, new BMessage(MSG_DATE_PART)));
	}
	fDayMenu->ItemAt(fDay)->SetMarked(true);
	BMenuField* dayField = new BMenuField("day_f", "", fDayMenu);
	dayField->SetDivider(0.0f); dayField->SetExplicitMinSize(BSize(62, B_SIZE_UNSET)); dayField->SetExplicitMaxSize(BSize(86, B_SIZE_UNSET));

	fMonthMenu = new BPopUpMenu("Month");
	fMonthMenu->AddItem(new BMenuItem(TR("każdy miesiąc", "every month"), new BMessage(MSG_DATE_PART)));
	for (int m = 1; m <= 12; m++) fMonthMenu->AddItem(new BMenuItem(MonthName(m), new BMessage(MSG_DATE_PART)));
	fMonthMenu->ItemAt(fMonth)->SetMarked(true);
	BMenuField* monthField = new BMenuField("mon_f", "", fMonthMenu);
	monthField->SetDivider(0.0f); monthField->SetExplicitMinSize(BSize(112, B_SIZE_UNSET)); monthField->SetExplicitMaxSize(BSize(124, B_SIZE_UNSET));

	fYearMenu = new BPopUpMenu("Rok");
	fYearMenu->AddItem(new BMenuItem(TR("każdy rok", "every year"), new BMessage(MSG_DATE_PART)));
	for (int i = 0; i <= 25; i++) {
		char ybuf[12]; snprintf(ybuf, sizeof(ybuf), "%d", fBaseYear + i);
		fYearMenu->AddItem(new BMenuItem(ybuf, new BMessage(MSG_DATE_PART)));
	}
	fYearMenu->ItemAt(6)->SetMarked(true);
	BMenuField* yearField = new BMenuField("yr_f", "", fYearMenu);
	yearField->SetDivider(0.0f); yearField->SetExplicitMinSize(BSize(78, B_SIZE_UNSET)); yearField->SetExplicitMaxSize(BSize(92, B_SIZE_UNSET));

	fRepeatEveryCheck = new BCheckBox("rep_ev", TR("i powtarzaj co", "and repeating every"), new BMessage(MSG_UPDATE_PREV));
	fEveryDaysControl = MakeCompactNumField("ev_d", "1", 34);

	fModeOnOrAfterRadio = new BRadioButton("m_after", "", new BMessage(MSG_UPDATE_PREV));
	fModeOnOrAfterRadio->SetExplicitMinSize(BSize(20, 24)); fModeOnOrAfterRadio->SetExplicitAlignment(BAlignment(B_ALIGN_LEFT, B_ALIGN_VERTICAL_CENTER));
	fAfterNthMenu = new BPopUpMenu("KtoryPo");
	for (int i = 0; i < 5; i++) fAfterNthMenu->AddItem(new BMenuItem(TR(nthPl[i], nthEn[i]), new BMessage(MSG_UPDATE_PREV)));
	fAfterNthMenu->ItemAt(0)->SetMarked(true);
	BMenuField* afterNthField = new BMenuField("anth", "", fAfterNthMenu);
	afterNthField->SetDivider(0.0f); afterNthField->SetExplicitMinSize(BSize(98, B_SIZE_UNSET)); afterNthField->SetExplicitMaxSize(BSize(98, B_SIZE_UNSET));

	fAfterWeekdayMenu = new BPopUpMenu("DzienPo");
	for (int i = 0; i < 7; i++) fAfterWeekdayMenu->AddItem(new BMenuItem(FullWeekdayName(i), new BMessage(MSG_UPDATE_PREV)));
	fAfterWeekdayMenu->ItemAt(dt.tm_wday)->SetMarked(true);
	BMenuField* afterWdField = new BMenuField("awd", "", fAfterWeekdayMenu);
	afterWdField->SetDivider(0.0f); afterWdField->SetExplicitMinSize(BSize(124, B_SIZE_UNSET)); afterWdField->SetExplicitMaxSize(BSize(124, B_SIZE_UNSET));

	fModeNthInMonthRadio = new BRadioButton("m_nth", "", new BMessage(MSG_UPDATE_PREV));
	fModeNthInMonthRadio->SetExplicitMinSize(BSize(20, 24)); fModeNthInMonthRadio->SetExplicitAlignment(BAlignment(B_ALIGN_LEFT, B_ALIGN_VERTICAL_CENTER));
	fNthMenu = new BPopUpMenu("KtoryM");
	for (int i = 0; i < 5; i++) fNthMenu->AddItem(new BMenuItem(TR(nthPl[i], nthEn[i]), new BMessage(MSG_UPDATE_PREV)));
	fNthMenu->ItemAt(nthIdx)->SetMarked(true);
	BMenuField* nthField = new BMenuField("nth", "", fNthMenu);
	nthField->SetDivider(0.0f); nthField->SetExplicitMinSize(BSize(98, B_SIZE_UNSET)); nthField->SetExplicitMaxSize(BSize(98, B_SIZE_UNSET));

	fNthWeekdayMenu = new BPopUpMenu("DzienM");
	for (int i = 0; i < 7; i++) fNthWeekdayMenu->AddItem(new BMenuItem(FullWeekdayName(i), new BMessage(MSG_UPDATE_PREV)));
	fNthWeekdayMenu->ItemAt(dt.tm_wday)->SetMarked(true);
	BMenuField* nthWdField = new BMenuField("nthwd", "", fNthWeekdayMenu);
	nthWdField->SetDivider(0.0f); nthWdField->SetExplicitMinSize(BSize(124, B_SIZE_UNSET)); nthWdField->SetExplicitMaxSize(BSize(124, B_SIZE_UNSET));

	BLayoutBuilder::Group<>(dateBox, B_VERTICAL, 5)
		.SetInsets(12, 22, 12, 10)
		.AddGroup(B_HORIZONTAL, 4)
			.Add(fModeExactRadio).Add(dayField).Add(monthField).Add(yearField)
			.AddStrut(8).Add(fRepeatEveryCheck).Add(fEveryDaysControl)
			.Add(new BStringView("days_lbl", TR("dni", "day(s) thereafter"))).AddGlue()
		.End()
		.AddGroup(B_HORIZONTAL, 4)
			.Add(fModeOnOrAfterRadio).Add(afterNthField).Add(afterWdField)
			.AddStrut(4).Add(new BStringView("oa_lbl", TR("w dniu lub po wybranej dacie", "on or after selected date"))).AddGlue()
		.End()
		.AddGroup(B_HORIZONTAL, 4)
			.Add(fModeNthInMonthRadio).Add(nthField).Add(nthWdField)
			.AddStrut(4).Add(new BStringView("in_lbl", TR("w wybranym miesiącu", "in selected month"))).AddGlue()
		.End();

	BBox* midBox = new BBox("mid_box");
	midBox->SetLabel(TR("Czas, wyprzedzenie i zadania", "Timing, advance notice & TODO"));

	fExpireCheck = new BCheckBox("exp_chk", TR("Wygasa po:", "Expire after:"), new BMessage(MSG_UPDATE_PREV));
	fExpDayMenu = new BPopUpMenu("ExpD");
	for (int d = 1; d <= 31; d++) { char b[8]; snprintf(b, sizeof(b), "%02d", d); fExpDayMenu->AddItem(new BMenuItem(b, new BMessage(MSG_UPDATE_PREV))); }
	fExpDayMenu->ItemAt(30)->SetMarked(true);
	BMenuField* expDayField = new BMenuField("exd", "", fExpDayMenu);
	expDayField->SetDivider(0.0f); expDayField->SetExplicitMinSize(BSize(52, B_SIZE_UNSET)); expDayField->SetExplicitMaxSize(BSize(52, B_SIZE_UNSET));

	fExpMonthMenu = new BPopUpMenu("ExpM");
	for (int m = 1; m <= 12; m++) fExpMonthMenu->AddItem(new BMenuItem(MonthName(m), new BMessage(MSG_UPDATE_PREV)));
	fExpMonthMenu->ItemAt(11)->SetMarked(true);
	BMenuField* expMonField = new BMenuField("exm", "", fExpMonthMenu);
	expMonField->SetDivider(0.0f); expMonField->SetExplicitMinSize(BSize(112, B_SIZE_UNSET)); expMonField->SetExplicitMaxSize(BSize(112, B_SIZE_UNSET));

	fExpYearMenu = new BPopUpMenu("ExpY");
	for (int i = 0; i <= 25; i++) { char b[12]; snprintf(b, sizeof(b), "%d", fBaseYear + i); fExpYearMenu->AddItem(new BMenuItem(b, new BMessage(MSG_UPDATE_PREV))); }
	fExpYearMenu->ItemAt(5)->SetMarked(true);
	BMenuField* expYrField = new BMenuField("exy", "", fExpYearMenu);
	expYrField->SetDivider(0.0f); expYrField->SetExplicitMinSize(BSize(68, B_SIZE_UNSET)); expYrField->SetExplicitMaxSize(BSize(68, B_SIZE_UNSET));

	fAdvanceCheck = new BCheckBox("adv_chk", TR("Powiadom", "Issue"), new BMessage(MSG_UPDATE_PREV));
	fAdvanceDaysControl = MakeCompactNumField("adv_d", "3", 32);
	fAdvanceWorkdaysCheck = new BCheckBox("adv_wd", TR("dni wcześniej (bez świąt i weekendów)", "day(s) in advance (not counting holidays/weekend)"), new BMessage(MSG_UPDATE_PREV));

	const char* wkPl[] = { "Nd", "Pn", "Wt", "Śr", "Cz", "Pt", "Sb" };
	const char* wkEn[] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
	for (int i = 0; i < 7; i++) {
		fWeekendChecks[i] = new BCheckBox(wkEn[i], TR(wkPl[i], wkEn[i]), new BMessage(MSG_UPDATE_PREV));
		if (i == 0 || i == 6) fWeekendChecks[i]->SetValue(B_CONTROL_ON);
	}

	fTimedCheck = new BCheckBox("tm_chk", TR("Godzina:", "Timed reminder at:"), new BMessage(MSG_UPDATE_PREV));
	fTimeHourControl = MakeCompactNumField("tm_h", "12", 30);
	fTimeMinControl = MakeCompactNumField("tm_m", "00", 30);
	fWarnCheck = new BCheckBox("wrn_chk", TR("ostrzeż", "with"), new BMessage(MSG_UPDATE_PREV));
	fWarnMinsControl = MakeCompactNumField("wrn_m", "15", 32);
	fRepeatMinsCheck = new BCheckBox("rpm_chk", TR("powtarzaj co", "repeated every"), new BMessage(MSG_UPDATE_PREV));
	fRepeatMinsControl = MakeCompactNumField("rpm_m", "5", 32);

	fDurationCheck = new BCheckBox("dur_chk", TR("Czas trwania:", "Duration:"), new BMessage(MSG_UPDATE_PREV));
	fDurHourControl = MakeCompactNumField("dur_h", "1", 30);
	fDurMinControl = MakeCompactNumField("dur_m", "00", 30);

	fTodoCheck = new BCheckBox("todo_chk", TR("To jest TODO", "This is a TODO"), new BMessage(MSG_UPDATE_PREV));
	fCompleteThroughControl = new BTextControl("ct_txt", TR("Ukończono do:", "Complete through:"), "", new BMessage(MSG_UPDATE_PREV));
	fCompleteThroughControl->SetModificationMessage(new BMessage(MSG_UPDATE_PREV));
	fMaxOverdueControl = new BTextControl("mo_txt", TR("Maks. dni po terminie:", "Max overdue days:"), "", new BMessage(MSG_UPDATE_PREV));
	fMaxOverdueControl->SetExplicitMaxSize(BSize(165, B_SIZE_UNSET));
	fMaxOverdueControl->SetModificationMessage(new BMessage(MSG_UPDATE_PREV));

	BLayoutBuilder::Group<>(midBox, B_VERTICAL, 5)
		.SetInsets(12, 22, 12, 10)
		.AddGroup(B_HORIZONTAL, 4).Add(fExpireCheck).Add(expDayField).Add(expMonField).Add(expYrField).AddGlue().End()
		.AddGroup(B_HORIZONTAL, 4).Add(fAdvanceCheck).Add(fAdvanceDaysControl).Add(fAdvanceWorkdaysCheck).AddGlue().End()
		.AddGroup(B_HORIZONTAL, 6).Add(new BStringView("wk_lbl", TR("Weekend to:", "Weekend is:")))
			.Add(fWeekendChecks[0]).Add(fWeekendChecks[1]).Add(fWeekendChecks[2]).Add(fWeekendChecks[3])
			.Add(fWeekendChecks[4]).Add(fWeekendChecks[5]).Add(fWeekendChecks[6]).AddGlue().End()
		.AddGroup(B_HORIZONTAL, 4)
			.Add(fTimedCheck).Add(fTimeHourControl).Add(new BStringView("c1", ":")).Add(fTimeMinControl)
			.AddStrut(6).Add(fWarnCheck).Add(fWarnMinsControl).Add(new BStringView("m1", TR("min przed", "min advance")))
			.AddStrut(6).Add(fRepeatMinsCheck).Add(fRepeatMinsControl).Add(new BStringView("m2", "min")).AddGlue()
		.End()
		.AddGroup(B_HORIZONTAL, 4).Add(fDurationCheck).Add(fDurHourControl).Add(new BStringView("c2", ":")).Add(fDurMinControl).AddGlue().End()
		.AddGroup(B_HORIZONTAL, 6).Add(fTodoCheck).Add(fCompleteThroughControl, 1.0f).Add(fMaxOverdueControl).End();

	BBox* holBox = new BBox("hol_box");
	holBox->SetLabel(TR("W święta lub weekendy:", "On holidays or weekends:"));
	fHolidayAsUsualRadio = new BRadioButton("h_usual", TR("Wyświetl normalnie", "Issue reminder as usual"), new BMessage(MSG_UPDATE_PREV));
	fHolidayAsUsualRadio->SetValue(B_CONTROL_ON);
	fHolidaySkipRadio = new BRadioButton("h_skip", TR("Pomiń przypomnienie (SKIP)", "Skip reminder"), new BMessage(MSG_UPDATE_PREV));
	fHolidayBeforeRadio = new BRadioButton("h_bef", TR("Przesuń przed święto lub weekend (BEFORE)", "Move reminder before holiday or weekend"), new BMessage(MSG_UPDATE_PREV));
	fHolidayAfterRadio = new BRadioButton("h_aft", TR("Przesuń po święcie lub weekendzie (AFTER)", "Move after holiday or weekend"), new BMessage(MSG_UPDATE_PREV));

	BLayoutBuilder::Group<>(holBox, B_VERTICAL, 2).SetInsets(12, 22, 12, 8)
		.Add(fHolidayAsUsualRadio).Add(fHolidaySkipRadio).Add(fHolidayBeforeRadio).Add(fHolidayAfterRadio);

	BBox* bodyBox = new BBox("body_box");
	bodyBox->SetLabel(TR("Szczegóły wpisu", "Reminder details"));

	fTypeMenu = new BPopUpMenu("MSG");
	fTypeMenu->AddItem(new BMenuItem("MSG", new BMessage(MSG_UPDATE_PREV)));
	fTypeMenu->AddItem(new BMenuItem("FMT", new BMessage(MSG_UPDATE_PREV)));
	fTypeMenu->ItemAt(0)->SetMarked(true);
	BMenuField* typeField = new BMenuField("type_f", TR("Typ treści:", "Body type:"), fTypeMenu);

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

	fSummaryControl = new BTextControl("sum", TR("Tytuł (Summary):", "Summary:"), "", new BMessage(MSG_UPDATE_PREV));
	fSummaryControl->SetModificationMessage(new BMessage(MSG_UPDATE_PREV));
	fLocationControl = new BTextControl("loc", TR("Lokalizacja (Location):", "Location:"), "", new BMessage(MSG_UPDATE_PREV));
	fLocationControl->SetModificationMessage(new BMessage(MSG_UPDATE_PREV));
	fUrlControl = new BTextControl("url", "URL:", "", new BMessage(MSG_UPDATE_PREV));
	fUrlControl->SetModificationMessage(new BMessage(MSG_UPDATE_PREV));

	fDescView = new BTextView("desc_tv");
	fDescView->SetExplicitMinSize(BSize(B_SIZE_UNSET, 46));
	BScrollView* descScroll = new BScrollView("desc_scr", fDescView, 0, false, true);

	BLayoutBuilder::Group<>(bodyBox, B_VERTICAL, 5).SetInsets(12, 22, 12, 10)
		.AddGroup(B_HORIZONTAL, 10).Add(typeField).Add(fileField).AddGlue().End()
		.AddGrid(6, 4)
			.Add(fSummaryControl->CreateLabelLayoutItem(), 0, 0).Add(fSummaryControl->CreateTextViewLayoutItem(), 1, 0)
			.Add(fLocationControl->CreateLabelLayoutItem(), 0, 1).Add(fLocationControl->CreateTextViewLayoutItem(), 1, 1)
			.Add(fUrlControl->CreateLabelLayoutItem(), 0, 2).Add(fUrlControl->CreateTextViewLayoutItem(), 1, 2)
			.Add(new BStringView("dl", TR("Opis (Description):", "Description:")), 0, 3).Add(descScroll, 1, 3)
		.End();

	fPreviewView = new BTextView("prev_tv");
	fPreviewView->MakeEditable(false);
	fPreviewView->SetWordWrap(true);
	fPreviewView->SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	BFont monoFont(be_fixed_font); monoFont.SetSize(monoFont.Size() * 0.86f);
	rgb_color prevCol = tint_color(ui_color(B_PANEL_TEXT_COLOR), B_LIGHTEN_1_TINT);
	fPreviewView->SetFontAndColor(&monoFont, B_FONT_ALL, &prevCol);
	fPreviewView->SetExplicitMinSize(BSize(B_SIZE_UNSET, 36));
	fPreviewView->SetExplicitMaxSize(BSize(B_SIZE_UNSET, 42));

	BButton* cancelBtn = new BButton("cancel", TR("Anuluj", "Cancel"), new BMessage('cncl'));
	BButton* delBtn = new BButton("del", TR("Usuń przypomnienie", "Delete reminder"), new BMessage(MSG_DEL_REM));
	delBtn->SetEnabled(fIsEditMode);
	BButton* saveBtn = new BButton("save", fIsEditMode ? TR("Zastąp przypomnienie", "Replace reminder") : TR("Dodaj przypomnienie", "Add reminder"), new BMessage(MSG_SAVE_REM));
	saveBtn->MakeDefault(true);

	BLayoutBuilder::Group<>(this, B_VERTICAL, 6).SetInsets(12, 10, 12, 10)
		.Add(dateBox).Add(midBox).Add(holBox).Add(bodyBox).Add(fPreviewView)
		.AddGroup(B_HORIZONTAL, 8).Add(delBtn).AddGlue().Add(cancelBtn).Add(saveBtn).End();

	if (fIsEditMode) ParseExistingRule(editDesc);
	else if (initialHour >= 0 && initialHour <= 23) {
		fTimedCheck->SetValue(B_CONTROL_ON);
		char hb[8]; snprintf(hb, sizeof(hb), "%02d", initialHour);
		fTimeHourControl->SetText(hb); fTimeMinControl->SetText("00");
	}
	UpdatePreview();
}

AddReminderWindow::~AddReminderWindow() {}

static int ParseMonthNameToken(const char* tok) {
	const char* shortM[] = { "Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec" };
	const char* fullM[]  = { "January","February","March","April","May","June","July","August","September","October","November","December" };
	for (int i = 0; i < 12; i++) {
		if (strcasecmp(tok, shortM[i]) == 0 || strcasecmp(tok, fullM[i]) == 0) return i + 1;
	}
	return 0;
}

static int ParseWeekdayNameToken(const char* tok) {
	const char* shortW[] = { "Sun","Mon","Tue","Wed","Thu","Fri","Sat" };
	const char* fullW[]  = { "Sunday","Monday","Tuesday","Wednesday","Thursday","Friday","Saturday" };
	for (int i = 0; i < 7; i++) {
		if (strcasecmp(tok, shortW[i]) == 0 || strcasecmp(tok, fullW[i]) == 0) return i;
	}
	return -1;
}

static BString ExtractInfoTag(const BString& line, const char* key) {
	BString pat("INFO \""); pat += key; pat += ": ";
	int p = line.IFindFirst(pat);
	if (p < 0) return "";
	p += pat.Length();
	BString val;
	for (int i = p; i < line.Length(); i++) {
		char c = line.ByteAt(i);
		if (c == '\\' && i + 1 < line.Length()) {
			char nxt = line.ByteAt(i + 1);
			if (nxt == 'n') { val += '\n'; i++; continue; }
			if (nxt == '"') { val += '"'; i++; continue; }
		}
		if (c == '"') break;
		val += c;
	}
	return val;
}

void AddReminderWindow::ParseExistingRule(const BString& searchDesc) {
	BString cleanDesc(searchDesc);
	int spaceIdx = cleanDesc.FindFirst(' ');
	if (spaceIdx > 0 && cleanDesc.FindFirst(':') > 0 && cleanDesc.FindFirst(':') < spaceIdx) {
		BString timePart; cleanDesc.CopyInto(timePart, 0, spaceIdx); cleanDesc.Remove(0, spaceIdx + 1);
		int hh = 0, mm = 0;
		if (sscanf(timePart.String(), "%d:%d", &hh, &mm) == 2) {
			if ((timePart.FindFirst("pm") >= 0 || timePart.FindFirst("PM") >= 0) && hh < 12) hh += 12;
			else if ((timePart.FindFirst("am") >= 0 || timePart.FindFirst("AM") >= 0) && hh == 12) hh = 0;
			char hb[8], mb[8]; snprintf(hb, sizeof(hb), "%02d", hh); snprintf(mb, sizeof(mb), "%02d", mm);
			fTimedCheck->SetValue(B_CONTROL_ON);
			fTimeHourControl->SetText(hb); fTimeMinControl->SetText(mb);
		}
	}
	fSummaryControl->SetText(cleanDesc.String());

	if (fMatchedFile.Length() > 0 && fKnownLine > 0) {
		FILE* kf = fopen(fMatchedFile.String(), "r");
		if (kf) {
			char lbuf[2048]; int curL = 0;
			while (fgets(lbuf, sizeof(lbuf), kf)) {
				curL++;
				if (curL == fKnownLine) { fOriginalLine = lbuf; break; }
			}
			fclose(kf);
		}
	}
	if (fOriginalLine.Length() == 0) {
		if (!FindReminderInTree(fRemFile, cleanDesc, fOrigYear, fOrigMonth, fOrigDay, fMatchedFile, fOriginalLine))
			return;
	}

	for (size_t i = 0; i < fAvailableFiles.size(); i++) {
		if (fAvailableFiles[i] == fMatchedFile && fFileMenu->ItemAt(i))
			fFileMenu->ItemAt(i)->SetMarked(true);
	}

	// Wyciagniecie czystego Summary (po MSG lub FMT)
	int msgPos = fOriginalLine.IFindFirst(" MSG ");
	int fmtPos = fOriginalLine.IFindFirst(" FMT ");
	int bodyPos = -1;
	if (fmtPos >= 0 && (msgPos < 0 || fmtPos < msgPos)) {
		bodyPos = fmtPos + 5;
		if (fTypeMenu->ItemAt(1)) fTypeMenu->ItemAt(1)->SetMarked(true);
	} else if (msgPos >= 0) {
		bodyPos = msgPos + 5;
		if (fTypeMenu->ItemAt(0)) fTypeMenu->ItemAt(0)->SetMarked(true);
	}
	if (bodyPos > 0) {
		BString sumStr;
		fOriginalLine.CopyInto(sumStr, bodyPos, fOriginalLine.Length() - bodyPos);
		sumStr.RemoveAll("\r"); sumStr.RemoveAll("\n"); sumStr.Trim();
		if (sumStr.Length() > 0) fSummaryControl->SetText(sumStr.String());
	}

	// INFO tags (Location, Url/URL, Description)
	BString loc = ExtractInfoTag(fOriginalLine, "Location");
	if (loc.Length() > 0) fLocationControl->SetText(loc.String());
	BString url = ExtractInfoTag(fOriginalLine, "Url");
	if (url.Length() > 0) fUrlControl->SetText(url.String());
	BString desc = ExtractInfoTag(fOriginalLine, "Description");
	if (desc.Length() > 0) fDescView->SetText(desc.String());

	// Tokenizacja czesci przed MSG/FMT i przed INFO
	BString headPart(fOriginalLine);
	if (bodyPos > 5) headPart.Truncate(bodyPos - 5);
	int infoPos = headPart.IFindFirst(" INFO ");
	if (infoPos >= 0) headPart.Truncate(infoPos);

	char buf[2048]; strlcpy(buf, headPart.String(), sizeof(buf));
	std::vector<BString> toks;
	char* t = strtok(buf, " \t\r\n");
	while (t) { toks.push_back(BString(t)); t = strtok(NULL, " \t\r\n"); }

	bool inUntil = false, inAt = false, inOmit = false, hasBack7 = false;
	int parsedDay = -1, parsedMon = -1, parsedYear = -1, parsedWd = -1, repDays = 0;

	for (size_t i = 0; i < toks.size(); i++) {
		const char* s = toks[i].String();
		if (strcasecmp(s, "REM") == 0) continue;
		if (strcasecmp(s, "TAG") == 0 && i + 1 < toks.size()) { i++; continue; }
		if (strcasecmp(s, "UNTIL") == 0) { inUntil = true; inAt = false; inOmit = false; continue; }
		if (strcasecmp(s, "AT") == 0) { inAt = true; inUntil = false; inOmit = false; continue; }
		if (strcasecmp(s, "OMIT") == 0) {
			inOmit = true; inUntil = false; inAt = false;
			for (int w = 0; w < 7; w++) fWeekendChecks[w]->SetValue(B_CONTROL_OFF);
			continue;
		}
		if (strcasecmp(s, "SKIP") == 0) { fHolidaySkipRadio->SetValue(B_CONTROL_ON); inOmit = false; continue; }
		if (strcasecmp(s, "BEFORE") == 0) { fHolidayBeforeRadio->SetValue(B_CONTROL_ON); inOmit = false; continue; }
		if (strcasecmp(s, "AFTER") == 0) { fHolidayAfterRadio->SetValue(B_CONTROL_ON); inOmit = false; continue; }
		if (strcasecmp(s, "TODO") == 0) { fTodoCheck->SetValue(B_CONTROL_ON); inOmit = false; continue; }
		if (strcasecmp(s, "COMPLETE-THROUGH") == 0 && i + 1 < toks.size()) { fCompleteThroughControl->SetText(toks[++i].String()); continue; }
		if (strcasecmp(s, "MAX-OVERDUE") == 0 && i + 1 < toks.size()) { fMaxOverdueControl->SetText(toks[++i].String()); continue; }
		if (strcasecmp(s, "DURATION") == 0 && i + 1 < toks.size()) {
			int dh = 1, dm = 0;
			if (sscanf(toks[++i].String(), "%d:%d", &dh, &dm) == 2) {
				char hb[8], mb[8]; snprintf(hb, sizeof(hb), "%d", dh); snprintf(mb, sizeof(mb), "%02d", dm);
				fDurationCheck->SetValue(B_CONTROL_ON); fDurHourControl->SetText(hb); fDurMinControl->SetText(mb);
			}
			continue;
		}
		if (strcmp(s, "--7") == 0) { hasBack7 = true; continue; }

		if (inOmit) {
			int w = ParseWeekdayNameToken(s);
			if (w >= 0) { fWeekendChecks[w]->SetValue(B_CONTROL_ON); continue; }
			else inOmit = false;
		}
		if (inAt) {
			if (strchr(s, ':')) {
				int hh = 0, mm = 0;
				if (sscanf(s, "%d:%d", &hh, &mm) == 2) {
					char hb[8], mb[8]; snprintf(hb, sizeof(hb), "%02d", hh); snprintf(mb, sizeof(mb), "%02d", mm);
					fTimedCheck->SetValue(B_CONTROL_ON); fTimeHourControl->SetText(hb); fTimeMinControl->SetText(mb);
				}
				continue;
			}
			if (s[0] == '+' && atoi(s + 1) > 0) { fWarnCheck->SetValue(B_CONTROL_ON); fWarnMinsControl->SetText(s + 1); continue; }
			if (s[0] == '*' && atoi(s + 1) > 0) { fRepeatMinsCheck->SetValue(B_CONTROL_ON); fRepeatMinsControl->SetText(s + 1); continue; }
			inAt = false;
		}
		if (inUntil) {
			int mVal = ParseMonthNameToken(s);
			if (mVal > 0 && fExpMonthMenu->ItemAt(mVal - 1)) { fExpireCheck->SetValue(B_CONTROL_ON); fExpMonthMenu->ItemAt(mVal - 1)->SetMarked(true); continue; }
			int num = atoi(s);
			if (num >= 1 && num <= 31 && fExpDayMenu->ItemAt(num - 1)) { fExpireCheck->SetValue(B_CONTROL_ON); fExpDayMenu->ItemAt(num - 1)->SetMarked(true); continue; }
			if (num >= fBaseYear && num <= fBaseYear + 25 && fExpYearMenu->ItemAt(num - fBaseYear)) { fExpireCheck->SetValue(B_CONTROL_ON); fExpYearMenu->ItemAt(num - fBaseYear)->SetMarked(true); continue; }
			inUntil = false;
		}

		// Wyprzedzenie przed data (+N lub ++N)
		if (strncmp(s, "++", 2) == 0 && atoi(s + 2) > 0) {
			fAdvanceCheck->SetValue(B_CONTROL_ON); fAdvanceDaysControl->SetText(s + 2); fAdvanceWorkdaysCheck->SetValue(B_CONTROL_OFF); continue;
		}
		if (s[0] == '+' && atoi(s + 1) > 0) {
			fAdvanceCheck->SetValue(B_CONTROL_ON); fAdvanceDaysControl->SetText(s + 1); fAdvanceWorkdaysCheck->SetValue(B_CONTROL_ON); continue;
		}
		if (s[0] == '*' && atoi(s + 1) > 0) { repDays = atoi(s + 1); continue; }

		int wVal = ParseWeekdayNameToken(s);
		if (wVal >= 0) { parsedWd = wVal; continue; }
		int mVal = ParseMonthNameToken(s);
		if (mVal > 0) { parsedMon = mVal; continue; }
		int num = atoi(s);
		if (num >= 1 && num <= 31 && parsedDay < 0) { parsedDay = num; continue; }
		if (num >= 1970 && num <= 2100) { parsedYear = num; continue; }
	}

	// Ustawienie daty i trybu OptionType (1, 2 lub 3 jak w ReadTaggedOptions z oryginalu)
	if (hasBack7 && parsedMon > 0) {
		parsedMon--;
		if (parsedMon < 1) { parsedMon = 12; if (parsedYear > 1970) parsedYear--; }
	}
	if (parsedYear >= fBaseYear && parsedYear <= fBaseYear + 25) {
		fYear = parsedYear; fEveryYear = false;
		if (fYearMenu->ItemAt(fYear - fBaseYear + 1)) fYearMenu->ItemAt(fYear - fBaseYear + 1)->SetMarked(true);
	} else if (parsedYear < 0) {
		fEveryYear = true;
		if (fYearMenu->ItemAt(0)) fYearMenu->ItemAt(0)->SetMarked(true);
	}
	if (parsedMon >= 1 && parsedMon <= 12) {
		fMonth = parsedMon; fEveryMonth = false;
		if (fMonthMenu->ItemAt(fMonth)) fMonthMenu->ItemAt(fMonth)->SetMarked(true);
	} else if (parsedMon < 0) {
		fEveryMonth = true;
		if (fMonthMenu->ItemAt(0)) fMonthMenu->ItemAt(0)->SetMarked(true);
	}
	if (!hasBack7 && parsedDay >= 1 && parsedDay <= 31) {
		fDay = parsedDay; fEveryDay = false;
		if (fDayMenu->ItemAt(fDay)) fDayMenu->ItemAt(fDay)->SetMarked(true);
	} else if (!hasBack7 && parsedDay < 0) {
		fEveryDay = true;
		if (fDayMenu->ItemAt(0)) fDayMenu->ItemAt(0)->SetMarked(true);
	}

	if (repDays > 0 || parsedWd < 0) {
		fModeExactRadio->SetValue(B_CONTROL_ON);
		if (repDays > 0) {
			char rb[12]; snprintf(rb, sizeof(rb), "%d", repDays);
			fRepeatEveryCheck->SetValue(B_CONTROL_ON); fEveryDaysControl->SetText(rb);
		}
	} else if (hasBack7) {
		fModeNthInMonthRadio->SetValue(B_CONTROL_ON);
		if (fNthMenu->ItemAt(4)) fNthMenu->ItemAt(4)->SetMarked(true);
		if (fNthWeekdayMenu->ItemAt(parsedWd)) fNthWeekdayMenu->ItemAt(parsedWd)->SetMarked(true);
	} else if (parsedDay == 1 || parsedDay == 8 || parsedDay == 15 || parsedDay == 22) {
		fModeNthInMonthRadio->SetValue(B_CONTROL_ON);
		int ord = (parsedDay - 1) / 7;
		if (fNthMenu->ItemAt(ord)) fNthMenu->ItemAt(ord)->SetMarked(true);
		if (fNthWeekdayMenu->ItemAt(parsedWd)) fNthWeekdayMenu->ItemAt(parsedWd)->SetMarked(true);
	} else {
		fModeOnOrAfterRadio->SetValue(B_CONTROL_ON);
		if (fAfterWeekdayMenu->ItemAt(parsedWd)) fAfterWeekdayMenu->ItemAt(parsedWd)->SetMarked(true);
	}
}

BString AddReminderWindow::BuildRuleString() const {
	const char* fullMonths[] = { "January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December" };
	const char* fullWeekdays[] = { "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday" };
	const char* nthTokens[] = { "1", "8", "15", "22", "Last" };

	BString rule("REM "), part;
	bool needOmit = false;

	if (fModeExactRadio->Value() == B_CONTROL_ON) {
		if (!fEveryDay)   { part.SetToFormat("%d ", fDay); rule += part; }
		if (!fEveryMonth) { part.SetToFormat("%s ", fullMonths[fMonth - 1]); rule += part; }
		if (!fEveryYear)  { part.SetToFormat("%d ", fYear); rule += part; }
		if (fRepeatEveryCheck->Value() == B_CONTROL_ON && !fEveryDay && !fEveryMonth && !fEveryYear) {
			int n = atoi(fEveryDaysControl->Text()); if (n < 1) n = 1;
			part.SetToFormat("*%d ", n); rule += part;
		}
	} else if (fModeOnOrAfterRadio->Value() == B_CONTROL_ON) {
		int nth = fAfterNthMenu->IndexOf(fAfterNthMenu->FindMarked());
		int wd = fAfterWeekdayMenu->IndexOf(fAfterWeekdayMenu->FindMarked());
		int startDay = fDay + nth * 7; if (startDay > 28) startDay = 28;
		part.SetToFormat("%s %d %s %d ", fullWeekdays[wd], startDay, fullMonths[fMonth - 1], fYear); rule += part;
	} else if (fModeNthInMonthRadio->Value() == B_CONTROL_ON) {
		int nth = fNthMenu->IndexOf(fNthMenu->FindMarked());
		int wd = fNthWeekdayMenu->IndexOf(fNthWeekdayMenu->FindMarked());
		if (nth == 4) {
			int nextM = (fMonth == 12) ? 1 : (fMonth + 1);
			int nextY = (fMonth == 12) ? (fYear + 1) : fYear;
			part.SetToFormat("%s 1 --7 %s %d ", fullWeekdays[wd], fullMonths[nextM - 1], nextY);
		} else {
			part.SetToFormat("%s %s %s %d ", nthTokens[nth], fullWeekdays[wd], fullMonths[fMonth - 1], fYear);
		}
		rule += part;
	}

	if (fExpireCheck->Value() == B_CONTROL_ON) {
		int ed = fExpDayMenu->IndexOf(fExpDayMenu->FindMarked()) + 1;
		int em = fExpMonthMenu->IndexOf(fExpMonthMenu->FindMarked()) + 1;
		int ey = fBaseYear + fExpYearMenu->IndexOf(fExpYearMenu->FindMarked());
		part.SetToFormat("UNTIL %d %s %d ", ed, fullMonths[em - 1], ey); rule += part;
	}

	if (fAdvanceCheck->Value() == B_CONTROL_ON) {
		int adv = atoi(fAdvanceDaysControl->Text());
		if (adv > 0) {
			if (fAdvanceWorkdaysCheck->Value() == B_CONTROL_ON) {
				part.SetToFormat("+%d ", adv); needOmit = true;
			} else {
				part.SetToFormat("++%d ", adv);
			}
			rule += part;
		}
	}

	if (fTimedCheck->Value() == B_CONTROL_ON) {
		int hh = atoi(fTimeHourControl->Text()), mm = atoi(fTimeMinControl->Text());
		part.SetToFormat("AT %d:%02d ", hh, mm); rule += part;
		if (fWarnCheck->Value() == B_CONTROL_ON && atoi(fWarnMinsControl->Text()) > 0) { part.SetToFormat("+%d ", atoi(fWarnMinsControl->Text())); rule += part; }
		if (fRepeatMinsCheck->Value() == B_CONTROL_ON && atoi(fRepeatMinsControl->Text()) > 0) { part.SetToFormat("*%d ", atoi(fRepeatMinsControl->Text())); rule += part; }
		if (fDurationCheck->Value() == B_CONTROL_ON) { part.SetToFormat("DURATION %d:%02d ", atoi(fDurHourControl->Text()), atoi(fDurMinControl->Text())); rule += part; }
	}

	if (fTodoCheck->Value() == B_CONTROL_ON) {
		rule += "TODO ";
		if (strlen(fCompleteThroughControl->Text()) > 0) { part.SetToFormat("COMPLETE-THROUGH %s ", fCompleteThroughControl->Text()); rule += part; }
		if (atoi(fMaxOverdueControl->Text()) > 0) { part.SetToFormat("MAX-OVERDUE %d ", atoi(fMaxOverdueControl->Text())); rule += part; }
	}

	if (fHolidaySkipRadio->Value() == B_CONTROL_ON) { rule += "SKIP "; needOmit = true; }
	else if (fHolidayBeforeRadio->Value() == B_CONTROL_ON) { rule += "BEFORE "; needOmit = true; }
	else if (fHolidayAfterRadio->Value() == B_CONTROL_ON) { rule += "AFTER "; needOmit = true; }

	if (needOmit) {
		BString omitDays;
		for (int i = 0; i < 7; i++) {
			if (fWeekendChecks[i]->Value() == B_CONTROL_ON) { if (omitDays.Length() > 0) omitDays += " "; omitDays += fullWeekdays[i]; }
		}
		if (omitDays.Length() > 0) { rule += "OMIT "; rule += omitDays; rule += " "; }
	}

	if (strlen(fLocationControl->Text()) > 0) {
		BString loc(fLocationControl->Text()); loc.ReplaceAll("\"", "\\\"");
		part.SetToFormat("INFO \"Location: %s\" ", loc.String()); rule += part;
	}
	if (fDescView->TextLength() > 0) {
		BString dClean(fDescView->Text()); dClean.ReplaceAll("\n", "\\n"); dClean.ReplaceAll("\"", "\\\"");
		part.SetToFormat("INFO \"Description: %s\" ", dClean.String()); rule += part;
	}
	if (strlen(fUrlControl->Text()) > 0) {
		BString u(fUrlControl->Text()); u.ReplaceAll("\"", "\\\"");
		part.SetToFormat("INFO \"Url: %s\" ", u.String()); rule += part;
	}

	int typeIdx = fTypeMenu->IndexOf(fTypeMenu->FindMarked());
	const char* rtyp = (typeIdx == 1) ? "FMT" : "MSG";
	const char* sum = fSummaryControl->Text();
	part.SetToFormat("%s %s", rtyp, (sum && strlen(sum) > 0) ? sum : "<summary>");
	rule += part;
	return rule;
}

void AddReminderWindow::UpdatePreview() {
	bool exactOn = (fModeExactRadio->Value() == B_CONTROL_ON) && !fEveryDay && !fEveryMonth && !fEveryYear;
	fRepeatEveryCheck->SetEnabled(exactOn);
	fEveryDaysControl->SetEnabled(exactOn && fRepeatEveryCheck->Value() == B_CONTROL_ON);

	bool advOn = (fAdvanceCheck->Value() == B_CONTROL_ON);
	fAdvanceDaysControl->SetEnabled(advOn);
	fAdvanceWorkdaysCheck->SetEnabled(advOn);

	bool tmOn = (fTimedCheck->Value() == B_CONTROL_ON);
	fTimeHourControl->SetEnabled(tmOn); fTimeMinControl->SetEnabled(tmOn);
	fWarnCheck->SetEnabled(tmOn);
	fWarnMinsControl->SetEnabled(tmOn && fWarnCheck->Value() == B_CONTROL_ON);
	fRepeatMinsCheck->SetEnabled(tmOn);
	fRepeatMinsControl->SetEnabled(tmOn && fRepeatMinsCheck->Value() == B_CONTROL_ON);
	fDurationCheck->SetEnabled(tmOn);
	fDurHourControl->SetEnabled(tmOn && fDurationCheck->Value() == B_CONTROL_ON);
	fDurMinControl->SetEnabled(tmOn && fDurationCheck->Value() == B_CONTROL_ON);

	bool todoOn = (fTodoCheck->Value() == B_CONTROL_ON);
	fCompleteThroughControl->SetEnabled(todoOn);
	fMaxOverdueControl->SetEnabled(todoOn);

	BString prev("REM: "); prev += BuildRuleString();
	fPreviewView->SetText(prev.String());
}

void AddReminderWindow::SaveReminder() {
	const char* sum = fSummaryControl->Text();
	if (!sum || strlen(sum) == 0) {
		(new BAlert(TR("Uwaga", "Notice"), TR("Wpisz tytuł przypomnienia (Summary).", "Please enter reminder summary."), "OK"))->Go();
		return;
	}
	BString newRule = BuildRuleString(); newRule += "\n";
	Hide(); Sync();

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
	if (fTarget) {
		BMessage m(MSG_REMINDER_ADDED);
		m.AddString("file1", chosenFile);
		if (fIsEditMode && fMatchedFile.Length() > 0 && fMatchedFile != chosenFile)
			m.AddString("file2", fMatchedFile);
		fTarget->PostMessage(&m);
	}
	PostMessage(B_QUIT_REQUESTED);
}

void AddReminderWindow::DeleteReminder() {
	if (!fIsEditMode) return;
	Hide(); Sync();

	BString srcFile = (fMatchedFile.Length() > 0) ? fMatchedFile : ResolveWriteTargetFile(fRemFile);
	BString origTrim(fOriginalLine); origTrim.RemoveAll("\r"); origTrim.RemoveAll("\n");
	BString sumTxt(fSummaryControl->Text());

	BString tmpFile(srcFile); tmpFile += ".tmp";
	FILE* in = fopen(srcFile.String(), "r"); FILE* out = fopen(tmpFile.String(), "w");
	if (in && out) {
		char line[2048]; bool deleted = false;
		while (fgets(line, sizeof(line), in)) {
			BString curTrim(line); curTrim.RemoveAll("\r"); curTrim.RemoveAll("\n");
			bool matchExact = (origTrim.Length() > 0 && origTrim == curTrim);
			bool matchBody = (origTrim.Length() == 0 && sumTxt.Length() > 0 && strstr(line, sumTxt.String()) != NULL);
			if (!deleted && (matchExact || matchBody)) { deleted = true; continue; }
			fputs(line, out);
		}
		fclose(in); fclose(out);
		rename(tmpFile.String(), srcFile.String());
	}
	if (fTarget) {
		BMessage m(MSG_REMINDER_ADDED);
		m.AddString("file1", srcFile);
		fTarget->PostMessage(&m);
	}
	PostMessage(B_QUIT_REQUESTED);
}

void AddReminderWindow::MessageReceived(BMessage* message) {
	switch (message->what) {
		case 'cncl': Hide(); Sync(); PostMessage(B_QUIT_REQUESTED); break;
		case MSG_DATE_PART: {
			int dIdx = fDayMenu->IndexOf(fDayMenu->FindMarked());
			int mIdx = fMonthMenu->IndexOf(fMonthMenu->FindMarked());
			int yIdx = fYearMenu->IndexOf(fYearMenu->FindMarked());
			fEveryDay   = (dIdx == 0);
			fEveryMonth = (mIdx == 0);
			fEveryYear  = (yIdx == 0);
			if (mIdx > 0) fMonth = mIdx;
			if (yIdx > 0) fYear = fBaseYear + (yIdx - 1);
			if (dIdx > 0) {
				static const int mdays[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
				int maxD = fEveryMonth ? 31 : mdays[fMonth - 1];
				if (!fEveryMonth && fMonth == 2 && !fEveryYear && ((fYear % 4 == 0 && fYear % 100 != 0) || (fYear % 400 == 0))) maxD = 29;
				fDay = (dIdx > maxD) ? maxD : dIdx;
				if (fDayMenu->ItemAt(fDay)) fDayMenu->ItemAt(fDay)->SetMarked(true);
			}
			UpdatePreview();
			break;
		}
		case MSG_UPDATE_PREV: UpdatePreview(); break;
		case MSG_SAVE_REM: SaveReminder(); break;
		case MSG_DEL_REM: DeleteReminder(); break;
		default: BWindow::MessageReceived(message); break;
	}
}
