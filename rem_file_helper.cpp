#include <Directory.h>
#include <Entry.h>
#include <Path.h>
#include <String.h>
#include <InterfaceDefs.h>
#include <sys/stat.h>
#include <cstdio>
#include <cstring>
#include <vector>
#include <map>
#include <algorithm>

std::map<BString, rgb_color> gCustomCategoryColors;

static void CollectRemFilesRecursive(const char* basePath, std::vector<BString>& outFiles) {
	struct stat st;
	if (stat(basePath, &st) != 0) return;
	if (!S_ISDIR(st.st_mode)) {
		outFiles.push_back(BString(basePath));
		return;
	}
	BDirectory dir(basePath);
	BEntry entry;
	while (dir.GetNextEntry(&entry) == B_OK) {
		BPath p;
		if (entry.GetPath(&p) != B_OK) continue;
		const char* name = p.Leaf();
		if (!name || name[0] == '.') continue;
		if (entry.IsDirectory()) {
			CollectRemFilesRecursive(p.Path(), outFiles);
		} else {
			BString s(p.Path());
			if (s.EndsWith(".rem"))
				outFiles.push_back(s);
		}
	}
}

std::vector<BString> GetAvailableRemFiles(const BString& remRoot) {
	std::vector<BString> files;
	CollectRemFilesRecursive(remRoot.String(), files);
	std::sort(files.begin(), files.end());
	if (files.empty()) {
		struct stat st;
		if (stat(remRoot.String(), &st) == 0 && S_ISDIR(st.st_mode)) {
			BPath p(remRoot.String()); p.Append("100-tkremind.rem");
			files.push_back(BString(p.Path()));
		} else {
			files.push_back(remRoot);
		}
	}
	return files;
}

BString ResolveWriteTargetFile(const BString& remRoot) {
	struct stat st;
	if (stat(remRoot.String(), &st) == 0 && S_ISDIR(st.st_mode)) {
		BPath p(remRoot.String());
		p.Append("100-tkremind.rem");
		return BString(p.Path());
	}
	return remRoot;
}

rgb_color GetCategoryColorForFile(const BString& filePath) {
	BPath p(filePath.String());
	const char* leaf = p.Leaf() ? p.Leaf() : "";
	BString key(leaf);
	if (gCustomCategoryColors.find(key) != gCustomCategoryColors.end())
		return gCustomCategoryColors[key];

	if (strstr(leaf, "bank") != NULL)       return make_color(190, 42, 42);
	if (strstr(leaf, "birth") != NULL)      return make_color(142, 68, 173);
	if (strstr(leaf, "health") != NULL)     return make_color(39, 145, 82);
	if (strstr(leaf, "entertain") != NULL)  return make_color(211, 110, 25);
	if (strstr(leaf, "orange") != NULL)     return make_color(230, 120, 20);
	if (strstr(leaf, "season") != NULL)     return make_color(41, 128, 185);
	if (strstr(leaf, "moon") != NULL)       return make_color(80, 95, 115);
	if (strstr(leaf, "default") != NULL)    return make_color(110, 115, 125);
	return make_color(185, 45, 55);
}

bool FindReminderInTree(const BString& remRoot, const BString& cleanDesc,
	int origYear, int origMonth, int origDay, BString& outFile, BString& outLine)
{
	std::vector<BString> files;
	CollectRemFilesRecursive(remRoot.String(), files);

	const char* shortM[] = { "Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec" };
	const char* fullM[]  = { "January","February","March","April","May","June","July","August","September","October","November","December" };
	char p1[32], p2[32], p3[32], p4[32], dayToken[16];
	snprintf(p1, sizeof(p1), "%d %s %d", origDay, shortM[origMonth - 1], origYear);
	snprintf(p2, sizeof(p2), "%s %d %d", shortM[origMonth - 1], origDay, origYear);
	snprintf(p3, sizeof(p3), "%d %s %d", origDay, fullM[origMonth - 1], origYear);
	snprintf(p4, sizeof(p4), "%s %d %d", fullM[origMonth - 1], origDay, origYear);
	snprintf(dayToken, sizeof(dayToken), " %d ", origDay);

	BString dayMatchFile, dayMatchLine;
	BString fallbackFile, fallbackLine;
	for (size_t i = 0; i < files.size(); i++) {
		FILE* f = fopen(files[i].String(), "r");
		if (!f) continue;
		char line[2048];
		while (fgets(line, sizeof(line), f)) {
			// Ignoruj komentarze i dyrektywy INCLUDE
			const char* trim = line;
			while (*trim == ' ' || *trim == '\t') trim++;
			if (*trim == '#' || strncasecmp(trim, "INCLUDE", 7) == 0) continue;

			if (strstr(line, cleanDesc.String()) != NULL) {
				if (fallbackLine.Length() == 0) {
					fallbackFile = files[i];
					fallbackLine = line;
				}
				if (strstr(line, dayToken) != NULL && dayMatchLine.Length() == 0) {
					dayMatchFile = files[i];
					dayMatchLine = line;
				}
				if ((origMonth >= 1 && origMonth <= 12) &&
					(strstr(line, p1) != NULL || strstr(line, p2) != NULL ||
					 strstr(line, p3) != NULL || strstr(line, p4) != NULL)) {
					outFile = files[i];
					outLine = line;
					fclose(f);
					return true;
				}
			}
		}
		fclose(f);
	}
	if (dayMatchLine.Length() > 0) {
		outFile = dayMatchFile;
		outLine = dayMatchLine;
		return true;
	}
	if (fallbackLine.Length() > 0) {
		outFile = fallbackFile;
		outLine = fallbackLine;
		return true;
	}
	return false;
}
