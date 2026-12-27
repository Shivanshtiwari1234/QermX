# QermX

**QermX** (pronounced *qua-rm-ex*) is a lightweight Linux terminal emulator built with **C++ and Qt 6**.

The goal is to create a fast, simple, customizable and reliable terminal emulator primarily designed for everyday use on Linux desktops, especially LXQt.

## Technologies

- **Language:** C++20
- **GUI:** Qt 6 Widgets
- **Build system:** CMake
- **Build tool:** Ninja
- **Terminal emulation:** libvterm (planned)

## Features

Currently:
- Basic Qt application window.
- Central widget placeholder.

Planned:
- Shell execution through Linux PTY.
- ANSI escape sequence support.
- Terminal text rendering.
- Multiple terminal tabs.
- Copy and paste.
- Scrollback.
- Customizable fonts and color schemes.
- Keyboard shortcuts.
- LXQt desktop integration.

## Building

### Dependencies

On Arch Linux:

```bash
sudo pacman -S --needed \
    base-devel \
    cmake \
    ninja \
    qt6-base \
    libvterm
```

### Compile

Clone the repository:

```bash
git clone https://github.com/Shivanshtiwari1234/QermX.git
cd QermX
```

Configure and build:

```bash
cmake -B build -G Ninja
cmake --build build
```

### Run

./build/qermx
```

## Project Structure

```text
QermX/
├── CMakeLists.txt
├── README.md
├── .gitignore
└── src/
    └── main.cpp
```

## License

License to be decided.