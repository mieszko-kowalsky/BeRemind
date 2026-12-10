#ifndef CATEGORY_COLORS_WINDOW_H
#define CATEGORY_COLORS_WINDOW_H

#include <Window.h>
#include <PopUpMenu.h>
#include <ColorControl.h>
#include <Button.h>
#include <View.h>
#include <String.h>
#include <vector>

#define MSG_COLORS_UPDATED 'clup'

class ColorPreviewView : public BView {
public:
	ColorPreviewView();
	void SetPreviewColor(rgb_color c);
	virtual void Draw(BRect updateRect);
private:
	rgb_color fColor;
};

class CategoryColorsWindow : public BWindow {
public:
	CategoryColorsWindow(BWindow* target, const BString& remRoot);
	virtual ~CategoryColorsWindow();
	virtual void MessageReceived(BMessage* message);

private:
	BWindow* fTarget;
	BPopUpMenu* fFileMenu;
	BColorControl* fColorControl;
	ColorPreviewView* fPreview;
	std::vector<BString> fFiles;
};

#endif
