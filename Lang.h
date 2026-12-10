#ifndef LANG_H
#define LANG_H

enum AppLanguage {
	LANG_PL = 0,
	LANG_EN = 1
};

extern AppLanguage gLang;

const char* TR(const char* pl, const char* en);
const char* MonthName(int month);
const char* ShortMonthName(int month);
const char* WeekdayName(int idx, bool sundayFirst);
const char* FullWeekdayName(int tm_wday);

#endif
