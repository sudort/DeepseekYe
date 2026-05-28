# DeepseekYe — Deepseek API Balance Monitor

[![License: LGPL v3](https://img.shields.io/badge/License-LGPL%20v3-blue.svg)](LICENSE)
[![Qt Version](https://img.shields.io/badge/Qt-5.14.2-green.svg)](https://www.qt.io/)
[![C++ Standard](https://img.shields.io/badge/C%2B%2B-17-blue.svg)](https://en.cppreference.com/w/cpp/17)
[![Platform](https://img.shields.io/badge/Platform-Windows%20%7C%20Linux-lightgrey.svg)]()

> **Always know the speed and passion of burning money.** — Real-time Deepseek API balance monitoring with consumption trend tracking.

---

## Introduction

DeepseekYe is a Qt 5 desktop application for querying and monitoring your Deepseek API account balance in real time. It fetches balance data through the official Deepseek API, visualizes balance and consumption history on an interactive chart, and helps developers keep track of API usage.

### Features

- **Real-time Balance Query** — One-click refresh or scheduled auto-refresh
- **Dual-axis Chart** — Left Y-axis for total balance, right Y-axis for consumption; drag-to-pan and scroll-to-zoom
- **Auto Refresh** — Configurable interval (10s ~ 3600s) with countdown display
- **Daily Consumption Tracking** — Auto-reset on calendar day change with manual override
- **Persistent Configuration** — Protocol Buffers serialization with CRC16 integrity check
- **Always-on-Top** — Pin the window for easy monitoring
- **Customizable Chart** — Configurable curve colors, data point limits, and Y-axis ranges

---

## Quick Start

### Prerequisites

| Dependency | Version | Notes |
|------------|---------|-------|
| Qt | >= 5.x | core, gui, widgets, network, printsupport modules |
| C++ Compiler | C++17 | MinGW, GCC, MSVC |
| OpenSSL | 1.1 | DLLs included for Windows; system OpenSSL for Linux |
| qmake | Any | Build system |

### Build

```bash
# Clone
git clone https://github.com/yourusername/DeepseekYe.git
cd DeepseekYe

# Build (Windows / MinGW)
qmake DeepseekYe.pro -spec win32-g++ CONFIG+=release
mingw32-make -j4

# Build (Linux / GCC)
qmake DeepseekYe.pro CONFIG+=release
make -j4
```

The executable will be placed in the `output/` directory.

**First run:** Launch the app → click "Configure" → enter your Deepseek API Key → click "Save" → the app will immediately fetch and display your balance.

---

## Usage

### Main Window

![Main Window](软件主界面.png)

```
┌──────────────────────────────────────────────────────────┐
│  Account Balance                                         │
│    Status:      ✅ Available / ❌ Unavailable             │
│    Total:       100.00                                   │
│    Today Cost:  1.23                                     │
├──────────────────────────────────────────────────────────┤
│  ┌──────────────────────────────────────────────────────┐│
│  │      Balance / Consumption History Chart             ││
│  │  📈 Balance (left)   📉 Consumption (right)         ││
│  │  Drag to pan · Scroll to zoom                        ││
│  └──────────────────────────────────────────────────────┘│
│  ☑ Auto-refresh  ☑ Always-on-Top  Next: 45s  [Refresh] [Config] │
├──────────────────────────────────────────────────────────┤
│  Status bar                                                │
└──────────────────────────────────────────────────────────┘
```

### Key Operations

| Action | How |
|--------|-----|
| **Manual refresh** | Click the "Refresh" button |
| **Auto refresh** | Check "Auto-refresh", set interval in config dialog |
| **Always on top** | Check "Always-on-Top" |
| **Chart interaction** | Drag to pan, scroll wheel to zoom |
| **Change settings** | Click "Configure" to edit API Key, colors, axis ranges, etc. |
| **Adjust daily cost** | Edit the value in the config dialog |

### Configuration Reference

| Setting | Range | Default | Description |
|---------|-------|---------|-------------|
| API Key | Any string | (empty) | Your Deepseek API key |
| Query Interval | 10 ~ 3600 s | 60 | Auto-refresh interval |
| Max Data Points | 50 ~ 5000 | 500 | Maximum chart data points |
| Balance Curve Color | 7 presets | Blue | Color of the balance curve |
| Consumption Color | 7 presets | Red | Color of the consumption curve |
| Balance Y-Axis Range | 0 = auto | 0 / 0 | Manual Y-axis limits for balance |
| Consumption Y-Axis | 0 = auto | 0 / 0 | Manual Y-axis limits for consumption |

![Configuration](设置界面.png)

---

## Project Structure

```
DeepseekYe/
├── DeepseekYe.pro              # Qt project file (entry point)
├── LICENSE                     # LGPL v3 license
├── README.md                   # Documentation (Chinese)
├── README.en.md                # Documentation (English)
│
├── main/
│   └── main.cpp                # Application entry point
│
├── components/
│   ├── components.pri           # Component aggregator
│   ├── UI_mainwindow/          # Main window component
│   ├── UI_config/              # Configuration dialog
│   ├── Driver_deepseek/        # Deepseek API driver (singleton)
│   ├── Driver_ProtoConfig/     # Protobuf config serialization
│   └── Driver_qcustomplot/     # Chart component (QCustomPlot + extensions)
│
├── Nanopb/                     # Nanopb protobuf library (vendored)
├── OpenSSL/                    # OpenSSL runtime DLLs (Windows only)
├── output/                     # Build output
└── build_windows/              # Build artifacts
```

### Architecture

```
main.cpp
  └── UI_MainWindow
        ├── Driver_deepseek (API driver, singleton)
        │     └── DeepseekConfig_class (protobuf config)
        │           └── Nanopb (encode/decode)
        ├── UI_config (settings dialog)
        └── QCustomPlot (chart)
              └── XxwCustomPlot / XxwTracer (mouse tracking)
```

### Data Flow

```
Startup:
  main → UI_MainWindow → Driver_deepseek::LoadConfig()
                        → FetchBalance()
                        → HTTP GET /user/balance → update display

Auto-refresh:
  QTimer → FetchBalance() → HTTP GET → signal → update display + chart

Configuration:
  UI_config → SaveConfig() → DeepseekConfig.bin
            → Apply to driver → Replot chart
```

**Config file format:** `[CRC16 (2 bytes, LE)] [Protobuf binary data]`  
**File name:** `DeepseekConfig.bin` (alongside the executable)

---

## Third-Party Dependencies

All third-party libraries are vendored in-source — no additional downloads needed.

| Library | Version | Purpose | License |
|---------|---------|---------|---------|
| [Qt 5](https://www.qt.io/) | 5.14.2+ | Application framework | LGPL/GPL |
| [QCustomPlot](https://www.qcustomplot.com/) | ~1.3 | Real-time charting | GPL/LGPL |
| [Nanopb](https://github.com/nanopb/nanopb) | 0.4.9.1 | Protocol Buffers codec | Zlib |
| [OpenSSL](https://www.openssl.org/) | 1.1 | TLS for HTTPS | OpenSSL License |

---

## License

This project is licensed under the **GNU Lesser General Public License v3.0 (LGPL-3.0)**.

- `QCustomPlot` is licensed under its own license (GPL/LGPL compatible)
- `Nanopb` is licensed under the Zlib license
- `OpenSSL` is licensed under the OpenSSL/SSLeay license

See the [LICENSE](LICENSE) file for details.

---

## Related Links

- [Deepseek API Documentation](https://platform.deepseek.com/api-docs)
- [Nanopb - Protocol Buffers for Embedded Systems](https://github.com/nanopb/nanopb)
- [QCustomPlot - Qt Plotting Widget](https://www.qcustomplot.com/)
