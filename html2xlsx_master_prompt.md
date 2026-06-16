# ╔══════════════════════════════════════════════════════════════════════════════╗
# ║     MASTER PROMPT — Advanced C++ HTML → Excel Converter (Desktop App)      ║
# ║     Author: Sagar | Calclabz.com                                           ║
# ╚══════════════════════════════════════════════════════════════════════════════╝

---

## 🎯 PROJECT OVERVIEW

Build a **production-grade, cross-platform C++ desktop application** that converts
HTML files (up to 500 MB+) into formatted Excel (.xlsx) files with a professional
dark-themed GUI. This is the advanced C++ successor to a Python/Tkinter prototype.

The application must be **fully self-contained** — a single distributable binary
(or installer) with zero runtime dependencies for the end user.

---

## 🏗️ TECH STACK (MANDATORY)

| Layer            | Technology                                      | Reason                                   |
|------------------|-------------------------------------------------|------------------------------------------|
| Language         | C++17 or C++20                                 | Performance, memory control              |
| GUI Framework    | Qt 6.x (Widgets)                               | Cross-platform, professional, themeable  |
| HTML Parser      | libxml2 (SAX parser)                           | Streaming, handles 500 MB+ files         |
| Excel Writer     | libxlsxwriter                                  | Native .xlsx, no COM/interop needed      |
| Build System     | CMake 3.20+                                    | Cross-platform, vcpkg integration        |
| Package Manager  | vcpkg                                          | Reproducible dependency management       |
| Threading        | Qt's QThread + std::thread                     | Non-blocking UI during conversion        |
| Encoding         | ICU or iconv                                   | Auto-detect & convert HTML encoding      |

**Do NOT use:**
- MFC, WinAPI (must remain cross-platform)
- Electron, CEF, or any web engine
- Python or scripting runtimes
- COM automation for Excel

---

## 📐 ARCHITECTURE

```
html2xlsx/
├── CMakeLists.txt
├── vcpkg.json
├── src/
│   ├── main.cpp                  # Entry point, QApplication init
│   ├── core/
│   │   ├── HtmlParser.h/.cpp     # libxml2 SAX streaming parser
│   │   ├── TableModel.h/.cpp     # In-memory table representation
│   │   ├── XlsxWriter.h/.cpp     # libxlsxwriter wrapper
│   │   ├── EncodingDetector.h/.cpp # BOM + charset meta detection
│   │   └── ConversionJob.h/.cpp  # QRunnable worker
│   ├── ui/
│   │   ├── MainWindow.h/.cpp     # Central QMainWindow
│   │   ├── DropZone.h/.cpp       # Drag-and-drop file target widget
│   │   ├── SettingsPanel.h/.cpp  # Options sidebar
│   │   ├── ProgressPanel.h/.cpp  # Animated progress + live log
│   │   ├── PreviewWidget.h/.cpp  # QTableView data preview
│   │   └── StyleSheet.h          # Dark theme QSS string constants
│   └── utils/
│       ├── FileUtils.h/.cpp
│       └── Logger.h/.cpp
├── resources/
│   ├── icons/                    # SVG icons for toolbar
│   ├── fonts/                    # Bundled Inter/JetBrains Mono
│   └── app.qrc
└── tests/
    ├── test_parser.cpp
    └── test_writer.cpp
```

---

## 🎨 UI / UX SPECIFICATION

### Design System — "Lab Precision Dark"

```
Background         #0F1117   (deepest surface)
Surface            #1A1D2E   (cards, panels)
Surface-2          #252840   (inputs, hover states)
Accent             #6C63FF   (primary CTA, progress bar)
Accent-2           #A78BFA   (secondary labels, icons)
Success            #22C55E
Warning            #F59E0B
Error              #EF4444
Text               #E2E8F0
Text-Dim           #64748B
Border             #2D3148
Font (UI)          "Inter" (bundled), fallback "Segoe UI"
Font (log/mono)    "JetBrains Mono" (bundled), fallback "Consolas"
```

### Layout — Three-Column

