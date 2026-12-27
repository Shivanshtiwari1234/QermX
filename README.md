# QermX

QermX (pronounced **qua-rm-ex**) is an open-source Linux terminal emulator built with C++20 and Qt 6.

The project aims to provide a lightweight, modern terminal emulator with native Linux integration.

## Features

### Implemented
- Qt 6-based graphical interface.
- Custom terminal widget.
- Linux PTY integration using `forkpty()`.
- Launches the user's default shell through `$SHELL`.
- Interactive shell command execution.
- Asynchronous terminal output using `QSocketNotifier`.
- Terminal emulation powered by **libvterm**.
- UTF-8 character support.
- ANSI terminal colours.
- Terminal cursor positioning and screen updates.
- Keyboard input through libvterm.
- Support for common special keys, including arrows, Home, End, Page Up, and Page Down.
- Terminal resizing with PTY window-size updates.
- Monospaced font rendering with corrected character spacing.
- CMake and Ninja build system.
- Simple `./run` build-and-launch script.

## Technologies

- **Language:** C++20
- **GUI:** Qt 6 Widgets
- **Terminal emulation:** libvterm
- **PTY:** Linux `forkpty()`
- **Build system:** CMake
- **Build tool:** Ninja

## Dependencies

On Arch Linux:

```bash
sudo pacman -S base-devel cmake ninja qt6-base libvterm pkgconf
```

## Build and Run

Clone the repository:

```bash
git clone https://github.com/Shivanshtiwari1234/QermX.git
cd QermX
```

Run QermX:

```bash
./run
```

The `run` script configures the CMake project, builds the executable, and launches QermX.

## Project Structure

```text
QermX/
├── CMakeLists.txt
├── README.md
├── .gitignore
├── run
└── src/
    ├── main.cpp
    ├── TerminalWidget.hpp
    └── TerminalWidget.cpp
```

## Planned Features

- Terminal scrollback and scrolling.
- Text selection and copying.
- Paste support.
- Cursor blinking and additional cursor styles.
- Mouse reporting.
- Tabs and multiple terminal sessions.
- Customizable fonts and themes.
- Keyboard shortcuts.
- Further performance and rendering improvements.

## License

License: To be decided.