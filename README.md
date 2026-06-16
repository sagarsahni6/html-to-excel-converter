<div align="center">

# ⚡ html2xlsx

### *Effortlessly convert massive HTML files into beautifully formatted Excel spreadsheets.*

<br/>

A **production-grade, cross-platform C++ desktop application** that converts HTML files (up to **500 MB+**) into styled Excel (`.xlsx`) files — powered by a SAX streaming parser that never loads the entire file into memory.

<br/>

[![Platform](https://img.shields.io/badge/Platform-Windows%20%7C%20Linux%20%7C%20macOS-0078D4?style=for-the-badge&logo=windows&logoColor=white)](https://github.com)
[![C++17](https://img.shields.io/badge/C++-17-00599C?style=for-the-badge&logo=cplusplus&logoColor=white)](https://isocpp.org/)
[![Qt 6](https://img.shields.io/badge/Qt-6-41CD52?style=for-the-badge&logo=qt&logoColor=white)](https://www.qt.io/)
[![License](https://img.shields.io/badge/License-MIT-A8A4FF?style=for-the-badge)](LICENSE)
[![Build](https://img.shields.io/badge/Build-CMake_3.20+-064F8C?style=for-the-badge&logo=cmake&logoColor=white)](https://cmake.org/)

<br/>

---

</div>

<br/>

## 🎯 Why html2xlsx?

Converting large HTML reports, exported database tables, or web-scraped data into Excel shouldn't crash your machine or require a scripting language. **html2xlsx** does it natively in C++ with a polished desktop GUI — no Python, no Node, no bloated runtimes.

<table>
<tr>
<td width="50%" valign="top">

### 🧠 **Smart & Fast**
- SAX streaming parser — **zero full-file RAM load**
- Handles **500 MB+ HTML** without breaking a sweat
- Automatic number, date & currency detection
- Multi-table extraction from a single HTML file

</td>
<td width="50%" valign="top">

### 🎨 **Beautiful & Professional**
- "Stitch Dark Premium" theme with custom title bar
- Animated drag & drop with visual feedback
- Live progress bar with elapsed time
- Colour-coded real-time log output

</td>
</tr>
</table>

<br/>

## ✨ Feature Highlights

| Category | Features |
|:---------|:---------|
| 📊 **Excel Output** | Alternating row colours · Auto-sized columns · Freeze panes · Auto-filter · Multi-sheet splitting |
| 🔢 **Type Detection** | Numbers · Dates · Currencies · Percentages — all auto-converted to native Excel types |
| 📋 **Drag & Drop** | Drop HTML files anywhere in the window with animated visual feedback |
| 📈 **Live Progress** | Custom animated progress bar tracking parse & write phases with elapsed time |
| 📝 **Real-time Log** | Colour-coded `INFO` / `WARN` / `ERROR` log messages during conversion |
| 👁️ **Data Preview** | `QTableView` preview of parsed tables before committing to Excel |
| ⚙️ **Configurable** | Row limits · Encoding override · Sheet splitting · Nested table handling (skip / flatten / separate) |
| ❌ **Cancellation** | Graceful mid-conversion cancel with partial output cleanup |
| 💾 **Persistence** | Settings saved via `QSettings` — remembered across sessions |
| 🖥️ **Custom Window** | Frameless window with DWM shadow (Windows), custom minimize / maximize / close |

<br/>

## 🏗️ Architecture

```
┌─────────────────────────────────────────────────────────────────┐
│                        MainWindow (Qt 6)                        │
│  ┌───────────┐  ┌──────────────────────────┐  ┌──────────────┐  │
│  │ Settings   │  │     Main Area            │  │  Preview     │  │
│  │ Panel      │  │  ┌─────────────────────┐ │  │  Widget      │  │
│  │            │  │  │    Drop Zone        │ │  │  (QTableView)│  │
│  │ • Max rows │  │  │   (Drag & Drop)     │ │  │              │  │
│  │ • Encoding │  │  ├─────────────────────┤ │  │  Tab per     │  │
│  │ • Sheet    │  │  │  Progress Panel     │ │  │  discovered  │  │
│  │   splitting│  │  │  (Animated bar)     │ │  │  table       │  │
│  │ • Nested   │  │  ├─────────────────────┤ │  │              │  │
│  │   tables   │  │  │    Live Log         │ │  │              │  │
│  │ • Freeze   │  │  │  (Colour-coded)     │ │  │              │  │
│  │ • Filter   │  │  └─────────────────────┘ │  │              │  │
│  ├───────────┤  └──────────────────────────┘  └──────────────┘  │
│  │ [Convert] │                                                   │
│  │ [Cancel]  │                  Status Bar                       │
│  │ [Open]    │                                                   │
│  └───────────┘                                                   │
└─────────────────────────────────────────────────────────────────┘

                    Conversion Pipeline
                    ═══════════════════

    ┌──────────┐    ┌────────────┐    ┌─────────────┐    ┌──────────┐
    │  HTML    │───▶│  Encoding  │───▶│    SAX      │───▶│  XLSX    │
    │  File    │    │  Detector  │    │  Parser     │    │  Writer  │
    └──────────┘    │            │    │  (libxml2)  │    │(xlsxwr.) │
                    │ BOM + ICU  │    │             │    │          │
                    │ charset    │    │ Stream rows │    │ Styled   │
                    │ detection  │    │ via signals │    │ output   │
                    └────────────┘    └─────────────┘    └──────────┘
                            ▲                                  │
                            │     ConversionJob (QRunnable)     │
                            └──────── Thread Pool ─────────────┘
```

<br/>

## 🔧 Tech Stack

| Layer | Technology | Purpose |
|:------|:-----------|:--------|
| **Language** | C++17 | Modern standard with structured bindings, `std::optional`, `constexpr` |
| **GUI Framework** | Qt 6 (Widgets + Concurrent) | Cross-platform UI, signals/slots, thread pool |
| **HTML Parser** | libxml2 (SAX mode) | Streaming parse — constant memory for any file size |
| **Excel Writer** | libxlsxwriter | Native `.xlsx` generation with styles, formulas, charts |
| **Encoding** | ICU (uc, i18n, data) | BOM detection + charset transcoding for any encoding |
| **Build System** | CMake 3.20+ | Cross-platform build configuration |
| **Package Manager** | vcpkg | Dependency resolution for all platforms |
| **Installer** | NSIS | Windows installer packaging |

<br/>

## 🚀 Getting Started

### Prerequisites

| Tool | Version | Notes |
|:-----|:--------|:------|
| **C++ Compiler** | C++17 capable | MSVC 2022, GCC 10+, Clang 12+ |
| **CMake** | 3.20+ | [Download](https://cmake.org/download/) |
| **vcpkg** | Latest | [Setup guide](https://vcpkg.io/en/getting-started) |
| **Qt 6** | 6.x | Installed via vcpkg or system package manager |

### Quick Build

<details>
<summary><b>🪟 Windows (Visual Studio 2022)</b></summary>

```powershell
# 1. Clone the repo
git clone https://github.com/YourUsername/html2xlsx.git
cd html2xlsx

# 2. Bootstrap vcpkg (if not already done)
git clone https://github.com/microsoft/vcpkg.git
cd vcpkg && .\bootstrap-vcpkg.bat && cd ..

# 3. Configure
cmake -B build -S . `
  -DCMAKE_TOOLCHAIN_FILE="vcpkg/scripts/buildsystems/vcpkg.cmake" `
  -DCMAKE_BUILD_TYPE=Release

# 4. Build
cmake --build build --config Release

# 5. Run
.\build\Release\html2xlsx.exe
```

</details>

<details>
<summary><b>🐧 Linux (GCC / Clang)</b></summary>

```bash
# 1. Clone the repo
git clone https://github.com/YourUsername/html2xlsx.git
cd html2xlsx

# 2. Bootstrap vcpkg (if not already done)
git clone https://github.com/microsoft/vcpkg.git
cd vcpkg && ./bootstrap-vcpkg.sh && cd ..

# 3. Configure
cmake -B build -S . \
  -DCMAKE_TOOLCHAIN_FILE=vcpkg/scripts/buildsystems/vcpkg.cmake \
  -DCMAKE_BUILD_TYPE=Release

# 4. Build
cmake --build build --config Release -j$(nproc)

# 5. Run
./build/html2xlsx
```

</details>

<details>
<summary><b>🍎 macOS (Xcode / Clang)</b></summary>

```bash
# 1. Clone the repo
git clone https://github.com/YourUsername/html2xlsx.git
cd html2xlsx

# 2. Bootstrap vcpkg (if not already done)
git clone https://github.com/microsoft/vcpkg.git
cd vcpkg && ./bootstrap-vcpkg.sh && cd ..

# 3. Configure
cmake -B build -S . \
  -DCMAKE_TOOLCHAIN_FILE=vcpkg/scripts/buildsystems/vcpkg.cmake \
  -DCMAKE_BUILD_TYPE=Release

# 4. Build
cmake --build build --config Release -j$(sysctl -n hw.ncpu)

# 5. Run
./build/html2xlsx
```

</details>

<br/>

### 🧪 Running Tests

```bash
# Configure with tests enabled
cmake -B build -S . \
  -DCMAKE_TOOLCHAIN_FILE=<vcpkg-root>/scripts/buildsystems/vcpkg.cmake \
  -DBUILD_TESTS=ON

# Build test targets
cmake --build build --config Release --target test_encoding test_parser test_writer test_conversion

# Run all tests
ctest --test-dir build -C Release --output-on-failure
```

| Test | Validates |
|:-----|:----------|
| `test_encoding` | BOM detection, charset transcoding, ICU integration |
| `test_parser` | SAX event handling, table extraction, nested tables |
| `test_writer` | `.xlsx` generation, styles, formatting, multi-sheet |
| `test_conversion` | End-to-end pipeline: HTML → parse → write → verify |

<br/>

### 📦 Windows Installer

```powershell
# Deploy Qt runtime DLLs
windeployqt6 --release build/Release/html2xlsx.exe --dir build/deploy

# Build NSIS installer
makensis packaging/windows/installer.nsi
```

> The installer is generated at `packaging/windows/html2xlsx-setup.exe`.

<br/>

## ⚙️ Configuration Reference

All settings are accessible from the sidebar panel and persisted automatically via `QSettings`.

| Setting | Default | Description |
|:--------|:--------|:------------|
| **Max Rows** | `1,000,000` | Maximum total rows to extract across all tables |
| **Per-Sheet Limit** | `500,000` | Auto-split to new sheets after this many rows |
| **Encoding** | `auto` | Override encoding (`auto` = BOM + ICU detection) |
| **Auto Header** | `✅ On` | First `<th>` row treated as column headers |
| **Type Detection** | `✅ On` | Auto-convert numbers, dates, currencies |
| **Auto Column Width** | `✅ On` | Auto-size columns to fit content |
| **Freeze Header** | `✅ On` | Freeze the header row in Excel |
| **Auto Filter** | `✅ On` | Add Excel auto-filter to header row |
| **Nested Tables** | `Skip` | `Skip` inner tables / `Flatten` into parent / `Separate` sheets |
| **Preview Rows** | configurable | Number of rows to show in the preview pane |

<br/>

## 📁 Project Structure

```
html2xlsx/
│
├── 📄 CMakeLists.txt                 # Build configuration & dependency resolution
├── 📄 vcpkg.json                     # Dependency manifest (Qt6, libxml2, libxlsxwriter, ICU)
├── 📄 LICENSE                        # MIT License
│
├── 📂 src/
│   ├── 📄 main.cpp                   # Application entry point, font loading, theme setup
│   │
│   ├── 📂 core/                      # ── Engine ──────────────────────────────────
│   │   ├── 📄 EncodingDetector.*     # BOM sniffing + ICU charset detection
│   │   ├── 📄 HtmlParser.*          # libxml2 SAX streaming parser (64 KB chunks)
│   │   ├── 📄 TableModel.h          # In-memory table data structure
│   │   ├── 📄 XlsxWriter.*          # libxlsxwriter wrapper with styling engine
│   │   └── 📄 ConversionJob.*       # QRunnable worker — orchestrates parse → write
│   │
│   ├── 📂 ui/                        # ── User Interface ──────────────────────────
│   │   ├── 📄 MainWindow.*          # Central window with frameless title bar
│   │   ├── 📄 DropZone.*            # Animated drag-and-drop target widget
│   │   ├── 📄 ProgressPanel.*       # Custom animated progress bar + elapsed time
│   │   ├── 📄 LiveLog.*             # Colour-coded scrolling log output
│   │   ├── 📄 SettingsPanel.*       # Sidebar configuration panel with persistence
│   │   ├── 📄 PreviewWidget.*       # QTableView preview (tab per table)
│   │   └── 📄 StyleSheet.h          # "Stitch Dark Premium" QSS theme (481 LOC)
│   │
│   └── 📂 utils/                     # ── Utilities ───────────────────────────────
│       ├── 📄 FileUtils.*            # Path helpers, temporary file management
│       └── 📄 Logger.*              # Thread-safe logger (mutex-guarded)
│
├── 📂 tests/                         # Qt Test unit tests
│   ├── 📄 test_encoding.cpp          # Encoding detection tests
│   ├── 📄 test_parser.cpp            # HTML parser tests
│   ├── 📄 test_writer.cpp            # XLSX writer tests
│   └── 📄 test_conversion.cpp        # End-to-end conversion tests
│
├── 📂 resources/                     # Bundled assets
│   ├── 📄 app.qrc                    # Qt resource collection
│   ├── 📂 fonts/                     # Inter, JetBrains Mono
│   └── 📂 icons/                     # Application icons
│
└── 📂 packaging/
    └── 📂 windows/
        └── 📄 installer.nsi          # NSIS installer script
```

<br/>

## 🎨 Design System

The UI uses the **"Stitch Dark Premium"** theme — a custom-designed QSS stylesheet with carefully chosen colour tokens:

| Token | Hex | Usage |
|:------|:----|:------|
| 🟣 **Primary** | `#6C63FF` | Convert button, focused inputs, active tabs |
| 🟣 **Primary Light** | `#A8A4FF` | Table headers, selected tab text |
| 🟪 **Secondary** | `#A88CFB` | Group box titles, accent highlights |
| 🟩 **Tertiary** | `#5BF083` | Success states, "Open Output" button |
| 🔴 **Error** | `#FF6E84` | Cancel button, error log messages |
| 🟡 **Warning** | `#F59E0B` | Warning log messages |
| ⬛ **Background** | `#0C0E14` | Main window background |
| 🔲 **Surface** | `#11131A` | Panels, text areas, inputs |
| ⬜ **Text** | `#E5E4ED` | Primary text colour |
| 🔘 **Text Dim** | `#AAAAB3` | Secondary / placeholder text |

**Typography:** Segoe UI / Inter (UI) · JetBrains Mono / Consolas (log & code)

<br/>

## 🛠️ How It Works

```
1. DROP     ─→  User drops an HTML file onto the DropZone widget
2. DETECT   ─→  EncodingDetector sniffs BOM + uses ICU to identify charset
3. STREAM   ─→  HtmlParser reads the file in 64 KB SAX chunks
4. EXTRACT  ─→  SAX callbacks extract <table>/<tr>/<td> into TableData structs
5. PREVIEW  ─→  PreviewWidget displays extracted tables in QTableView tabs
6. CONVERT  ─→  ConversionJob runs in QThreadPool, piping rows to XlsxWriter
7. STYLE    ─→  XlsxWriter applies alternating colours, freeze panes, filters
8. DONE     ─→  Output .xlsx ready — open directly from the app
```

<br/>

## 🤝 Contributing

Contributions are welcome! Here's how to get started:

1. **Fork** the repository
2. **Create** a feature branch: `git checkout -b feature/amazing-feature`
3. **Commit** your changes: `git commit -m 'Add amazing feature'`
4. **Push** to the branch: `git push origin feature/amazing-feature`
5. **Open** a Pull Request

### Development Guidelines

- Follow C++17 best practices
- Use Qt naming conventions (`camelCase` for methods, `m_` prefix for members)
- All new features should include unit tests
- Run the full test suite before submitting PRs

<br/>

## 📄 License

This project is licensed under the **MIT License** — see the [LICENSE](LICENSE) file for details.

```
Copyright (c) 2024 Sagar / Calclabz.com
```

<br/>

<div align="center">

---

**Built with ❤️ by [Sagar](https://calclabz.com)**

*Turning messy HTML into clean spreadsheets, one table at a time.*

<br/>

[⬆ Back to Top](#-html2xlsx)

</div>
