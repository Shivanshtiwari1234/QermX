# QermX

QermX (pronounced "qua-rm-ex") is an open-source Linux terminal emulator built with C++20, Qt 6, and libvterm.

## Features

- **Qt 6 interface** with a custom frameless window.
- Custom title bar with minimize, maximize, restore, and close controls.
- Window dragging and double-click maximize.
- Real shell integration through a Linux pseudo-terminal (PTY).
- Asynchronous terminal input and output using `QSocketNotifier`.
- Non-blocking PTY input with queued writes.
- ANSI escape sequence processing through libvterm.
- UTF-8 and Unicode character support.
- Terminal cursor and text rendering.
- Automatic terminal resizing.
- Scrollback buffer with mouse-wheel scrolling.
- Nord-inspired terminal appearance.
- Text selection using mouse dragging.
- Double-click word selection.
- Selection highlighting.
- Clipboard copy using `Ctrl + Shift + C`.
- Clipboard paste using `Ctrl + Shift + V`.

## Project Structure

```text
QermX/
├── CMakeLists.txt
├── README.md
├── LICENSE
├── .gitignore
├── run
└── src/
    ├── main.cpp
    ├── TitleBar.hpp
    ├── TitleBar.cpp
    ├── TerminalWidget.hpp
    ├── TerminalWidget.cpp
    └── TerminalWidgetRendering.cpp
```

## Technologies

- C++20
- Qt 6 Widgets
- libvterm
- CMake
- Ninja
- Linux PTY

## Dependencies

On Arch Linux:

```bash
sudo pacman -S base-devel cmake ninja qt6-base libvterm pkgconf
```

## Building and Running

Use the included run script:

```bash
./run
```

Alternatively, build manually:

```bash
cmake -S . -B build -G Ninja
cmake --build build
./build/qermx
```

## Planned Features

- Cursor blinking and additional cursor styles.
- Mouse reporting.
- Terminal tabs.
- Configurable keyboard shortcuts.
- Custom fonts and themes.
- Native resizing for the frameless window.
- Further rendering and performance improvements.

## License

QermX is licensed under the GNU General Public License v3.0 or later (GPL-3.0-or-later).