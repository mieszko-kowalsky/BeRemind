#include "ToolBarView.h"
#include "Lang.h"
#include <Window.h>
#include <Font.h>

enum {
	MSG_OPEN_ADV    = 'opad',
	MSG_EDIT_FILE   = 'edfl',
	MSG_TEST_NOTIFY = 'tstn',
	MSG_TODAY       = 'tdy ',
	MSG_VIEW_MONTH  = 'vwmn',
	MSG_VIEW_WEEK   = 'vwwk',
	MSG_VIEW_DAY    = 'vwdy',
	MSG_OPEN_COLORS = 'opcl',
	MSG_OPEN_SEARCH = 'opsr',
	MSG_UNDO        = 'undo',
	MSG_REDO        = 'redo'
};

ToolBarView::ToolBarView(const char* name)
	: BView(name, B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
	fHoverIndex(-1),
	fActiveMode(0),
	fAlarmCooldown(false)
{
	SetExplicitMinSize(BSize(B_SIZE_UNSET, 34));
	SetExplicitMaxSize(BSize(B_SIZE_UNSET, 34));
}

ToolBarView::~ToolBarView() {}
void ToolBarView::AttachedToWindow() { SetViewUIColor(B_PANEL_BACKGROUND_COLOR); }
void ToolBarView::SetActiveViewMode(int mode) { fActiveMode = mode; Invalidate(); }
void ToolBarView::SetAlarmCooldown(bool cooldown) { fAlarmCooldown = cooldown; Invalidate(); }

void ToolBarView::DrawIcon(int idx, BRect r) {
	float cx = (r.left + r.right) / 2.0f, cy = (r.top + r.bottom) / 2.0f;
	SetPenSize(1.5f);
	if (idx == 0) {
		SetHighColor(46, 160, 67); FillEllipse(BPoint(cx, cy), 8.5f, 8.5f);
		SetHighColor(255, 255, 255);
		FillRect(BRect(cx - 1.2f, cy - 5.0f, cx + 1.2f, cy + 5.0f));
		FillRect(BRect(cx - 5.0f, cy - 1.2f, cx + 5.0f, cy + 1.2f));
	} else if (idx == 1) {
		SetHighColor(55, 115, 200); FillRoundRect(BRect(cx - 6, cy - 8, cx + 6, cy + 8), 2, 2);
		SetHighColor(255, 255, 255);
		FillRect(BRect(cx - 3.5f, cy - 4, cx + 3.5f, cy - 2.5f));
		FillRect(BRect(cx - 3.5f, cy - 0.5f, cx + 3.5f, cy + 1.0f));
		FillRect(BRect(cx - 3.5f, cy + 3.0f, cx + 1.5f, cy + 4.5f));
	} else if (idx == 2) {
		if (fAlarmCooldown) SetHighColor(125, 125, 125);
		else SetHighColor(225, 150, 30);
		FillEllipse(BPoint(cx, cy - 1), 6.5f, 6.5f);
		FillRect(BRect(cx - 7.5f, cy + 1, cx + 7.5f, cy + 4.5f));
		FillEllipse(BPoint(cx, cy + 7.5f), 2.5f, 2.5f);
	} else if (idx == 3) {
		SetHighColor(245, 245, 245); FillRoundRect(BRect(cx - 7, cy - 7, cx + 7, cy + 7), 2, 2);
		SetHighColor(210, 50, 50); FillRect(BRect(cx - 7, cy - 7, cx + 7, cy - 3));
		SetHighColor(70, 70, 70); StrokeRoundRect(BRect(cx - 7, cy - 7, cx + 7, cy + 7), 2, 2);
		FillRect(BRect(cx - 2, cy, cx + 2, cy + 4));
	} else if (idx == 4) {
		SetHighColor(ui_color(B_PANEL_TEXT_COLOR)); StrokeRect(BRect(cx - 7, cy - 7, cx + 7, cy + 7));
		StrokeLine(BPoint(cx - 7, cy - 2), BPoint(cx + 7, cy - 2));
		StrokeLine(BPoint(cx - 7, cy + 3), BPoint(cx + 7, cy + 3));
		StrokeLine(BPoint(cx - 2, cy - 7), BPoint(cx - 2, cy + 7));
		StrokeLine(BPoint(cx + 3, cy - 7), BPoint(cx + 3, cy + 7));
	} else if (idx == 5) {
		SetHighColor(ui_color(B_PANEL_TEXT_COLOR)); StrokeRect(BRect(cx - 7, cy - 7, cx + 7, cy + 7));
		StrokeLine(BPoint(cx - 3.5f, cy - 7), BPoint(cx - 3.5f, cy + 7));
		StrokeLine(BPoint(cx, cy - 7), BPoint(cx, cy + 7));
		StrokeLine(BPoint(cx + 3.5f, cy - 7), BPoint(cx + 3.5f, cy + 7));
	} else if (idx == 6) {
		SetHighColor(ui_color(B_PANEL_TEXT_COLOR)); StrokeRect(BRect(cx - 7, cy - 7, cx + 7, cy + 7));
		StrokeLine(BPoint(cx - 4, cy - 3), BPoint(cx + 4, cy - 3));
		StrokeLine(BPoint(cx - 4, cy + 1), BPoint(cx + 4, cy + 1));
		StrokeLine(BPoint(cx - 4, cy + 5), BPoint(cx + 1, cy + 5));
	} else if (idx == 7) {
		// Paleta kolorow kategorii
		SetHighColor(200, 45, 50);  FillRoundRect(BRect(cx - 7, cy - 7, cx - 1, cy - 1), 2, 2);
		SetHighColor(40, 150, 85);  FillRoundRect(BRect(cx + 1, cy - 7, cx + 7, cy - 1), 2, 2);
		SetHighColor(45, 125, 200); FillRoundRect(BRect(cx - 7, cy + 1, cx - 1, cy + 7), 2, 2);
		SetHighColor(225, 130, 30); FillRoundRect(BRect(cx + 1, cy + 1, cx + 7, cy + 7), 2, 2);
	} else if (idx == 8) {
		// Lupa wyszukiwania
		SetHighColor(ui_color(B_PANEL_TEXT_COLOR));
		StrokeEllipse(BPoint(cx - 2, cy - 2), 5.0f, 5.0f);
		StrokeLine(BPoint(cx + 2, cy + 2), BPoint(cx + 7, cy + 7));
	} else if (idx == 9) {
		// Cofnij (strzalka w lewo po luku)
		SetHighColor(55, 125, 200);
		StrokeArc(BPoint(cx + 1, cy + 2), 6.0f, 5.0f, 30.0f, 150.0f);
		FillTriangle(BPoint(cx - 7, cy + 1), BPoint(cx - 2, cy - 3), BPoint(cx - 2, cy + 4));
	} else if (idx == 10) {
		// Ponow (strzalka w prawo po luku)
		SetHighColor(55, 125, 200);
		StrokeArc(BPoint(cx - 1, cy + 2), 6.0f, 5.0f, 0.0f, 150.0f);
		FillTriangle(BPoint(cx + 7, cy + 1), BPoint(cx + 2, cy - 3), BPoint(cx + 2, cy + 4));
	}
	SetPenSize(1.0f);
}

void ToolBarView::Draw(BRect updateRect) {
	BRect b = Bounds();
	SetHighColor(tint_color(ui_color(B_PANEL_BACKGROUND_COLOR), B_DARKEN_2_TINT));
	StrokeLine(BPoint(0, b.bottom), BPoint(b.right, b.bottom));

	const char* tips[11] = {
		TR("Dodaj przypomnienie...", "Add reminder..."),
		TR("Edytuj plik ~/.reminders", "Edit ~/.reminders file"),
		TR("Pokaż alarmy na dziś", "Show today's alarms"),
		TR("Przejdź do Dzisiaj", "Go to Today"),
		TR("Widok: Miesiąc", "View: Month"),
		TR("Widok: Tydzień", "View: Week"),
		TR("Widok: Dzień", "View: Day"),
		TR("Kolory kategorii...", "Category colors..."),
		TR("Szukaj przypomnień...", "Search reminders..."),
		TR("Cofnij zmianę", "Undo"),
		TR("Ponów zmianę", "Redo")
	};

	for (int i = 0; i < 11; i++) {
		float x = 8.0f + i * 32.0f + ((i >= 4) ? 14.0f : 0.0f) + ((i >= 7) ? 14.0f : 0.0f);
		BRect btnRect(x, 3, x + 28, 30);
		bool isSel = (i >= 4 && i <= 6 && (i - 4) == fActiveMode);
		if (isSel) {
			SetHighColor(tint_color(ui_color(B_CONTROL_HIGHLIGHT_COLOR), B_LIGHTEN_1_TINT));
			FillRoundRect(btnRect, 4, 4);
			SetHighColor(ui_color(B_CONTROL_HIGHLIGHT_COLOR));
			StrokeRoundRect(btnRect, 4, 4);
		} else if (i == fHoverIndex) {
			SetHighColor(tint_color(ui_color(B_PANEL_BACKGROUND_COLOR), B_DARKEN_1_TINT));
			FillRoundRect(btnRect, 4, 4);
			SetHighColor(tint_color(ui_color(B_PANEL_BACKGROUND_COLOR), B_DARKEN_2_TINT));
			StrokeRoundRect(btnRect, 4, 4);
		}
		DrawIcon(i, btnRect);
	}

	SetHighColor(tint_color(ui_color(B_PANEL_BACKGROUND_COLOR), B_DARKEN_2_TINT));
	StrokeLine(BPoint(141, 6), BPoint(141, 27));
	StrokeLine(BPoint(251, 6), BPoint(251, 27));

	if (fHoverIndex >= 0 && fHoverIndex < 11) {
		BFont f(be_plain_font); f.SetSize(f.Size() * 0.9f); SetFont(&f);
		SetHighColor(ui_color(B_PANEL_TEXT_COLOR));
		DrawString(tips[fHoverIndex], BPoint(404.0f, 21.0f));
	}
}

void ToolBarView::MouseMoved(BPoint where, uint32 transit, const BMessage* dragMessage) {
	int newHover = -1;
	if (transit == B_INSIDE_VIEW || transit == B_ENTERED_VIEW) {
		for (int i = 0; i < 11; i++) {
			float x = 8.0f + i * 32.0f + ((i >= 4) ? 14.0f : 0.0f) + ((i >= 7) ? 14.0f : 0.0f);
			if (BRect(x, 3, x + 28, 30).Contains(where)) { newHover = i; break; }
		}
	}
	if (newHover != fHoverIndex) { fHoverIndex = newHover; Invalidate(); }
}

void ToolBarView::MouseDown(BPoint where) {
	uint32 msgs[11] = {
		MSG_OPEN_ADV, MSG_EDIT_FILE, MSG_TEST_NOTIFY, MSG_TODAY,
		MSG_VIEW_MONTH, MSG_VIEW_WEEK, MSG_VIEW_DAY,
		MSG_OPEN_COLORS, MSG_OPEN_SEARCH, MSG_UNDO, MSG_REDO
	};
	for (int i = 0; i < 11; i++) {
		float x = 8.0f + i * 32.0f + ((i >= 4) ? 14.0f : 0.0f) + ((i >= 7) ? 14.0f : 0.0f);
		if (BRect(x, 3, x + 28, 30).Contains(where) && Window()) {
			if (i == 2 && fAlarmCooldown) break;
			Window()->PostMessage(msgs[i]);
			break;
		}
	}
}
