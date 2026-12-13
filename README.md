# ioeditor

> A lightweight, terminal-based text editor with syntax highlighting — built from scratch in C.

**ioeditor** (Igor's Own Editor) is a minimalist text editor for the terminal, powered by `ncurses`. It focuses on simplicity, speed, and a small footprint while offering configurable syntax highlighting for C-family languages.

![Version](https://img.shields.io/badge/version-0.2.6-blue)
![Language](https://img.shields.io/badge/language-C-grey)
![License](https://img.shields.io/badge/license-open--source-green)

---

## Screenshots

### Syntax Highlighting & Status Bar

![Syntax highlighting in ioeditor](docs/screenshots/editor-syntax.png)

### Multi-Line Selection Mode (`Ctrl+U`)

![Multi-line selection mode in ioeditor](docs/screenshots/select-mode.png)

### Exit & Save Prompt (`Ctrl+Q`)

![Exit and save prompt in ioeditor](docs/screenshots/save-prompt.png)

## Features

- **Terminal UI** — runs entirely in your terminal via `ncurses`
- **Syntax highlighting** — keyword, function, string, operator, and number coloring
- **Customizable color schemes** — define your own via `.ioc` config files
- **Lightweight** — minimal dependencies, fast startup
- **Modular architecture** — clean separation between file I/O, GUI, and syntax engine

## Prerequisites

- GCC (or any C99-compatible compiler)
- GNU Make
- [ncurses](https://invisible-island.net/ncurses/) development library

On Debian/Ubuntu:

```sh
sudo apt install build-essential libncurses-dev
```

On Fedora:

```sh
sudo dnf install gcc make ncurses-devel
```

On Arch Linux:

```sh
sudo pacman -S base-devel ncurses
```

## Building

```sh
git clone https://github.com/<your-username>/ioeditor.git
cd ioeditor
make
```

The compiled binary will be placed in `bin/main.out`.

## Installation

### From Pre-Compiled Releases

Download the latest release assets from the [GitHub Releases](https://github.com/igorbispo99/ioeditor/releases) page:

- **Debian / Ubuntu (`.deb`)**:
  ```sh
  sudo dpkg -i ioeditor_0.2.6_amd64.deb
  ```
- **macOS (Universal `arm64` + `x86_64`)**:
  ```sh
  tar -xzf ioeditor-v0.2.6-macos-universal.tar.gz
  sudo mv ioeditor-v0.2.6-macos-universal/ioe /usr/local/bin/ioe
  ```

### From Source

```sh
sudo make install
```

This installs the editor as `ioe` in `/usr/local/bin` (compatible with both macOS SIP and Linux/BSD FHS). You can also customize the prefix for a rootless install:

```sh
make install PREFIX="$HOME/.local"
```

To remove it:

```sh
sudo make uninstall
```

## Usage

```sh
ioe <filename>
```

Or, if running from the build directory:

```sh
./bin/main.out <filename>
```

## Configuration

On first run, ioeditor creates a default color configuration at `~/.ioeditor/default_color.ioc`. The format is straightforward:

```
YELLOW:;#include int char enum void double float struct bool return true false if else NULL switch case for while
GREEN:function
WHITE:quotes
RED:operator
BLACK:background
MAGENTA:numbers
```

Each line maps a color to a category. `WORDS` entries are space-separated keywords. Special categories (`function`, `quotes`, `operator`, `background`, `numbers`) control their respective highlight groups.

## Project Structure

```
ioeditor/
├── Makefile
├── README.md
├── example.c               # Sample file for testing
├── bin/                     # Compiled output
├── docs/
│   └── screenshots/         # README screenshots
├── include/                 # Header files
│   ├── bot_bar.h            # Status bar component
│   ├── default_config.h     # Built-in default color scheme
│   ├── file_manager.h       # File I/O and text buffer (linked list)
│   ├── gui.h                # Main editor UI and input handling
│   ├── syntax_engine.h      # Syntax highlighting engine
│   └── ui.h                 # Unified header
├── src/                     # Source files
│   ├── main.c               # Entry point
│   ├── bot_bar.c            # Status bar implementation
│   ├── file_manager.c       # File I/O implementation
│   ├── gui.c                # GUI implementation
│   ├── syntax_engine.c      # Syntax engine implementation
│   └── config/
│       └── default_color.ioc  # Default color config template
└── tests/                   # Unit and PTY integration tests
    ├── test_ioeditor.c      # C unit tests
    └── test_pty.py          # Interactive PTY tests
```

## Contributing

Contributions are welcome! Whether it's bug fixes, new features, or documentation improvements — feel free to open an issue or submit a pull request.

1. Fork the repository
2. Create your feature branch: `git checkout -b feature/my-feature`
3. Commit your changes: `git commit -m 'Add my feature'`
4. Push to the branch: `git push origin feature/my-feature`
5. Open a Pull Request

Please keep changes focused and ensure `make` completes without warnings.

## Roadmap

- [ ] Search and replace
- [ ] Multiple file buffers / tabs
- [ ] Line numbers
- [ ] Undo / redo support
- [ ] Extended language support beyond C
- [ ] Mouse support

## License

This project is open source. See the [LICENSE](LICENSE) file for details.

---

<sub>Made with care and `ncurses`.</sub>
