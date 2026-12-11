#include "CategoryColorsWindow.h"
#include "Lang.h"
#include <LayoutBuilder.h>
#include <MenuField.h>
#include <MenuItem.h>
#include <Path.h>
#include <Font.h>
#include <map>

extern std::vector<BString> GetAvailableRemFiles(const BString& remRoot);
extern rgb_color GetCategoryColorForFile(const BString& filePath);
extern std::map<BString, rgb_color> gCustomCategoryColors;

enum { MSG_FILE_SEL = 'flsl', MSG_COLOR_CHG = 'clch', MSG_RESET_COL = 'rscl' };

ColorPreviewView::ColorPreviewView()
	: BView("col_prev", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE)
{
	fColor = make_color(185, 45, 55);
	SetExplicitMinSize(BSize(B_SIZE_UNSET, 28));
	SetExplicitMaxSize(BSize(B_SIZE_UNSET, 28));
}

void ColorPreviewView::SetPreviewColor(rgb_color c) {
	fColor = c;
	Invalidate();
}

void ColorPreviewView::Draw(BRect updateRect) {
	BRect b = Bounds();
	SetHighColor(ui_color(B_PANEL_BACKGROUND_COLOR));
	FillRect(b);
	SetHighColor(fColor);
	FillRoundRect(b, 4, 4);
	BFont bold(be_bold_font);
	SetFont(&bold);
	SetHighColor(255, 255, 255);
	const char* sample = TR("Przykładowe przypomnienie (podgląd)", "Sample reminder (preview)");
	font_height fh; bold.GetHeight(&fh);
	float y = (b.Height() + fh.ascent - fh.descent) / 2.0f;
	DrawString(sample, BPoint((b.Width() - StringWidth(sample)) / 2.0f, y));
}

CategoryColorsWindow::CategoryColorsWindow(BWindow* target, const BString& remRoot)
	: BWindow(BRect(160, 120, 560, 380), TR("Kolory kategorii", "Category colors"),
		B_TITLED_WINDOW_LOOK, B_NORMAL_WINDOW_FEEL,
		B_NOT_RESIZABLE | B_ASYNCHRONOUS_CONTROLS | B_AUTO_UPDATE_SIZE_LIMITS),
	fTarget(target)
{
	fFiles = GetAvailableRemFiles(remRoot);
	fFileMenu = new BPopUpMenu("Plik");
	for (size_t i = 0; i < fFiles.size(); i++) {
		BPath p(fFiles[i].String());
		fFileMenu->AddItem(new BMenuItem(p.Leaf(), new BMessage(MSG_FILE_SEL)));
	}
	if (fFileMenu->CountItems() > 0) fFileMenu->ItemAt(0)->SetMarked(true);
	BMenuField* fileField = new BMenuField("ff", TR("Plik kategorii:", "Category file:"), fFileMenu);

	fColorControl = new BColorControl(BPoint(0, 0), B_CELLS_32x8, 8.0f, "cc", new BMessage(MSG_COLOR_CHG));
	fPreview = new ColorPreviewView();
	if (!fFiles.empty()) {
		rgb_color c = GetCategoryColorForFile(fFiles[0]);
		fColorControl->SetValue(c);
		fPreview->SetPreviewColor(c);
	}

	BButton* resetBtn = new BButton("rst", TR("Domyślny", "Reset"), new BMessage(MSG_RESET_COL));
	BButton* closeBtn = new BButton("cls", TR("Zamknij", "Close"), new BMessage('clse'));
	closeBtn->MakeDefault(true);

	BLayoutBuilder::Group<>(this, B_VERTICAL, 10)
		.SetInsets(12, 12, 12, 12)
		.Add(fileField)
		.Add(fColorControl)
		.Add(fPreview)
		.AddGroup(B_HORIZONTAL).Add(resetBtn).AddGlue().Add(closeBtn).End();
}

CategoryColorsWindow::~CategoryColorsWindow() {}

void CategoryColorsWindow::MessageReceived(BMessage* message) {
	int idx = fFileMenu->IndexOf(fFileMenu->FindMarked());
	BString leaf;
	if (idx >= 0 && idx < (int)fFiles.size()) {
		BPath p(fFiles[idx].String());
		leaf = p.Leaf();
	}
	switch (message->what) {
		case MSG_FILE_SEL:
			if (idx >= 0 && idx < (int)fFiles.size()) {
				rgb_color c = GetCategoryColorForFile(fFiles[idx]);
				fColorControl->SetValue(c);
				fPreview->SetPreviewColor(c);
			}
			break;
		case MSG_COLOR_CHG:
			if (leaf.Length() > 0) {
				rgb_color c = fColorControl->ValueAsColor();
				gCustomCategoryColors[leaf] = c;
				fPreview->SetPreviewColor(c);
				if (fTarget) fTarget->PostMessage(MSG_COLORS_UPDATED);
			}
			break;
		case MSG_RESET_COL:
			if (leaf.Length() > 0) {
				gCustomCategoryColors.erase(leaf);
				rgb_color c = GetCategoryColorForFile(fFiles[idx]);
				fColorControl->SetValue(c);
				fPreview->SetPreviewColor(c);
				if (fTarget) fTarget->PostMessage(MSG_COLORS_UPDATED);
			}
			break;
		case 'clse':
			if (fTarget) fTarget->PostMessage(MSG_COLORS_UPDATED);
			Hide(); Sync(); PostMessage(B_QUIT_REQUESTED);
			break;
		default:
			BWindow::MessageReceived(message);
			break;
	}
}
