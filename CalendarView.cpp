#include "CalendarView.h"
#include "Lang.h"
#include <Window.h>
#include <Font.h>
#include <PopUpMenu.h>
#include <MenuItem.h>
#include <cstdio>
#include <cstdlib>

CalendarView::CalendarView(const char* name)
	: BView(name, B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
	fSundayFirst(false), fViewMode(CAL_VIEW_MONTH)
{
	time_t now = time(NULL); struct tm* t = localtime(&now);
	fTodayYear = fYear = t->tm_year + 1900;
	fTodayMonth = fMonth = t->tm_mon + 1;
	fTodayDay = fSelectedDay = t->tm_mday;
}

CalendarView::~CalendarView() {}
void CalendarView::AttachedToWindow() { SetViewUIColor(B_PANEL_BACKGROUND_COLOR); MakeFocus(true); }
void CalendarView::SetViewMode(CalendarViewMode mode) { fViewMode = mode; Invalidate(); }
void CalendarView::SetSundayFirst(bool sundayFirst) { fSundayFirst = sundayFirst; Invalidate(); }

int CalendarView::DaysInMonth(int year, int month) const {
	static const int days[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
	int d = days[month - 1];
	if (month == 2 && ((year % 4 == 0 && year % 100 != 0) || (year % 400 == 0))) d = 29;
	return d;
}

int CalendarView::FirstWeekdayOfMonth(int year, int month) const {
	struct tm t = {}; t.tm_year = year - 1900; t.tm_mon = month - 1; t.tm_mday = 1; mktime(&t);
	return fSundayFirst ? t.tm_wday : ((t.tm_wday == 0) ? 6 : t.tm_wday - 1);
}

int CalendarView::ExtractHour(const BString& text) const {
	const char* s = text.String();
	int h = -1, m = -1;
	if (sscanf(s, "%d:%d", &h, &m) == 2 && h >= 0 && h <= 23 && m >= 0 && m <= 59) {
		if ((strstr(s, "pm") || strstr(s, "PM")) && h < 12) h += 12;
		else if ((strstr(s, "am") || strstr(s, "AM")) && h == 12) h = 0;
		return h;
	}
	return -1;
}

void CalendarView::SetMonth(int year, int month) {
	fYear = year; fMonth = month;
	int maxDays = DaysInMonth(fYear, fMonth);
	if (fSelectedDay > maxDays) fSelectedDay = maxDays;
	Invalidate();
}

void CalendarView::SetDate(int year, int month, int day) {
	fYear = year; fMonth = month;
	int maxDays = DaysInMonth(fYear, fMonth);
	fSelectedDay = (day < 1) ? 1 : (day > maxDays ? maxDays : day);
	Invalidate();
}

void CalendarView::ShiftSelectedDays(int deltaDays) {
	struct tm t = {}; t.tm_year = fYear - 1900; t.tm_mon = fMonth - 1; t.tm_mday = fSelectedDay + deltaDays;
	mktime(&t);
	fYear = t.tm_year + 1900; fMonth = t.tm_mon + 1; fSelectedDay = t.tm_mday;
	Invalidate();
}

void CalendarView::StepNext() {
	if (fViewMode == CAL_VIEW_MONTH) {
		int m = fMonth + 1, y = fYear; if (m > 12) { m = 1; y++; } SetMonth(y, m);
	} else ShiftSelectedDays(fViewMode == CAL_VIEW_WEEK ? 7 : 1);
}

void CalendarView::StepPrev() {
	if (fViewMode == CAL_VIEW_MONTH) {
		int m = fMonth - 1, y = fYear; if (m < 1) { m = 12; y--; } SetMonth(y, m);
	} else ShiftSelectedDays(fViewMode == CAL_VIEW_WEEK ? -7 : -1);
}

void CalendarView::GoToday() { fSelectedDay = fTodayDay; SetMonth(fTodayYear, fTodayMonth); }
void CalendarView::SetDayEvents(const std::map<int, std::vector<CalendarEvent> >& events) { fDayEvents = events; Invalidate(); }
void CalendarView::SetMoonPhases(const std::map<int, MoonPhaseInfo>& moons) { fMoonPhases = moons; Invalidate(); }

void CalendarView::ShowContextMenu(BPoint screenWhere, bool hasEvents) {
	BPopUpMenu* menu = new BPopUpMenu("ctx_menu", false, false);
	BString addLabel;
	addLabel.SetToFormat(TR("Dodaj przypomnieńie (%04d-%02d-%02d)...", "Add reminder (%04d-%02d-%02d)..."),
		fYear, fMonth, fSelectedDay);
	menu->AddItem(new BMenuItem(addLabel.String(), new BMessage(MSG_CTX_ADD)));

	BMenuItem* delItem = new BMenuItem(TR("Usuń ostatni wpis z tego dnia", "Delete last entry for this day"),
		new BMessage(MSG_CTX_DEL_LAST));
	delItem->SetEnabled(hasEvents);
	menu->AddItem(delItem);

	menu->AddSeparatorItem();
	menu->AddItem(new BMenuItem(TR("Przejdź do Dzisiaj", "Go to Today"), new BMessage(MSG_CTX_TODAY)));
	menu->AddItem(new BMenuItem(TR("Edytuj plik ~/.reminders...", "Edit ~/.reminders file..."), new BMessage(MSG_CTX_EDIT)));
	menu->SetTargetForItems(Window());
	menu->Go(screenWhere, true, true, true);
}

std::vector<BString> CalendarView::WrapText(const BString& text, float maxWidth, const BFont& font) const {
	std::vector<BString> lines;
	if (text.Length() == 0 || maxWidth <= 10.0f) {
		lines.push_back(text);
		return lines;
	}
	BString remaining(text);
	while (remaining.Length() > 0) {
		if (font.StringWidth(remaining.String()) <= maxWidth) {
			lines.push_back(remaining);
			break;
		}
		int32 len = remaining.CountChars();
		int32 bestCut = 1;
		int32 lastSpace = -1;
		for (int32 i = 1; i <= len; i++) {
			BString sub;
			remaining.CopyCharsInto(sub, 0, i);
			if (font.StringWidth(sub.String()) > maxWidth)
				break;
			bestCut = i;
			if (sub.ByteAt(sub.Length() - 1) == ' ')
				lastSpace = i;
		}
		int32 cutAt = (lastSpace > 1) ? lastSpace : bestCut;
		BString linePart;
		remaining.CopyCharsInto(linePart, 0, cutAt);
		linePart.Trim();
		if (linePart.Length() > 0)
			lines.push_back(linePart);
		remaining.RemoveChars(0, cutAt);
		remaining.Trim();
	}
	return lines;
}

void CalendarView::MouseMoved(BPoint where, uint32 transit, const BMessage* dragMessage) {
	if (transit == B_INSIDE_VIEW || transit == B_ENTERED_VIEW) {
		for (size_t i = 0; i < fEventHitBoxes.size(); i++) {
			if (fEventHitBoxes[i].rect.Contains(where)) {
				SetToolTip(fEventHitBoxes[i].desc.String());
				return;
			}
		}
	}
	SetToolTip((const char*)NULL);
}

void CalendarView::Draw(BRect updateRect) {
	BRect bounds = Bounds();
	fEventHitBoxes.clear();
	if (fViewMode == CAL_VIEW_WEEK) DrawWeekView(bounds);
	else if (fViewMode == CAL_VIEW_DAY) DrawDayView(bounds);
	else DrawMonthView(bounds);
}

void CalendarView::DrawMonthView(BRect bounds) {
	float headerH = 26.0f, weekColW = 52.0f;
	float colW = (bounds.Width() - weekColW) / 7.0f;
	float rowH = (bounds.Height() - headerH) / 6.0f;

	BFont boldFont, regFont, smallFont;
	GetFont(&boldFont); boldFont.SetFace(B_BOLD_FACE);
	GetFont(&regFont); regFont.SetFace(B_REGULAR_FACE);
	GetFont(&smallFont); smallFont.SetSize(regFont.Size() * 0.90f);
	font_height fh; smallFont.GetHeight(&fh);
	float lineH = fh.ascent + fh.descent + fh.leading + 2.0f;

	SetFont(&smallFont); SetHighColor(tint_color(ui_color(B_PANEL_TEXT_COLOR), B_LIGHTEN_1_TINT));
	const char* wkHdr = TR("Tydz.", "Week");
	DrawString(wkHdr, BPoint((weekColW - StringWidth(wkHdr)) / 2.0f, headerH - 7));

	SetFont(&boldFont); SetHighColor(ui_color(B_PANEL_TEXT_COLOR));
	for (int i = 0; i < 7; i++) {
		float left = weekColW + i * colW;
		const char* dName = WeekdayName(i, fSundayFirst);
		DrawString(dName, BPoint(left + (colW - StringWidth(dName)) / 2.0f, headerH - 7));
	}

	int firstDay = FirstWeekdayOfMonth(fYear, fMonth), totalDays = DaysInMonth(fYear, fMonth), day = 1;
	for (int row = 0; row < 6; row++) {
		BRect wkCell(0, headerH + row * rowH, weekColW, headerH + (row + 1) * rowH);
		SetHighColor(tint_color(ui_color(B_PANEL_BACKGROUND_COLOR), B_DARKEN_1_TINT));
		FillRect(wkCell.InsetByCopy(1, 1));

		int refDay = (row * 7 + 3) - firstDay + 1;
		if (refDay < 1) refDay = 1;
		if (refDay <= totalDays) {
			struct tm wt = {}; wt.tm_year = fYear - 1900; wt.tm_mon = fMonth - 1; wt.tm_mday = refDay; mktime(&wt);
			char wbuf[8]; strftime(wbuf, sizeof(wbuf), "%V", &wt);
			char weekLabel[16]; snprintf(weekLabel, sizeof(weekLabel), "%s%s", TR("T", "W"), wbuf);
			SetFont(&boldFont); SetHighColor(tint_color(ui_color(B_PANEL_TEXT_COLOR), B_LIGHTEN_1_TINT));
			DrawString(weekLabel, BPoint((weekColW - StringWidth(weekLabel)) / 2.0f, wkCell.top + rowH / 2.0f + 4.0f));
		}
		SetHighColor(tint_color(ui_color(B_PANEL_BACKGROUND_COLOR), B_DARKEN_2_TINT));
		StrokeRect(wkCell);

		for (int col = 0; col < 7; col++) {
			int idx = row * 7 + col;
			float left = weekColW + col * colW;
			BRect cell(left, headerH + row * rowH, left + colW, headerH + (row + 1) * rowH);

			bool isActive = (idx >= firstDay && day <= totalDays);
			SetHighColor(isActive ? ui_color(B_DOCUMENT_BACKGROUND_COLOR)
				: tint_color(ui_color(B_PANEL_BACKGROUND_COLOR), B_DARKEN_1_TINT));
			FillRect(cell.InsetByCopy(1, 1));

			if (isActive) {
				bool isSel = (day == fSelectedDay);
				bool isToday = (fYear == fTodayYear && fMonth == fTodayMonth && day == fTodayDay);
				if (isSel) {
					rgb_color docBg = ui_color(B_DOCUMENT_BACKGROUND_COLOR);
					SetHighColor(docBg.red < 128 ? make_color(38, 52, 72) : make_color(220, 234, 250));
					FillRect(cell.InsetByCopy(2, 2));
					SetHighColor(70, 130, 210); StrokeRect(cell.InsetByCopy(2, 2));
				}
				if (isToday) {
					SetHighColor(210, 45, 45);
					StrokeRect(cell.InsetByCopy(2, 2)); StrokeRect(cell.InsetByCopy(3, 3));
				}

				SetFont(&boldFont);
				char dayBuf[16]; snprintf(dayBuf, sizeof(dayBuf), "%d", day);
				SetHighColor(isToday ? make_color(220, 60, 60) : ui_color(B_DOCUMENT_TEXT_COLOR));
				DrawString(dayBuf, BPoint(cell.left + (colW - StringWidth(dayBuf)) / 2.0f, cell.top + 15));

				std::map<int, MoonPhaseInfo>::const_iterator mit = fMoonPhases.find(day);
				if (mit != fMoonPhases.end()) {
					float mx = cell.left + 11.0f, my = cell.top + 11.0f, mr = 5.5f;
					BRect mRect(mx - mr, my - mr, mx + mr, my + mr);
					int ph = mit->second.phase;
					if (ph == 0) {
						SetHighColor(45, 45, 50); FillEllipse(mRect);
					} else if (ph == 2) {
						SetHighColor(245, 240, 210); FillEllipse(mRect);
					} else if (ph == 1) {
						SetHighColor(45, 45, 50); FillEllipse(mRect);
						SetHighColor(245, 240, 210); FillArc(mRect, 270.0f, 180.0f);
					} else if (ph == 3) {
						SetHighColor(45, 45, 50); FillEllipse(mRect);
						SetHighColor(245, 240, 210); FillArc(mRect, 90.0f, 180.0f);
					}
					SetHighColor(150, 150, 150); StrokeEllipse(mRect);
					SetFont(&smallFont);
					SetHighColor(tint_color(ui_color(B_DOCUMENT_TEXT_COLOR), B_LIGHTEN_1_TINT));
					DrawString(mit->second.timeStr.String(), BPoint(mx + mr + 4.0f, cell.top + 15));
				}

				std::map<int, std::vector<CalendarEvent> >::const_iterator it = fDayEvents.find(day);
				if (it != fDayEvents.end()) {
					SetFont(&boldFont);
					float yPos = cell.top + 15 + lineH;
					for (size_t e = 0; e < it->second.size(); e++) {
						if (yPos > cell.bottom - 4.0f) break;
						std::vector<BString> wrapped = WrapText(it->second[e].text, colW - 14.0f, boldFont);
						int maxLines = (int)((cell.bottom - (yPos - lineH + 3) - 3.0f) / lineH);
						if (maxLines < 1) break;
						if ((int)wrapped.size() > maxLines) wrapped.resize(maxLines);
						float badgeTop = yPos - lineH + 3.0f;
						float badgeBottom = badgeTop + wrapped.size() * lineH + 2.0f;
						BRect badge(cell.left + 4, badgeTop, cell.right - 4, badgeBottom);
						EventHitBox hb = { badge, day, it->second[e].text, it->second[e].filePath, it->second[e].lineNo };
						fEventHitBoxes.push_back(hb);
						SetHighColor(it->second[e].color); FillRoundRect(badge, 3, 3);
						SetHighColor(255, 255, 255);
						for (size_t wl = 0; wl < wrapped.size(); wl++) {
							DrawString(wrapped[wl].String(), BPoint(cell.left + 7, yPos + wl * lineH));
						}
						yPos = badgeBottom + lineH;
					}
				}
				day++;
			}
			SetHighColor(tint_color(ui_color(B_PANEL_BACKGROUND_COLOR), B_DARKEN_2_TINT));
			StrokeRect(cell);
		}
	}
}

void CalendarView::DrawWeekView(BRect bounds) {
	float headerH = 28.0f, allDayH = 46.0f, timeColW = 54.0f;
	float colW = (bounds.Width() - timeColW) / 7.0f;
	const int numHours = 24;
	float hourH = (bounds.Height() - headerH - allDayH) / (float)numHours;

	BFont boldFont, smallFont;
	GetFont(&boldFont); boldFont.SetFace(B_BOLD_FACE);
	GetFont(&smallFont); smallFont.SetSize(boldFont.Size() * 0.82f);

	int firstDay = FirstWeekdayOfMonth(fYear, fMonth);
	int selRow = (fSelectedDay + firstDay - 1) / 7;
	int startDayOffset = selRow * 7 - firstDay + 1;

	struct tm wt = {}; wt.tm_year = fYear - 1900; wt.tm_mon = fMonth - 1; wt.tm_mday = fSelectedDay; mktime(&wt);
	char wbuf[8]; strftime(wbuf, sizeof(wbuf), "%V", &wt);
	char weekLabel[16]; snprintf(weekLabel, sizeof(weekLabel), "%s%s", TR("T", "W"), wbuf);

	SetFont(&boldFont); SetHighColor(tint_color(ui_color(B_PANEL_TEXT_COLOR), B_LIGHTEN_1_TINT));
	DrawString(weekLabel, BPoint((timeColW - StringWidth(weekLabel)) / 2.0f, headerH - 8));

	rgb_color docBg = ui_color(B_DOCUMENT_BACKGROUND_COLOR);
	rgb_color gridLine = (docBg.red < 128)
		? make_color(docBg.red + 48, docBg.green + 48, docBg.blue + 54)
		: make_color(docBg.red - 20, docBg.green - 20, docBg.blue - 18);

	BRect allDayLblRect(0, headerH, timeColW, headerH + allDayH);
	SetHighColor(tint_color(ui_color(B_PANEL_BACKGROUND_COLOR), B_DARKEN_1_TINT));
	FillRect(allDayLblRect); SetHighColor(gridLine); StrokeRect(allDayLblRect);
	SetFont(&smallFont); SetHighColor(ui_color(B_PANEL_TEXT_COLOR));
	DrawString(TR("Cały dz.", "All day"), BPoint(4, headerH + 26));

	for (int col = 0; col < 7; col++) {
		struct tm dt = {}; dt.tm_year = fYear - 1900; dt.tm_mon = fMonth - 1; dt.tm_mday = startDayOffset + col; mktime(&dt);
		int dispDay = dt.tm_mday, dispMonth = dt.tm_mon + 1, dispYear = dt.tm_year + 1900;
		bool isCurr = (dispMonth == fMonth && dispYear == fYear);

		float left = timeColW + col * colW;
		BString hdr; hdr.SetToFormat("%s %02d.%02d", WeekdayName(col, fSundayFirst), dispDay, dispMonth);
		SetFont(&boldFont); SetHighColor(ui_color(B_PANEL_TEXT_COLOR));
		DrawString(hdr.String(), BPoint(left + (colW - StringWidth(hdr.String())) / 2.0f, headerH - 8));

		BRect adCell(left, headerH, left + colW, headerH + allDayH);
		SetHighColor(isCurr ? tint_color(docBg, B_DARKEN_1_TINT) : tint_color(ui_color(B_PANEL_BACKGROUND_COLOR), B_DARKEN_1_TINT));
		FillRect(adCell); SetHighColor(gridLine); StrokeRect(adCell);

		bool isSel = (isCurr && dispDay == fSelectedDay);
		for (int h = 0; h < numHours; h++) {
			float y = headerH + allDayH + h * hourH;
			BRect slot(left, y, left + colW, y + hourH);
			if (isSel) SetHighColor(docBg.red < 128 ? make_color(34, 46, 64) : make_color(224, 236, 250));
			else if (isCurr) SetHighColor(docBg);
			else SetHighColor(tint_color(ui_color(B_PANEL_BACKGROUND_COLOR), B_DARKEN_1_TINT));
			FillRect(slot); SetHighColor(gridLine); StrokeRect(slot);
		}
		if (dispYear == fTodayYear && dispMonth == fTodayMonth && dispDay == fTodayDay) {
			SetHighColor(210, 45, 45);
			StrokeRect(BRect(left + 1, headerH + 1, left + colW - 1, bounds.Height() - 1));
		}
		if (isCurr) {
			std::map<int, std::vector<CalendarEvent> >::const_iterator it = fDayEvents.find(dispDay);
			if (it != fDayEvents.end()) {
				SetFont(&boldFont); float adY = headerH + 3.0f;
				for (size_t e = 0; e < it->second.size(); e++) {
					int evH = ExtractHour(it->second[e].text);
					BString txt(it->second[e].text); TruncateString(&txt, B_TRUNCATE_END, colW - 12.0f);
					if (evH < 0 && adY + 16.0f <= headerH + allDayH) {
						BRect badge(left + 3, adY, left + colW - 3, adY + 16.0f);
						EventHitBox hb = { badge, dispDay, it->second[e].text }; fEventHitBoxes.push_back(hb);
						SetHighColor(it->second[e].color); FillRoundRect(badge, 3, 3);
						SetHighColor(255, 255, 255); DrawString(txt.String(), BPoint(badge.left + 4, badge.top + 12.0f));
						adY += 19.0f;
					} else if (evH >= 0) {
						float sy = headerH + allDayH + evH * hourH;
						std::vector<BString> wrapped = WrapText(it->second[e].text, colW - 12.0f, boldFont);
						float boxH = (wrapped.size() > 1) ? (hourH * 1.6f) : (hourH - 2.0f);
						BRect evBox(left + 3, sy + 1, left + colW - 3, sy + 1 + boxH);
						EventHitBox hb = { evBox, dispDay, it->second[e].text, it->second[e].filePath, it->second[e].lineNo }; fEventHitBoxes.push_back(hb);
						SetHighColor(it->second[e].color); FillRoundRect(evBox, 3, 3);
						SetHighColor(255, 255, 255);
						for (size_t wl = 0; wl < wrapped.size() && wl < 2; wl++)
							DrawString(wrapped[wl].String(), BPoint(evBox.left + 5, evBox.top + 13.0f + wl * 13.0f));
					}
				}
			}
		}
	}
	for (int h = 0; h < numHours; h++) {
		float y = headerH + allDayH + h * hourH;
		BRect hRect(0, y, timeColW, y + hourH);
		SetHighColor(tint_color(ui_color(B_PANEL_BACKGROUND_COLOR), B_DARKEN_1_TINT));
		FillRect(hRect); SetHighColor(gridLine); StrokeRect(hRect);
		char hStr[12]; snprintf(hStr, sizeof(hStr), "%02d:00", h);
		SetFont(&smallFont); SetHighColor(ui_color(B_PANEL_TEXT_COLOR));
		DrawString(hStr, BPoint((timeColW - StringWidth(hStr)) / 2.0f, y + hourH / 2.0f + 3.0f));
	}
}

void CalendarView::DrawDayView(BRect bounds) {
	float headerH = 32.0f, allDayH = 52.0f, timeColW = 64.0f;
	const int numHours = 24;
	float hourH = (bounds.Height() - headerH - allDayH) / (float)numHours;

	struct tm dt = {}; dt.tm_year = fYear - 1900; dt.tm_mon = fMonth - 1; dt.tm_mday = fSelectedDay; mktime(&dt);
	char wbuf[8]; strftime(wbuf, sizeof(wbuf), "%V", &dt);

	BFont titleFont, boldFont, smallFont;
	GetFont(&titleFont); titleFont.SetFace(B_BOLD_FACE); titleFont.SetSize(titleFont.Size() * 1.15f);
	GetFont(&boldFont); boldFont.SetFace(B_BOLD_FACE);
	GetFont(&smallFont); smallFont.SetSize(titleFont.Size() * 0.78f);

	BString hdr; hdr.SetToFormat("%s, %02d.%02d.%04d (%s %s%s)", FullWeekdayName(dt.tm_wday),
		fSelectedDay, fMonth, fYear, TR("Tydzień", "Week"), TR("T", "W"), wbuf);
	SetFont(&titleFont); SetHighColor(ui_color(B_PANEL_TEXT_COLOR));
	DrawString(hdr.String(), BPoint(10, headerH - 8));

	rgb_color docBg = ui_color(B_DOCUMENT_BACKGROUND_COLOR);
	rgb_color gridLine = (docBg.red < 128)
		? make_color(docBg.red + 48, docBg.green + 48, docBg.blue + 54)
		: make_color(docBg.red - 20, docBg.green - 20, docBg.blue - 18);

	BRect adLbl(0, headerH, timeColW, headerH + allDayH);
	SetHighColor(tint_color(ui_color(B_PANEL_BACKGROUND_COLOR), B_DARKEN_1_TINT));
	FillRect(adLbl); SetHighColor(gridLine); StrokeRect(adLbl);
	SetFont(&smallFont); SetHighColor(ui_color(B_PANEL_TEXT_COLOR));
	DrawString(TR("Cały dzień", "All day"), BPoint(6, headerH + 30));

	BRect adArea(timeColW, headerH, bounds.Width() - 1, headerH + allDayH);
	SetHighColor(tint_color(docBg, B_DARKEN_1_TINT));
	FillRect(adArea); SetHighColor(gridLine); StrokeRect(adArea);

	for (int h = 0; h < numHours; h++) {
		float y = headerH + allDayH + h * hourH;
		BRect hLbl(0, y, timeColW, y + hourH);
		SetHighColor(tint_color(ui_color(B_PANEL_BACKGROUND_COLOR), B_DARKEN_1_TINT));
		FillRect(hLbl); SetHighColor(gridLine); StrokeRect(hLbl);
		char hStr[12]; snprintf(hStr, sizeof(hStr), "%02d:00", h);
		SetHighColor(ui_color(B_PANEL_TEXT_COLOR));
		DrawString(hStr, BPoint((timeColW - StringWidth(hStr)) / 2.0f, y + hourH / 2.0f + 3.0f));

		BRect rowBox(timeColW, y, bounds.Width() - 1, y + hourH);
		SetHighColor(docBg); FillRect(rowBox); SetHighColor(gridLine); StrokeRect(rowBox);
	}

	std::map<int, std::vector<CalendarEvent> >::const_iterator it = fDayEvents.find(fSelectedDay);
	if (it != fDayEvents.end()) {
		SetFont(&boldFont); float adY = headerH + 4.0f;
		for (size_t e = 0; e < it->second.size(); e++) {
			int evH = ExtractHour(it->second[e].text);
			if (evH < 0 && adY + 18.0f <= headerH + allDayH) {
				BRect badge(timeColW + 8, adY, bounds.Width() - 12, adY + 18.0f);
				EventHitBox hb = { badge, fSelectedDay, it->second[e].text }; fEventHitBoxes.push_back(hb);
				SetHighColor(it->second[e].color); FillRoundRect(badge, 4, 4);
				SetHighColor(255, 255, 255); DrawString(it->second[e].text.String(), BPoint(badge.left + 8, badge.top + 13.0f));
				adY += 21.0f;
			} else if (evH >= 0) {
				float sy = headerH + allDayH + evH * hourH;
				BRect evBox(timeColW + 8, sy + 1, bounds.Width() - 12, sy + hourH - 1);
				EventHitBox hb = { evBox, fSelectedDay, it->second[e].text }; fEventHitBoxes.push_back(hb);
				SetHighColor(it->second[e].color); FillRoundRect(evBox, 4, 4);
				SetHighColor(255, 255, 255); DrawString(it->second[e].text.String(), BPoint(evBox.left + 10, evBox.top + hourH / 2.0f + 4.0f));
			}
		}
	}
}

void CalendarView::KeyDown(const char* bytes, int32 numBytes) {
	if (numBytes < 1 || !Window()) return;
	int delta = 0;
	switch (bytes[0]) {
		case B_LEFT_ARROW:  delta = -1; break;
		case B_RIGHT_ARROW: delta = 1; break;
		case B_UP_ARROW:    delta = -7; break;
		case B_DOWN_ARROW:  delta = 7; break;
		case B_RETURN:
		case B_SPACE:
			Window()->PostMessage(MSG_DATE_INVOKED);
			return;
		case B_DELETE:
			Window()->PostMessage(MSG_CTX_DEL_LAST);
			return;
		case B_HOME:
			Window()->PostMessage(MSG_CTX_TODAY);
			return;
		default:
			BView::KeyDown(bytes, numBytes);
			return;
	}
	int oldM = fMonth, oldY = fYear;
	ShiftSelectedDays(delta);
	if (fMonth != oldM || fYear != oldY)
		Window()->PostMessage(MSG_MONTH_WRAPPED);
	else
		Window()->PostMessage(MSG_DATE_SELECTED);
}

void CalendarView::MouseDown(BPoint where) {
	MakeFocus(true);
	BRect bounds = Bounds();
	uint32 buttons = 0; int32 clicks = 1;
	if (Window() && Window()->CurrentMessage()) {
		Window()->CurrentMessage()->FindInt32("buttons", (int32*)&buttons);
		Window()->CurrentMessage()->FindInt32("clicks", &clicks);
	}
	if (buttons & B_PRIMARY_MOUSE_BUTTON) {
		for (size_t i = 0; i < fEventHitBoxes.size(); i++) {
			if (fEventHitBoxes[i].rect.Contains(where) && Window()) {
				fSelectedDay = fEventHitBoxes[i].day; Invalidate();
				Window()->PostMessage(MSG_DATE_SELECTED);
				BMessage msg(MSG_EVENT_CLICKED);
				msg.AddString("desc", fEventHitBoxes[i].desc);
			msg.AddString("file", fEventHitBoxes[i].filePath);
			msg.AddInt32("lineno", fEventHitBoxes[i].lineNo);
				Window()->PostMessage(&msg);
				return;
			}
		}
	}
	if (fViewMode == CAL_VIEW_DAY) {
		if (buttons & B_SECONDARY_MOUSE_BUTTON) {
			bool hasEv = (fDayEvents.find(fSelectedDay) != fDayEvents.end() && !fDayEvents[fSelectedDay].empty());
			ShowContextMenu(ConvertToScreen(where), hasEv);
		} else if (buttons & B_PRIMARY_MOUSE_BUTTON) {
			float headerH = 32.0f, allDayH = 52.0f, timeColW = 64.0f;
			if (where.x > timeColW && where.y >= headerH + allDayH && Window()) {
				int h = (int)((where.y - headerH - allDayH) / ((bounds.Height() - headerH - allDayH) / 24.0f));
				if (h >= 0 && h <= 23) { BMessage msg(MSG_DATE_INVOKED); msg.AddInt32("hour", h); Window()->PostMessage(&msg); }
			} else if (clicks >= 2 && Window()) Window()->PostMessage(MSG_DATE_INVOKED);
		}
		return;
	}
	float headerH = (fViewMode == CAL_VIEW_WEEK) ? 28.0f : 26.0f;
	float leftMargin = (fViewMode == CAL_VIEW_WEEK) ? 54.0f : 52.0f;
	if (where.y < headerH || where.x < leftMargin) return;

	float colW = (bounds.Width() - leftMargin) / 7.0f;
	int col = (int)((where.x - leftMargin) / colW);
	int firstDay = FirstWeekdayOfMonth(fYear, fMonth);
	int clickedDay = (fViewMode == CAL_VIEW_WEEK)
		? (((fSelectedDay + firstDay - 1) / 7) * 7 + col) - firstDay + 1
		: ((int)((where.y - headerH) / ((bounds.Height() - headerH) / 6.0f)) * 7 + col) - firstDay + 1;

	if (clickedDay >= 1 && clickedDay <= DaysInMonth(fYear, fMonth)) {
		fSelectedDay = clickedDay; Invalidate();
		if (Window()) Window()->PostMessage(MSG_DATE_SELECTED);
		if (buttons & B_SECONDARY_MOUSE_BUTTON) {
			bool hasEv = (fDayEvents.find(fSelectedDay) != fDayEvents.end() && !fDayEvents[fSelectedDay].empty());
			ShowContextMenu(ConvertToScreen(where), hasEv);
		} else if (fViewMode == CAL_VIEW_WEEK && (buttons & B_PRIMARY_MOUSE_BUTTON) && where.y >= headerH + 46.0f && Window()) {
			int h = (int)((where.y - headerH - 46.0f) / ((bounds.Height() - headerH - 46.0f) / 24.0f));
			if (h >= 0 && h <= 23) { BMessage msg(MSG_DATE_INVOKED); msg.AddInt32("hour", h); Window()->PostMessage(&msg); }
		} else if (clicks >= 2 && Window()) Window()->PostMessage(MSG_DATE_INVOKED);
	}
}