```
┌─────────────────────────────────────────────────────────────┐
│  ⚡ HTML → Excel Converter              [minimize][maximize] │  ← TitleBar (custom, frameless)
├────────────┬───────────────────────────┬────────────────────┤
│            │                           │                    │
│  SIDEBAR   │     MAIN AREA             │   PREVIEW PANE     │
│  (240 px)  │                           │   (collapsible)    │
│            │  ┌─ DROP ZONE ──────────┐ │                    │
│  Input     │  │                      │ │  QTableView        │
│  Output    │  │  Drag & Drop         │ │  showing first     │
│  Options   │  │  HTML file here      │ │  1000 rows of      │
│            │  │  or Browse           │ │  parsed table      │
│  Max rows  │  └──────────────────────┘ │                    │
│  Encoding  │                           │  [refresh preview] │
│  Per-sheet │  ┌─ PROGRESS ───────────┐ │                    │
│  row limit │  │  [████████░░░] 73%   │ │                    │
│            │  │  ⏱ 00:12 elapsed     │ │                    │
│  [Convert] │  │                      │ │                    │
│  [Cancel]  │  │  Log output…         │ │                    │
│  [Open]    │  └──────────────────────┘ │                    │
│            │                           │                    │
└────────────┴───────────────────────────┴────────────────────┘
│  Status bar: Tables found: 3 | Rows: 120,453 | Size: 247 MB  │
└─────────────────────────────────────────────────────────────┘
```

### Custom Title Bar
- Frameless window (`Qt::FramelessWindowHint`)
- Custom drag region, min/max/close buttons
- Accent underline (2 px `#6C63FF`)

### Animated Progress Bar
- Custom-painted `QWidget`, not `QProgressBar`
- Smooth lerp animation (60 fps)
- Color transitions: accent → success at 100%
- Indeterminate shimmer during HTML parsing phase

### Drag & Drop Zone
- Accepts `.html`, `.htm` via `QDropEvent`
- Animated border pulse on hover
- File size badge shown after drop

### Live Log
- `QPlainTextEdit` (read-only) with custom syntax highlighting
- Colour-coded lines: green=ok, yellow=warn, red=error, dim=meta
- Auto-scroll with "pause scroll" button
- Max 10,000 lines (ring buffer)

---

## ⚙️ CORE ENGINE SPECIFICATION

### 1. HTML Parser (libxml2 SAX)

```cpp
// HtmlParser.h
class HtmlParser : public QObject {
    Q_OBJECT
public:
    struct Options {
        size_t  maxRows        = 1'000'000;
        size_t  chunkSize      = 64 * 1024;   // 64 KB read buffer
        bool    headerRowAuto  = true;
        QString encoding       = "auto";       // auto-detect
    };

    explicit HtmlParser(const Options& opts, QObject* parent = nullptr);
    void parseFile(const QString& path);
    void cancel();

signals:
    void tableFound(int tableIndex, int estimatedRows);
    void rowParsed(int tableIndex, const QStringList& cells);
    void parsingComplete(int totalTables, long long totalRows);
    void progress(int percent);
    void logMessage(const QString& msg, const QString& level);
    void errorOccurred(const QString& msg);

private:
    // SAX callbacks (static, bridge to instance)
    static void saxStartElement(void* ctx, const xmlChar* name, const xmlChar** attrs);
    static void saxEndElement(void* ctx, const xmlChar* name);
    static void saxCharacters(void* ctx, const xmlChar* ch, int len);

    struct ParseState {
        bool   inTable = false;
        bool   inRow   = false;
        bool   inCell  = false;
        bool   inTH    = false;
        int    depth   = 0;
        QString cellBuffer;
        QStringList currentRow;
        int    tableIdx   = -1;
        bool   headerDone = false;
        QStringList headers;
        long long rowCount = 0;
    } m_state;

    Options   m_opts;
    bool      m_cancelled = false;
    QFile     m_file;
};
```

**Critical requirements:**
- Use `htmlCreatePushParserCtxt` + `htmlParseChunk` for true streaming
- Never load the entire file into RAM — read `chunkSize` bytes at a time
- Handle malformed HTML with `XML_PARSE_RECOVER` flag
- Emit `progress` signal every 1% of file bytes consumed
- Support nested tables (track depth, skip inner tables or parse separately)

### 2. Table Model

```cpp
// TableModel.h
struct TableData {
    QStringList        headers;
    QVector<QStringList> rows;
    int                tableIndex;
    QString            sheetName;
    long long          estimatedTotalRows;

    // Streaming — rows are appended live
    void appendRow(const QStringList& row) { rows.append(row); }
    bool isFull(size_t limit) const { return (size_t)rows.size() >= limit; }
};
```

