#include "SearchWindow.h"
#include "Lang.h"
#include <LayoutBuilder.h>
#include <ScrollView.h>
#include <Button.h>
#include <ListItem.h>
#include <Path.h>
#include <cstdio>
#include <cstring>
#include <cctype>

extern std::vector<BString> GetAvailableRemFiles(const BString& remRoot);
extern rgb_color GetCategoryColorForFile(const BString& filePath);

enum { MSG_SEARCH_MOD = 'srmd', MSG_HIT_INV = 'htiv' };

class SearchResultItem : public BListItem {
public:
	SearchResultItem(const BString& dateStr, const BString& fileLeaf,
		rgb_color catColor, const BString& message)
		: BListItem(), fDate(dateStr), fFile(fileLeaf), fColor(catColor), fMsg(message)
	{
	}

	virtual void DrawItem(BView* owner, BRect frame, bool complete) {
		rgb_color bg = IsSelected()
			? ui_color(B_LIST_SELECTED_BACKGROUND_COLOR)
			: ui_color(B_LIST_BACKGROUND_COLOR);
		rgb_color fg = IsSelected()
			? ui_color(B_LIST_SELECTED_ITEM_TEXT_COLOR)
			: ui_color(B_LIST_ITEM_TEXT_COLOR);

		owner->SetLowColor(bg);
		owner->SetHighColor(bg);
		owner->FillRect(frame);

		font_height fh;
		owner->GetFontHeight(&fh);
		float baseline = frame.top + (frame.Height() + fh.ascent - fh.descent) / 2.0f;

		// Kolumna 1: Data (stala szerokosc 95 px)
		BFont regFont(be_plain_font);
		BFont boldFont(be_bold_font);
		owner->SetFont(&boldFont);
		owner->SetHighColor(fg);
		owner->DrawString(fDate.String(), BPoint(frame.left + 8.0f, baseline));

		// Kolumna 2: Kolorowy znacznik + nazwa pliku (stala pozycja X = 105..275 px)
		float col2X = frame.left + 105.0f;
		BRect swatch(col2X, frame.top + 4.0f, col2X + 10.0f, frame.bottom - 4.0f);
		owner->SetHighColor(fColor);
		owner->FillRoundRect(swatch, 2, 2);

		owner->SetFont(&regFont);
		owner->SetHighColor(tint_color(fg, B_LIGHTEN_1_TINT));
		BString fileTrunc(fFile);
		owner->TruncateString(&fileTrunc, B_TRUNCATE_END, 150.0f);
		owner->DrawString(fileTrunc.String(), BPoint(col2X + 16.0f, baseline));

		// Kolumna 3: Tresc przypomnienia (stala pozycja X = 285 px do konca)
		float col3X = frame.left + 285.0f;
		owner->SetHighColor(fg);
		BString msgTrunc(fMsg);
		owner->TruncateString(&msgTrunc, B_TRUNCATE_END, frame.right - col3X - 8.0f);
		owner->DrawString(msgTrunc.String(), BPoint(col3X, baseline));
	}

private:
	BString fDate;
	BString fFile;
	rgb_color fColor;
	BString fMsg;
};

static int ParseMonthToken(const char* tok) {
	const char* shortM[] = { "Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec" };
	const char* fullM[]  = { "January","February","March","April","May","June","July","August","September","October","November","December" };
	for (int i = 0; i < 12; i++) {
		if (strcasecmp(tok, shortM[i]) == 0 || strcasecmp(tok, fullM[i]) == 0)
			return i + 1;
	}
	return 0;
}

static BString ExtractCleanMessage(const BString& rawLine) {
	const char* keys[] = { " MSG ", " MSF ", " CAL ", " RUN " };
	int bestPos = -1;
	for (int i = 0; i < 4; i++) {
		int p = rawLine.IFindFirst(keys[i]);
		if (p >= 0 && (bestPos < 0 || p < bestPos))
			bestPos = p;
	}
	if (bestPos >= 0) {
		BString msg;
		rawLine.CopyInto(msg, bestPos + 5, rawLine.Length() - (bestPos + 5));
		msg.Trim();
		return msg;
	}
	return rawLine;
}

