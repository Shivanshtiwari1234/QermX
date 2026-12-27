# QermX

QermX (pronounced "qua-rm-ex") is an open-source Linux terminal emulator built with C++20, Qt 6, and libvterm.

## Features

- Qt 6 graphical interface.
- Custom frameless window with a modern title bar.
- Custom minimize, maximize, restore and close controls.
- Window dragging and double-click maximize.
- Custom terminal widget.
- Linux pseudo-terminal support using `forkpty()`.
- Launches the user's default shell through `$SHELL`.
- Interactive shell input and output.
- Asynchronous terminal output using `QSocketNotifier`.
- Terminal escape-sequence parsing through libvterm.
- UTF-8 character support.
- ANSI colours and text formatting.
- Cursor positioning and screen updates.
- Keyboard input and common special keys.
- Terminal resizing.
- Monospaced font with consistent character spacing.
- Scrollback buffer implementation.
- Mouse-wheel scrolling through terminal history.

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

### Source Files

| File | Responsibility |
|---|---|
| `main.cpp` | Application entry point and main window setup. |
| `TitleBar.hpp` | Custom title bar declaration. |
| `TitleBar.cpp` | Title bar layout, styling and window controls. |
| `TerminalWidget.hpp` | Terminal widget declaration and members. |
| `TerminalWidget.cpp` | Shell management, PTY communication, keyboard input and resizing. |
| `TerminalWidgetRendering.cpp` | Terminal rendering, colours, scrollback callbacks and mouse-wheel scrolling. |

## Technologies

- **Language:** C++20
- **GUI Framework:** Qt 6 Widgets
- **Terminal Emulation:** libvterm
- **Build System:** CMake
- **Build Generator:** Ninja
- **Platform:** Linux

## Requirements

- Linux
- C++20 compiler
- CMake
- Ninja
- Qt 6 Widgets
- libvterm
- pkgconf
- util library

### Arch Linux Dependencies

```bash
sudo pacman -S base-devel cmake ninja qt6-base libvterm pkgconf
```

## Building and Running

Clone the repository:

```bash
git clone https://github.com/Shivanshtiwari1234/QermX.git
cd QermX
```

Run QermX:

```bash
./run
```

The `run` script:

1. Configures the project using CMake.
2. Builds the executable using Ninja.
3. Launches QermX.

## Planned Features

- Reliable scrollback and terminal history.
- Text selection and copying.
- Clipboard paste.
- Cursor blinking and cursor styles.
- Mouse reporting.
- Terminal tabs.
- Keyboard shortcuts.
- Customizable fonts and themes.
- Native window resizing for the frameless window.
- Performance improvements.

## License

QermX is licensed under the GNU General Public License
version 3 or (at your option) any later version.

See [LICENSE](LICENSE) for details.