**Memory strategy for 500 MB files:**
- Process one table at a time
- After writing a table to XLSX, clear `TableData::rows` from memory
- Use `QVector` with `reserve()` pre-allocation when row count is estimated
- Split tables exceeding `perSheetRowLimit` into `Table_N_Part_M` sheets

### 3. Excel Writer (libxlsxwriter)

```cpp
// XlsxWriter.h
class XlsxWriter : public QObject {
    Q_OBJECT
public:
    struct Style {
        // Header row
        lxw_format* headerFmt   = nullptr;   // Bold, white on #6C63FF, center
        lxw_format* headerFmtR  = nullptr;   // Numeric headers right-aligned
        // Data rows
        lxw_format* evenRowFmt  = nullptr;   // #1E2033 background
        lxw_format* oddRowFmt   = nullptr;   // #14172B background
        lxw_format* numFmt      = nullptr;   // Right-aligned numerics
        lxw_format* dateFmt     = nullptr;   // ISO date format
        // Title
        lxw_format* titleFmt    = nullptr;   // Bold, accent colour, larger
    };

    bool open(const QString& path);
    bool writeTable(const TableData& table);
    bool close();

signals:
    void progress(int percent);
    void logMessage(const QString& msg, const QString& level);

private:
    void  _createFormats();
    bool  _isNumeric(const QString& val) const;
    bool  _isDate(const QString& val) const;
    float _inferColumnWidth(const TableData& t, int col, int sampleRows = 200) const;

    lxw_workbook*  m_wb = nullptr;
    Style          m_style;
    int            m_sheetCount = 0;
};
```

**Excel output quality requirements:**
- Title row (row 1): merged across all columns, table name + dimensions
- Header row (row 2): styled with accent colour background, bold white text
- Data rows: alternating row colours, auto-detect numeric/date types
- Column widths: auto-sized from sample of first 200 rows (max 60 chars)
- All sheets get a freeze pane at row 3 (so header stays visible on scroll)
- Numeric cells must be written as `worksheet_write_number`, not strings
- Add worksheet-level filter (`worksheet_autofilter`) on header row

### 4. Encoding Detector

```cpp
class EncodingDetector {
public:
    static QString detect(const QString& filePath);
    // Strategy:
    // 1. Check BOM (UTF-8, UTF-16 LE/BE, UTF-32)
    // 2. Parse <meta charset="..."> or <meta http-equiv="Content-Type">
    //    within first 4 KB
    // 3. Fallback: try UTF-8 decode → if fails → Latin-1
    // Returns IANA encoding name usable with QTextCodec
};
```

### 5. Conversion Job (QRunnable)

```cpp
class ConversionJob : public QObject, public QRunnable {
    Q_OBJECT
public:
    struct Config {
        QString  inputPath;
        QString  outputPath;
        size_t   maxRows         = 1'000'000;
        size_t   perSheetLimit   = 500'000;
        QString  encoding        = "auto";
        bool     autoHeader      = true;
        bool     typeDetection   = true;
        bool     autoColWidth    = true;
        bool     freezeHeader    = true;
        bool     addFilter       = true;
    };

    explicit ConversionJob(const Config& cfg, QObject* parent = nullptr);
    void run() override;
    void cancel();

signals:
    void progress(int pct);
    void statusMessage(const QString& msg, const QString& level);
    void tableDiscovered(int idx, int estRows);
    void done(int tables, long long rows, const QString& outPath, double elapsedSec);
    void failed(const QString& reason);

private:
    Config m_cfg;
    bool   m_cancelled = false;
    HtmlParser* m_parser = nullptr;
    XlsxWriter* m_writer = nullptr;
};
```

---

## 🖥️ SETTINGS PANEL OPTIONS

