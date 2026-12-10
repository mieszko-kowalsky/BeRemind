#include "Lang.h"

AppLanguage gLang = LANG_PL;

const char* TR(const char* pl, const char* en) {
	return (gLang == LANG_EN) ? en : pl;
}

const char* MonthName(int month) {
	static const char* pl[] = {
		"Styczeń", "Luty", "Marzec", "Kwiecień", "Maj", "Czerwiec",
		"Lipiec", "Sierpień", "Wrzesień", "Październik", "Listopad", "Grudzień"
	};
	static const char* en[] = {
		"January", "February", "March", "April", "May", "June",
		"July", "August", "September", "October", "November", "December"
	};
	if (month < 1 || month > 12) return "";
	return (gLang == LANG_EN) ? en[month - 1] : pl[month - 1];
}

const char* ShortMonthName(int month) {
	static const char* pl[] = { "Sty", "Lut", "Mar", "Kwi", "Maj", "Cze", "Lip", "Sie", "Wrz", "Paź", "Lis", "Gru" };
	static const char* en[] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
	if (month < 1 || month > 12) return "";
	return (gLang == LANG_EN) ? en[month - 1] : pl[month - 1];
}

const char* WeekdayName(int idx, bool sundayFirst) {
	static const char* monPl[] = { "Poniedziałek", "Wtorek", "Środa", "Czwartek", "Piątek", "Sobota", "Niedziela" };
	static const char* sunPl[] = { "Niedziela", "Poniedziałek", "Wtorek", "Środa", "Czwartek", "Piątek", "Sobota" };
	static const char* monEn[] = { "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday", "Sunday" };
	static const char* sunEn[] = { "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday" };
	if (gLang == LANG_EN)
		return sundayFirst ? sunEn[idx] : monEn[idx];
	return sundayFirst ? sunPl[idx] : monPl[idx];
}

const char* FullWeekdayName(int tm_wday) {
	static const char* pl[] = { "Niedziela", "Poniedziałek", "Wtorek", "Środa", "Czwartek", "Piątek", "Sobota" };
	static const char* en[] = { "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday" };
	if (tm_wday < 0 || tm_wday > 6) return "";
	return (gLang == LANG_EN) ? en[tm_wday] : pl[tm_wday];
}
