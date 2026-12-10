#ifndef TOOLBAR_VIEW_H
#define TOOLBAR_VIEW_H

#include <View.h>
#include <Message.h>

class ToolBarView : public BView {
public:
	ToolBarView(const char* name);
	virtual ~ToolBarView();

	virtual void Draw(BRect updateRect);
	virtual void MouseMoved(BPoint where, uint32 transit, const BMessage* dragMessage);
	virtual void MouseDown(BPoint where);
	virtual void AttachedToWindow();

	void SetActiveViewMode(int mode);
	void SetAlarmCooldown(bool cooldown);

private:
	void DrawIcon(int index, BRect rect);
	int fHoverIndex;
	int fActiveMode;
	bool fAlarmCooldown;
};

#endif
