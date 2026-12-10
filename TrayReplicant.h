#ifndef TRAY_REPLICANT_H
#define TRAY_REPLICANT_H

#include <View.h>
#include <Message.h>

class _EXPORT TrayReplicant : public BView {
public:
	TrayReplicant(BRect frame, int32 resizingMode);
	TrayReplicant(BMessage* archive);
	virtual ~TrayReplicant();

	static BArchivable* Instantiate(BMessage* archive);
	virtual status_t Archive(BMessage* archive, bool deep = true) const;

	virtual void AttachedToWindow();
	virtual void Draw(BRect updateRect);
	virtual void MouseDown(BPoint where);
	virtual void MessageReceived(BMessage* message);
};

extern "C" _EXPORT BView* instantiate_deskbar_item(float maxWidth, float maxHeight);

#endif
