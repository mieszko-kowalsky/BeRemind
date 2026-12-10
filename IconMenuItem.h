#ifndef ICON_MENU_ITEM_H
#define ICON_MENU_ITEM_H

#include <MenuItem.h>
#include <Bitmap.h>

class IconMenuItem : public BMenuItem {
public:
	IconMenuItem(const char* label, BMessage* message, BBitmap* icon, char shortcut = 0)
		: BMenuItem(label, message, shortcut), fIcon(icon) {}
	virtual ~IconMenuItem() { delete fIcon; }

	virtual void GetContentSize(float* width, float* height) {
		BMenuItem::GetContentSize(width, height);
		*width += 22.0f;
		if (*height < 18.0f) *height = 18.0f;
	}

	virtual void DrawContent() {
		BMenu* menu = Menu();
		if (menu && fIcon) {
			BPoint loc = ContentLocation();
			menu->SetDrawingMode(B_OP_ALPHA);
			menu->DrawBitmap(fIcon, BPoint(loc.x, loc.y + 1));
			menu->MovePenTo(loc.x + 22.0f, loc.y);
		}
		BMenuItem::DrawContent();
	}

private:
	BBitmap* fIcon;
};

#endif