SearchWindow::SearchWindow(BWindow* target, const BString& remRoot, int defaultYear)
	: BWindow(BRect(120, 110, 920, 540), TR("Szukaj przypomnień", "Search reminders"),
		B_TITLED_WINDOW_LOOK, B_NORMAL_WINDOW_FEEL, B_ASYNCHRONOUS_CONTROLS),
	fTarget(target), fRemRoot(remRoot), fDefaultYear(defaultYear)
{
	fQueryControl = new BTextControl("q", TR("Szukaj:", "Search:"), "", new BMessage(MSG_SEARCH_MOD));
	fQueryControl->SetModificationMessage(new BMessage(MSG_SEARCH_MOD));

	fResultsList = new BListView("res_list", B_SINGLE_SELECTION_LIST);
	fResultsList->SetInvocationMessage(new BMessage(MSG_HIT_INV));
	BScrollView* scroll = new BScrollView("scr", fResultsList, 0, false, true);

	BButton* jumpBtn = new BButton("jmp", TR("Przejdź do daty", "Go to date"), new BMessage(MSG_HIT_INV));
	jumpBtn->MakeDefault(true);
	BButton* closeBtn = new BButton("cls", TR("Zamknij", "Close"), new BMessage('clse'));

	BLayoutBuilder::Group<>(this, B_VERTICAL, 8)
		.SetInsets(12, 12, 12, 12)
		.Add(fQueryControl)
		.Add(scroll, 1.0f)
		.AddGroup(B_HORIZONTAL).AddGlue().Add(closeBtn).Add(jumpBtn).End();

	fQueryControl->MakeFocus(true);
	PerformSearch();
}

SearchWindow::~SearchWindow() {}

void SearchWindow::PerformSearch() {
	while (fResultsList->CountItems() > 0)
		delete fResultsList->RemoveItem((int32)0);
	fHits.clear();

	BString q(fQueryControl->Text());
	q.ToLower();

	std::vector<BString> files = GetAvailableRemFiles(fRemRoot);
	for (size_t i = 0; i < files.size(); i++) {
		BPath p(files[i].String());
		const char* leaf = p.Leaf() ? p.Leaf() : "";
		rgb_color catColor = GetCategoryColorForFile(files[i]);
		FILE* f = fopen(files[i].String(), "r");
		if (!f) continue;

		char line[2048];
		while (fgets(line, sizeof(line), f)) {
			const char* trim = line;
			while (*trim == ' ' || *trim == '\t') trim++;
			if (*trim == '#' || *trim == '\n' || *trim == '\r' || strncasecmp(trim, "INCLUDE", 7) == 0)
				continue;

			BString rawLine(trim);
			rawLine.RemoveAll("\r"); rawLine.RemoveAll("\n");
			BString lowerLine(rawLine);
			lowerLine.ToLower();

			if (q.Length() > 0 && lowerLine.FindFirst(q) < 0)
				continue;

			int hy = fDefaultYear, hm = 0, hd = 1;
			char copy[2048]; strlcpy(copy, rawLine.String(), sizeof(copy));
			char* tok = strtok(copy, " \t");
			std::vector<BString> toks;
			while (tok) { toks.push_back(BString(tok)); tok = strtok(NULL, " \t"); }

			for (size_t t = 0; t < toks.size(); t++) {
				int mVal = ParseMonthToken(toks[t].String());
				if (mVal > 0) {
					hm = mVal;
					if (t > 0 && isdigit(toks[t - 1].ByteAt(0))) {
						int dVal = atoi(toks[t - 1].String());
						if (dVal >= 1 && dVal <= 31) hd = dVal;
					} else if (t + 1 < toks.size() && isdigit(toks[t + 1].ByteAt(0))) {
						int dVal = atoi(toks[t + 1].String());
						if (dVal >= 1 && dVal <= 31) hd = dVal;
					}
					if (t + 1 < toks.size() && atoi(toks[t + 1].String()) >= 1970)
						hy = atoi(toks[t + 1].String());
					else if (t + 2 < toks.size() && atoi(toks[t + 2].String()) >= 1970)
						hy = atoi(toks[t + 2].String());
					break;
				}
			}

			BString cleanMsg = ExtractCleanMessage(rawLine);
			SearchHit hit = { hy, hm, hd, BString(leaf), cleanMsg };
			fHits.push_back(hit);

			BString dateStr;
			if (hm > 0) dateStr.SetToFormat("%04d-%02d-%02d", hy, hm, hd);
			else dateStr = TR("Cykliczne", "Recurring");

			fResultsList->AddItem(new SearchResultItem(dateStr, BString(leaf), catColor, cleanMsg));
		}
		fclose(f);
	}
	if (fResultsList->CountItems() > 0)
		fResultsList->Select(0);
}

void SearchWindow::JumpToSelected() {
	int32 sel = fResultsList->CurrentSelection();
	if (sel < 0 || sel >= (int32)fHits.size()) return;
	const SearchHit& h = fHits[sel];
	if (fTarget && h.month >= 1 && h.month <= 12) {
		BMessage msg(MSG_JUMP_TO_DATE);
		msg.AddInt32("year", h.year);
		msg.AddInt32("month", h.month);
		msg.AddInt32("day", h.day);
		fTarget->PostMessage(&msg);
	}
	Hide(); Sync(); PostMessage(B_QUIT_REQUESTED);
}

void SearchWindow::MessageReceived(BMessage* message) {
	switch (message->what) {
		case MSG_SEARCH_MOD: PerformSearch(); break;
		case MSG_HIT_INV: JumpToSelected(); break;
		case 'clse': Hide(); Sync(); PostMessage(B_QUIT_REQUESTED); break;
		default: BWindow::MessageReceived(message); break;
	}
}
