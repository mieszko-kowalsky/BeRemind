# HaikuRemind

**HaikuRemind** is a native C++ / Haiku API graphical user interface for [Remind](https://skoll.ca), designed as a modern, lightweight replacement for `TkRemind` on **Haiku OS**.

## Features

* **Three Calendar Views:** Month grid with ISO week numbers (`T1`–`T53`), 24-hour Week schedule (`00:00`–`23:00`), and full Day view.
* **Astronomical Moon Phases:** Automatic calculation and rendering of New Moon, First Quarter, Full Moon, and Last Quarter with exact event times.
* **Full Rule Editor:** Visual builder and editor for `REM` rules (exact dates, repeating intervals `*N`, ordinal weekdays in month, `UNTIL`, advance notices `+N` / `++N`, custom weekend definitions, `SKIP` / `BEFORE` / `AFTER` holiday shifting, and timed alerts `AT`).
* **Native System Integration:**
  * Live monitoring of `~/.reminders` via `watch_node` (`B_NODE_MONITOR`).
  * Native desktop alerts via `BNotification` with cooldown protection.
  * Vector HVIF application icon and standard `BAboutWindow`.
* **Bilingual Interface:** Instant switching between **Polish** and **English** from the menu bar.

## Keyboard Shortcuts

| Shortcut | Action |
| :--- | :--- |
| `Alt + N` | Add new reminder |
| `Alt + E` | Open `~/.reminders` in default text editor |
| `Alt + T` | Jump to Today |
| `Alt + Left` / `Alt + Right` | Previous / Next month, week, or day |
| `Alt + 1` / `Alt + 2` / `Alt + 3` | Switch between Month / Week / Day view |
| `Alt + W` | Toggle Sunday as the first day of the week |
| `Alt + M` | Toggle moon phase display |
| `Alt + A` | Show today's scheduled alarms |
| `Alt + Q` | Quit HaikuRemind |

## Building from Source

### Requirements
* Haiku OS with `haiku_devel` and `makefile_engine`
* `remind` (`pkgman install remind`)

### Compile & Package
```sh
./build_package.sh
pkgman install ./haikuremind-1.0.0-1-x86_64.hpkg
```

## License

MIT License. Remind engine is created and maintained by Dianne Skoll.

## Background Notifications (`UserBootscript` or `cronie`)

The package installs `haikuremind-notify` into `/boot/system/bin/haikuremind-notify` for background desktop alerts without keeping the GUI window open:

* `haikuremind-notify` — checks reminders scheduled for the current minute (`AT HH:MM`) and triggers a native `BNotification` if due.
* `haikuremind-notify --today` — displays all reminders scheduled for today.

### Option 1: Built-in `UserBootscript` (recommended, zero dependencies)
Haiku does not include `cron` by default. Add the following loop to `/boot/home/config/settings/boot/UserBootscript` to show today's reminders at login and check timed alarms every minute:

```sh
(
	sleep 5
	/boot/system/bin/haikuremind-notify --today
	while true; do
		sleep 60
		/boot/system/bin/haikuremind-notify
	done
) &
```

### Option 2: Classic `crontab` via `cronie`
If you prefer traditional `crontab`, install `cronie` from HaikuPorts (`pkgman install cronie`) and add:

```cron
* * * * * /boot/system/bin/haikuremind-notify
0 8 * * * /boot/system/bin/haikuremind-notify --today
```