| Setting                  | Type          | Default       | Description                                  |
|--------------------------|---------------|---------------|----------------------------------------------|
| Max rows to import       | SpinBox       | 1,000,000     | Hard row cap across all tables               |
| Per-sheet row limit      | SpinBox       | 500,000       | Split tables into parts above this           |
| Encoding                 | ComboBox      | Auto-detect   | UTF-8, UTF-16, CP1252, Latin-1, custom       |
| Auto-detect header row   | CheckBox      | ✓             | Treat first `<tr>` with `<th>` as header     |
| Type detection           | CheckBox      | ✓             | Auto-cast numerics and dates                 |
| Auto column width        | CheckBox      | ✓             | Sample-based column sizing                   |
| Freeze header row        | CheckBox      | ✓             | Excel freeze pane on row 2                   |
| Add autofilter           | CheckBox      | ✓             | Excel dropdown filters on header             |
| Parse nested tables      | ComboBox      | Skip inner    | Skip / Flatten / Separate sheets             |
| Preview rows             | SpinBox       | 1,000         | Rows shown in preview pane                   |
| Theme                    | ComboBox      | Dark          | Dark / Light / System                        |

---

## 📊 PREVIEW PANE

- `QTableView` with custom `QAbstractTableModel` backed by `TableData`
- Lazy rendering — only render visible rows
- Colour scheme matches main dark theme
- Tab selector at top if multiple tables detected
- "Refresh Preview" re-runs a lightweight preview-only parse (first N rows)
- Column resize handles, sort on header click

---

## 🔒 ERROR HANDLING REQUIREMENTS

Every layer must handle errors **without crashing**:

| Error                        | Behaviour                                                         |
|------------------------------|-------------------------------------------------------------------|
| File not found               | Red banner in UI, log message, no crash                           |
| Malformed HTML               | Continue with `XML_PARSE_RECOVER`, log warning per table          |
| No tables found              | Info dialog + log, reset UI to idle                               |
| Out of memory                | Catch `std::bad_alloc`, log + cancel, show user-friendly message  |
| Disk full on write           | Detect `lxw_error`, log + show path + free-space suggestion       |
| Encoding detection failure   | Fall back to Latin-1, log warning                                 |
| Cancel mid-write             | Delete partial `.xlsx` file, log "Cancelled — output removed"     |

---

## ⚡ PERFORMANCE REQUIREMENTS

| Metric                     | Target                                    |
|----------------------------|-------------------------------------------|
| 250 MB HTML → XLSX         | < 90 seconds on modern CPU (i5/Ryzen 5)  |
| RAM usage (250 MB input)   | < 512 MB peak                            |
| RAM usage (500 MB input)   | < 1 GB peak                              |
| UI responsiveness          | UI thread never blocked > 16 ms          |
| Progress update frequency  | Every 1% or every 2 seconds, whichever first |
| Log append                 | Ring buffer, never > 10,000 lines        |

---

## 🧵 THREADING MODEL

```
Main Thread (Qt Event Loop)
  └─ QThreadPool
       └─ ConversionJob::run()
            ├─ HtmlParser (SAX, streaming)
            │    └─ signals → [Qt::QueuedConnection] → MainWindow slots
            └─ XlsxWriter
                 └─ signals → [Qt::QueuedConnection] → MainWindow slots
```

- **No direct UI access from worker thread** — all updates via `Qt::QueuedConnection` signals
- `ConversionJob::cancel()` sets atomic bool, checked in SAX read loop
- `QThreadPool::globalInstance()->setMaxThreadCount(1)` — one conversion at a time

---

## 📦 BUILD & PACKAGE

### vcpkg.json
```json
{
  "name": "html2xlsx",
  "version": "1.0.0",
  "dependencies": [
    "qt6-base",
    "libxml2",
    "libxlsxwriter",
    "icu"
  ]
}
```

### CMakeLists.txt (skeleton)
```cmake
cmake_minimum_required(VERSION 3.20)
project(html2xlsx VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Concurrent)
find_package(LibXml2 REQUIRED)
find_package(unofficial-libxlsxwriter CONFIG REQUIRED)
find_package(ICU COMPONENTS uc i18n REQUIRED)

# ... sources, link libraries, install rules
```

### Windows Release Package
- Static-link Qt6 (or use `windeployqt6`)
- NSIS or WiX installer
- Single-EXE option via static Qt build

### Linux Release
- AppImage via `linuxdeploy`

### macOS Release
- `.dmg` via `macdeployqt6`

---

## 🧪 TESTING REQUIREMENTS

Write unit tests using **Qt Test** framework:

