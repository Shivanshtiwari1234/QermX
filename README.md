# QermX

**QermX** (pronounced *qua-rm-ex*) is a lightweight Linux terminal emulator built with **C++20 and Qt 6**.

It aims to provide a fast, simple, customizable and reliable terminal experience, primarily for Linux desktops, especially LXQt.

## Technologies

- C++20
- Qt 6 Widgets
- CMake
- Ninja
- clangd
- Linux PTY (planned)
- libvterm (planned)

## Current Features

- Basic Qt application window.
- Custom terminal widget.
- Dark terminal background.
- Monospace text rendering.
- Blinking text cursor.
- Cursor alignment with terminal text.
- Basic keyboard input.
- Basic prompt display.
- CMake and Ninja build system.

## Planned Features

- Linux PTY integration.
- Shell execution.
- ANSI escape sequence support.
- Terminal text rendering and scrolling.
- Multiple tabs.
- Copy and paste.
- Scrollback buffer.
- Customizable fonts and color schemes.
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
    clang
```

## Building

Clone the repository:

```bash
git clone https://github.com/Shivanshtiwari1234/QermX.git
cd QermX
```

Configure:

```bash
cmake -S . -B build -G Ninja
```

Build:

```bash
cmake --build build
```

Run:

```bash
./build/qermx
```

## Project Structure

```text
QermX/
├── CMakeLists.txt
├── README.md
├── .gitignore
└── src/
    ├── main.cpp
    ├── TerminalWidget.hpp
    └── TerminalWidget.cpp
```

## License

License to be decided.