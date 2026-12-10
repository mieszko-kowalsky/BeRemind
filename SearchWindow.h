#ifndef SEARCH_WINDOW_H
#define SEARCH_WINDOW_H

#include <Window.h>
#include <TextControl.h>
#include <ListView.h>
#include <String.h>
#include <vector>

#define MSG_JUMP_TO_DATE 'jmpd'

struct SearchHit {
	int year;
	int month;
	int day;
	BString fileLeaf;
	BString ruleText;
};

class SearchWindow : public BWindow {
public:
	SearchWindow(BWindow* target, const BString& remRoot, int defaultYear);
	virtual ~SearchWindow();
	virtual void MessageReceived(BMessage* message);

private:
	void PerformSearch();
	void JumpToSelected();

	BWindow* fTarget;
	BString fRemRoot;
	int fDefaultYear;
	BTextControl* fQueryControl;
	BListView* fResultsList;
	std::vector<SearchHit> fHits;
};

#endif