| Test                           | Checks                                                  |
|--------------------------------|---------------------------------------------------------|
| `test_encoding_detect`         | BOM detection, charset meta parse                       |
| `test_sax_parser_simple`       | 2-table HTML → correct row/col counts                  |
| `test_sax_parser_malformed`    | Unclosed tags, recovers gracefully                      |
| `test_sax_parser_large`        | Synthetic 200 MB HTML, memory stays < 512 MB           |
| `test_sax_parser_nested`       | Nested `<table>` skipped/separated per option          |
| `test_xlsx_write_numeric`      | Numbers written as `lxw_number`, not strings           |
| `test_xlsx_write_date`         | ISO dates detected and formatted                        |
| `test_xlsx_sheet_split`        | 600K-row table → 2 sheets of ≤500K                    |
| `test_cancel_mid_conversion`   | Output file deleted after cancel                       |
| `test_full_roundtrip`          | HTML → XLSX → re-read with openpyxl → assert row count |

---

## 📝 CODE STYLE & CONVENTIONS

- **Naming**: PascalCase for classes, camelCase for methods, `m_` prefix for members
- **Headers**: Always use `#pragma once`
- **Memory**: Prefer RAII — no raw `new`/`delete` (use `std::unique_ptr`, Qt parent chains)
- **Qt**: Use `Q_DISABLE_COPY` on non-copyable QObjects
- **Error codes**: `libxlsxwriter` returns `lxw_error` — always check, never ignore
- **Logging**: All log calls go through `Logger::instance()` which emits signal to UI
- **Comments**: Document all SAX callbacks with SAX event diagram
- **No warnings**: Build with `-Wall -Wextra -Wpedantic` at zero warnings

---

## 🚀 IMPLEMENTATION ORDER (SPRINTS)

### Sprint 1 — Foundation
1. CMake + vcpkg setup, Hello World Qt window
2. `EncodingDetector` implementation + tests
3. Basic `HtmlParser` (SAX skeleton, simple tables)
4. `XlsxWriter` basic (data + header row)

### Sprint 2 — Core Engine
5. Streaming chunked file read in SAX parser
6. `ConversionJob` QRunnable + signal wiring
7. Memory management for 250 MB+ files
8. Row limit enforcement + sheet splitting

### Sprint 3 — GUI
9. `MainWindow` layout (three-column)
10. Custom title bar, dark QSS theme
11. `DropZone` widget with animation
12. `ProgressPanel` with custom progress bar
13. Live log with syntax highlighting

### Sprint 4 — Advanced Features
14. `SettingsPanel` with all options
15. `PreviewWidget` with lazy `QTableView`
16. Type detection (numeric + date)
17. Encoding auto-detect UI integration
18. Nested table handling

### Sprint 5 — Polish & Release
19. AppImage / NSIS installer scripts
20. Full test suite (Qt Test)
21. Performance profiling + memory leak audit (Valgrind / Dr. Memory)
22. README, user documentation

---

## 📋 DELIVERABLES CHECKLIST

- [ ] Working CMake build on Windows + Linux
- [ ] Single-binary distributable
- [ ] All 10 unit tests passing
- [ ] Handles 250 MB HTML file with < 512 MB RAM
- [ ] UI never freezes during conversion
- [ ] Cancel cleans up partial output
- [ ] Dark theme fully applied (no system widget bleed)
- [ ] Column widths auto-sized in output XLSX
- [ ] Numerics and dates correctly typed (not plain strings)
- [ ] Settings persisted via `QSettings` across sessions

---

## 💡 AI AGENT INSTRUCTIONS

When implementing this project:

1. **Always start a new file** by stating which sprint and which module you are building.
2. **Never generate placeholder stubs** — every method must be fully implemented.
3. **Test after each class** using the matching test from the test suite.
4. **Memory-first thinking** — before writing any data-accumulation code, state the
   worst-case RAM estimate and confirm it is within the 512 MB budget.
5. **Signal/slot discipline** — if you're touching the UI from a non-main thread,
   stop and refactor to use `Qt::QueuedConnection`.
6. **libxml2 SAX is mandatory** for the parser — do not use DOM (`xmlParseFile`),
   it will OOM on 250 MB files.
7. **Output path safety** — always check disk space before opening the XLSX writer.
8. After completing each sprint, output a one-paragraph summary of what was built,
   what was tested, and what the next sprint depends on.

---

*Master Prompt v1.0 — html2xlsx C++ Advanced | Sagar / Calclabz.com*
