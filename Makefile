NAME = HaikuRemind
TYPE = APP
APP_MIME_SIG = application/x-vnd.HaikuRemind
SRCS = main.cpp MainWindow.cpp CalendarView.cpp AddReminderWindow.cpp ToolBarView.cpp Lang.cpp CategoryColorsWindow.cpp SearchWindow.cpp TrayReplicant.cpp
LIBS = be tracker stdc++
SYSTEM_INCLUDE_PATHS = /boot/system/develop/headers/private/interface
OPTIMIZE = FULL
WARNINGS = ALL

include $(BUILDHOME)/etc/makefile-engine
RDEFS = HaikuRemind.rdef
LINKER_FLAGS = -rdynamic
