# QermX

**QermX** (pronounced *qua-rm-ex*) is a lightweight Linux terminal emulator built with **C++20 and Qt 6**.

It aims to provide a fast, simple, customizable and reliable terminal experience, primarily for Linux desktops, especially LXQt.

## Technologies

- C++20
- Qt 6 Widgets
- CMake
- Ninja
- clangd
- libvterm
- Linux PTY (`forkpty`)

## Current Features

- Basic Qt application window.
- Custom terminal widget.
- Dark terminal background.
- Monospace text rendering.
- Blinking cursor.
- Basic keyboard input.
- Linux PTY integration.
- Shell process launching using `$SHELL`.
- Asynchronous PTY output using `QSocketNotifier`.
- Keyboard input forwarding to the shell.
- Basic arrow-key, Enter, Tab and Ctrl-key handling.
- Automated build-and-run script (`./run`).

## Planned Features

- Complete VT terminal emulation using libvterm.
- ANSI escape sequence support.
- Terminal colours and styling.
- Cursor movement and screen clearing.
- Terminal resizing.
- Scrollback buffer.
- Copy and paste.
- Multiple tabs.
- Customizable fonts and colour schemes.
- Keyboard shortcuts.
- LXQt desktop integration.

## Dependencies

On Arch Linux:

```bash
sudo pacman -S --needed \
    base-devel \
    cmake \
    ninja \
    qt6-base \
    libvterm \
    pkgconf \
    clang
```

## Building

Clone the repository:

```bash
git clone https://github.com/Shivanshtiwari1234/QermX.git
cd QermX
```

Build and launch:

```bash
./run
```

Alternatively, build manually:

```bash
cmake -S . -B build -G Ninja
cmake --build build
./build/qermx
```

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

## License

License to be decided.