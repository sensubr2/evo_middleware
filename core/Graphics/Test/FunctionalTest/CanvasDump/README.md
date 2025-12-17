# Image Header Generator - Usage Guide (Windows Git Bash)

## Overview

The `image_header_generator.py` is a Python utility that adds file headers to raw bitmap data. It supports multiple output formats (BMP, PPM, RAW_CUSTOM) and can process files individually or in batch mode. The tool automatically parses filenames in the format `img_<sequence>_<width>_<height>.raw` to extract image dimensions.

---

## Prerequisites

### Requirements
- **Python 3.x** (Python 3.6 or later)
- **Git Bash** for Windows
- Raw bitmap files in the format: `img_<sequence>_<width>_<height>[_<optional_suffix>].raw`

### Installation
1. Ensure Python 3 is installed and accessible from Git Bash:
   ```bash
   python --version
   ```

2. No additional Python packages are required - the script uses only standard library modules (`struct`, `os`, `re`, `enum`, `pathlib`)

---

## Quick Start

### Running the Script

Open Git Bash and navigate to the script directory:

```bash
cd /c/Projects/Logs/tataplay_cr850_issue/27Nov
```

Run the script:

```bash
python image_header_generator.py
```

You'll see a menu with three options:
```
1 - Interactive mode (single file)
2 - Batch mode (process directory)
3 - Exit
```

---

## Generating RAW Bitmaps in STB Builds

This section explains how to generate raw bitmap files from STB (Set-Top Box) builds using TATAPlay. The Graphics and core_4_0 components work together to create and dump bitmap data.

### Enabling Raw Bitmap Generation

To generate raw bitmaps in your STB build, add the following defines to your project's `defines.mk` file:

### Graphics Dump Trigger Points

The Graphics component supports multiple bitmap dump triggers that can be controlled independently via build-time macros in `canvasdump.h`. Each trigger point captures bitmap data based on different Graphics events.

#### Dump Trigger Configuration Macros

Add the following macros to your project's `canvasdump.h` to enable/disable specific dump triggers:

```c
/* Enables Full screen OSD dump */
#define ENABLE_FULL_SCREEN_OSD_DUMP 0

/* Enables Key Press based dump */
#define ENABLE_KEY_PRESS_DUMP 1

/* Key code which trigger the dump of Cached Dynamic Canvas based on remote key press */
#define CANVAS_DUMP_TRIGGER_KEY HDI_EV_IR_KEY_RED

/* Enables Background Compaction based dump */
#define ENABLE_BACKGROUND_COMPACTION_DUMP 0

/* Enables Foreground Compaction based dump */
#define ENABLE_FOREGROUND_COMPACTION_DUMP 0

/* Enable Period timer dump */
#define ENABLE_PERIODIC_TIMER_DUMP 1

/* File count and size-based cleanup configuration */
#define ENABLE_FILE_COUNT_LIMIT 0
#define ENABLE_TIMER_CLEANUP 0

/* Canvas dump logging */
#define ENABLE_CANVAS_DUMP_LOGS 1
```

---

#### 1. ENABLE_KEY_PRESS_DUMP (Code: `KD`)

**Purpose:** Captures canvas dumps when user presses a configurable remote control key.

**Default:** `1` (enabled)

**Configuration:**
```c
#define ENABLE_KEY_PRESS_DUMP 1                    /* Enable key press dumps */
#define CANVAS_DUMP_TRIGGER_KEY HDI_EV_IR_KEY_RED  /* RED Key is the default trigger */
```

**Supported Trigger Keys:**
- `HDI_EV_IR_KEY_RED` (default) - RED button on remote control
- `HDI_EV_IR_KEY_GREEN` - GREEN button
- `HDI_EV_IR_KEY_YELLOW` - YELLOW button
- `HDI_EV_IR_KEY_BLUE` - BLUE button
- Any other HDI key event constant

**How it works:**
- User-triggered dump of all cached canvas objects
- When PNG images are decoded and rendered to a dynamic canvas, the canvas pointer is cached
- Press the configured trigger key to dump all currently cached canvases

**File Output:**
- Multiple small raw bitmap files (one per cached canvas)
- File size: Relatively small (varies by image dimensions)
- Filename suffix: `_KD` (Key press Dump)
- Example: `img_0001_355_47_08Dec2025_09_39_43_KD.raw`

**Use Cases:**
- Debugging PNG rendering issues
- Verifying image decoding accuracy
- Performance analysis of cached canvas operations
- Small image diagnostics

**Best Practices:**
- Use for targeted debugging of specific screens
- Minimal performance impact
- Suitable for field diagnostics

---

#### 2. ENABLE_PERIODIC_TIMER_DUMP (Code: `PD`)

**Purpose:** Automatically dumps cached canvases at regular intervals using a timer.

**Default:** `1` (enabled)

**Configuration:**
```c
#define ENABLE_PERIODIC_TIMER_DUMP 1              /* Enable periodic timer dumps */
#define PERIODIC_DUMP_INTERVAL_MINUTES 15         /* Dump every 15 minutes (configurable) */
#define PERIODIC_DUMP_INTERVAL_MS (PERIODIC_DUMP_INTERVAL_MINUTES * 60 * 1000)  /* Calculated in ms */
```

**Timer Management:**
- Timer is automatically initialized on first canvas dump file creation
- Timer reschedules itself after each dump
- Previous timer is cleared before scheduling new one
- Timer ID is tracked and managed internally

**How it works:**
- Timer automatically triggers every 5 minutes (configurable)
- Captures all currently cached canvas objects
- Runs in background without user interaction

**File Output:**
- Multiple small raw bitmap files (one per cached canvas)
- Filename suffix: `_PD` (Periodic Dump)
- Example: `img_0085_710_581_01Dec2025_08_15_29_PD.raw`

**Use Cases:**
- Continuous monitoring of rendered content
- Automated diagnostics during long test runs
- Validation of canvas caching behavior

**Best Practices:**
- Adjust interval based on logging requirements
- Monitor disk space for long test sessions
- Useful for regression testing

---

#### 3. ENABLE_FULL_SCREEN_OSD_DUMP (Code: `FS`)

**Purpose:** Captures full-screen OSD (On-Screen Display) bitmap on every refresh event.

**Default:** `0` (disabled)

**How it works:**
- Creates a raw bitmap of the entire full-screen OSD during composition
- Captures complete visual state for each refresh cycle

**Important Considerations:**

⚠️ **WARNING:** This option generates a **HUGE number of files** based on refresh frequency.

**File Information:**
- **File size per dump:** ~3.5 MB each (depends on resolution)
- **File frequency:** Multiple times per second during active navigation
- **Total disk space:** Cumulative based on refresh events
  - Example: 100 refreshes = ~350 MB
  - Example: 1000 refreshes = ~3.5 GB
- **Storage recommendation:** Ensure sufficient disk space before enabling
- **Filename suffix:** `_FS` (Full Screen dump)
- **Example:** `img_0001_1920_1080_08Dec2025_09_39_43_FS.raw`

**Use Cases:**
- Full system UI validation
- Comprehensive visual debugging
- Frame-by-frame composition analysis
- Complete OSD state verification

**Best Practices:**
- Enable only for short debugging sessions (minutes, not hours)
- Monitor disk space continuously during dumps
- Consider disabling after diagnostics complete
- Use in controlled test environments

---

#### 4. ENABLE_BACKGROUND_COMPACTION_DUMP (Code: `BCP`)

**Purpose:** Captures bitmap when background memory compaction occurs.

**Default:** `0` (disabled)

**How it works:**
- Dump triggered when background heap compaction is running
- Helps correlate visual artifacts with memory management operations
- Captures state during compaction process

**File Output:**
- Varies based on compaction frequency
- Filename suffix: `_BCP` (Background Compaction)
- Example: `img_0042_1280_720_08Dec2025_11_05_00_BCP.raw`

**Use Cases:**
- Debugging visual glitches during memory pressure
- Performance analysis of compaction impact
- Memory management diagnostics

**Best Practices:**
- Enable when investigating memory-related visual issues
- Useful for understanding memory pressure impact

---

#### 5. ENABLE_FOREGROUND_COMPACTION_DUMP (Code: `FCP`)

**Purpose:** Captures bitmap when foreground memory compaction occurs.

**Default:** `0` (disabled)

**How it works:**
- Dump triggered when critical foreground heap compaction is running
- Indicates high memory pressure condition
- Captures state during aggressive compaction

**File Output:**
- Limited frequency (only during critical compaction)
- Filename suffix: `_FCP` (Foreground Compaction)
- Example: `img_0015_800_600_08Dec2025_11_05_00_FCP.raw`

**Use Cases:**
- Debugging visual glitches under memory pressure
- Identifying compaction-related performance degradation
- Critical memory condition analysis

**Best Practices:**
- Enable when investigating critical memory issues
- Typically triggers infrequently (low overhead)

---

#### 6. Directory and File Management

**Purpose:** Automatic cleanup and management of generated bitmap files.

**Configuration:**
```c
/* File count-based cleanup */
#define ENABLE_FILE_COUNT_LIMIT 0              /* Disable by default */
#define MAX_IMAGE_FILES 50                      /* Delete oldest file if count exceeds this */

/* Size-based cleanup */
#define MAX_DUMP_DIR_SIZE_GB 2                 /* Maximum total directory size in GB */
#define MAX_DUMP_DIR_SIZE_BYTES (MAX_DUMP_DIR_SIZE_GB * 1024ULL * 1024ULL * 1024ULL)

/* Timer-based cleanup (cleanup every hour) */
#define ENABLE_TIMER_CLEANUP 0                 /* Disable by default - requires validation */
#define CLEANUP_INTERVAL_MS (60 * 60 * 1000)   /* 1 hour in milliseconds */

/* Directory configuration */
#define IMAGE_DUMP_DIR "/NDS/bin/images"      /* Output directory for bitmap files */

/* Sparse/Dense format control */
#define ENABLE_SPARSE_DUMP 0                   /* Use dense format (default) */
#define SPARSE_CHUNK_SIZE 4096                 /* 4KB chunks for sparse format */

/* Logging configuration */
#define ENABLE_CANVAS_DUMP_LOGS 1              /* Enable CANVAS_DBG logging */
```

**Features:**
- **File Count Limit:** Automatically deletes oldest files if count exceeds `MAX_IMAGE_FILES`
- **Size-Based Cleanup:** Monitors total directory size and deletes oldest files when limit exceeded
- **Timer-Based Cleanup:** Periodic cleanup task running every hour
- **Sparse Format Support:** Reduces file size by compressing chunks of zeros
- **Logging Control:** Enable/disable debug logging via `ENABLE_CANVAS_DUMP_LOGS`

**Important Notes:**
- Timer-based cleanup (`ENABLE_TIMER_CLEANUP`) has undergone only basic validation
- When enabling timer cleanup, perform extensive validation before production use
- Size and file count limits are checked independently
- Oldest files (by modification time) are deleted first

---

### Build Configuration Examples

**Example 1: Enable Only Key Press Dumps (Recommended for Development)**
```c
/* canvasdump.h */
#define ENABLE_FULL_SCREEN_OSD_DUMP 0
#define ENABLE_KEY_PRESS_DUMP 1                    /* ← Enabled */
#define CANVAS_DUMP_TRIGGER_KEY HDI_EV_IR_KEY_RED  /* RED Key trigger */
#define ENABLE_BACKGROUND_COMPACTION_DUMP 0
#define ENABLE_FOREGROUND_COMPACTION_DUMP 0
#define ENABLE_PERIODIC_TIMER_DUMP 0
#define ENABLE_FILE_COUNT_LIMIT 0
#define ENABLE_TIMER_CLEANUP 0
```

**Example 2: Enable Periodic and Key Press with Size Management (Monitoring)**
```c
/* canvasdump.h */
#define ENABLE_FULL_SCREEN_OSD_DUMP 0
#define ENABLE_KEY_PRESS_DUMP 1                    /* ← Enabled */
#define CANVAS_DUMP_TRIGGER_KEY HDI_EV_IR_KEY_RED
#define ENABLE_BACKGROUND_COMPACTION_DUMP 0
#define ENABLE_FOREGROUND_COMPACTION_DUMP 0
#define ENABLE_PERIODIC_TIMER_DUMP 1               /* ← Enabled */
#define PERIODIC_DUMP_INTERVAL_MINUTES 15
#define ENABLE_FILE_COUNT_LIMIT 0
#define MAX_DUMP_DIR_SIZE_GB 2                     /* 2GB limit */
#define ENABLE_TIMER_CLEANUP 0
```

**Example 3: Enable All Triggers with File Management (Comprehensive Debugging)**
```c
/* canvasdump.h */
#define ENABLE_FULL_SCREEN_OSD_DUMP 1               /* ⚠️ WARNING: Generates huge files */
#define ENABLE_KEY_PRESS_DUMP 1
#define CANVAS_DUMP_TRIGGER_KEY HDI_EV_IR_KEY_RED
#define ENABLE_BACKGROUND_COMPACTION_DUMP 1
#define ENABLE_FOREGROUND_COMPACTION_DUMP 1
#define ENABLE_PERIODIC_TIMER_DUMP 1
#define PERIODIC_DUMP_INTERVAL_MINUTES 5
#define ENABLE_FILE_COUNT_LIMIT 1                  /* Limit to 50 files */
#define MAX_IMAGE_FILES 50
#define MAX_DUMP_DIR_SIZE_GB 2                     /* 2GB size limit */
#define ENABLE_TIMER_CLEANUP 0
```
**Note:** Only enable all triggers for short debugging sessions. Enable file management to prevent disk overflow.

**Example 4: Disable All Dumps (Production)**
```c
/* canvasdump.h */
#define ENABLE_FULL_SCREEN_OSD_DUMP 0
#define ENABLE_KEY_PRESS_DUMP 0
#define ENABLE_BACKGROUND_COMPACTION_DUMP 0
#define ENABLE_FOREGROUND_COMPACTION_DUMP 0
#define ENABLE_PERIODIC_TIMER_DUMP 0
#define ENABLE_FILE_COUNT_LIMIT 0
#define ENABLE_TIMER_CLEANUP 0
#define ENABLE_CANVAS_DUMP_LOGS 0              /* Disable logging overhead */
```

### Build and Deployment

1. **Configure dump triggers in canvasdump.h:**
   ```c
   /* Graphics/include/canvasdump.h */
   #define ENABLE_KEY_PRESS_DUMP 1              /* Enable RED Key dumps */
   #define ENABLE_PERIODIC_TIMER_DUMP 1        /* Enable periodic dumps */
   #define ENABLE_FULL_SCREEN_OSD_DUMP 0       /* Disable full-screen (large files) */
   #define ENABLE_BACKGROUND_COMPACTION_DUMP 0
   #define ENABLE_FOREGROUND_COMPACTION_DUMP 0
   ```

2. **Rebuild the project:**
   ```bash
   make clean
   make -j4
   ```

3. **Flash the build to your STB device**

4. **Generate bitmaps based on enabled triggers:**
   - **ENABLE_KEY_PRESS_DUMP:** Press RED Key on device to trigger dumps of cached canvases
   - **ENABLE_PERIODIC_TIMER_DUMP:** Automatic dumps every 5 minutes (configurable)
   - **ENABLE_FULL_SCREEN_OSD_DUMP:** Automatic dumps on every composition refresh (⚠️ large files)
   - **ENABLE_*_COMPACTION_DUMP:** Automatic dumps during memory compaction events

5. **Collect raw bitmap files:**
   - Files are stored in: `/NDS/bin/images/` on the USB image
   - **Note:** This test requires running with a USB image build
   - Transfer files to your Windows machine via SCP, USB, or network share

6. **Convert to viewable format:**
   ```bash
   python image_header_generator.py
   # Select interactive mode, specify directory, choose BMP output format
   ```

---

### Data Format Support

**DENSE Format** ✓ Verified
- Currently tested and verified to work with all bitmap dumps
- Recommended for all dump types (canvas, full-screen, compaction, etc.)
- Direct binary bitmap data with no compression

**SPARSE Format** ⚠️ Not Tested
- Compressed format with chunks
- Controlled via macro: `#define ENABLE_SPARSE_DUMP 0`
- NOT verified with STB-generated bitmaps
- Use DENSE format until SPARSE is validated

When processing dumps, use **DENSE format** (default and recommended):

```bash
python image_header_generator.py
# Select: 1 (Interactive) or 2 (Batch)
# Select Data Format: 1 (DENSE) ← Recommended
```

---

### Components Involved

| Component | Role |
|-----------|------|
| **Graphics** | Handles PNG decoding, canvas creation, caching, and raw bitmap generation at multiple trigger points |
| **canvasdump.h** | Configuration header defining which dump triggers are enabled (macros: ENABLE_*_DUMP) |
| **CanvasDump_* functions** | Runtime API for triggering dumps based on enabled macros |

**Integration Flow:**
```
PNG Images
    ↓
Graphics Component (decodes PNG)
    ↓
DYNAMIC CANVAS (renders image, caches pointer)
    ↓
Dump Triggers (configured via canvasdump.h macros):
    ├─ ENABLE_KEY_PRESS_DUMP (KD) → Red Key press
    ├─ ENABLE_PERIODIC_TIMER_DUMP (PD) → Timer event every N minutes
    ├─ ENABLE_FULL_SCREEN_OSD_DUMP (FS) → Each composition refresh
    ├─ ENABLE_BACKGROUND_COMPACTION_DUMP (BCP) → Background compaction
    └─ ENABLE_FOREGROUND_COMPACTION_DUMP (FCP) → Foreground compaction
    ↓
RAW Files (.raw) in /NDS/bin/images/
    ↓
image_header_generator.py (add headers)
    ↓
BMP/PPM/RAW_CUSTOM Files (viewable)
```

---

### Troubleshooting Bitmap Generation

**Issue: No bitmap files are created**
- Verify at least one ENABLE_*_DUMP macro is set to 1 in canvasdump.h
- Confirm build was rebuilt after modifying canvasdump.h macros
- Check that device directory `/NDS/bin/images/` has write permissions
- Verify PNG images are actually being decoded (check device logs)
- For KEY_PRESS_DUMP: Verify RED Key press was registered by device
- For PERIODIC_TIMER_DUMP: Wait for timer to trigger (default 5 minutes)

**Issue: RED Key press doesn't dump canvas**
- Ensure `ENABLE_KEY_PRESS_DUMP 1` in canvasdump.h
- Verify Graphics component has been rebuilt after modifying canvasdump.h
- Check device system logs for errors
- Ensure dynamic canvas objects exist in memory (verify PNG decoding occurs)

**Issue: Disk fills up quickly**
- Disable `ENABLE_FULL_SCREEN_OSD_DUMP` if not needed (large files ~3.5 MB each)
- Reduce `PERIODIC_DUMP_INTERVAL_MINUTES` if periodic dumps fill disk
- Limit user navigation during testing or set device to demo mode
- Disable `ENABLE_FULL_SCREEN_OSD_DUMP` to prevent refresh-level dumps
- Periodically transfer and delete old bitmap files from device

**Issue: File conversion fails after transfer**
- Verify files are in correct format: `img_<sequence>_<width>_<height>[_<context>].raw`
- Check file integrity after transfer (file corruption during SCP)
- Try with smaller sample files first
- Ensure bytes-per-pixel matches (always 4 for RGBA)

**Issue: Too many files generated**
- Check which dump triggers are enabled in canvasdump.h
- `ENABLE_FULL_SCREEN_OSD_DUMP` generates many files (every refresh)
- `ENABLE_PERIODIC_TIMER_DUMP` generates files periodically (check interval)
- Disable triggers you don't need for the current debugging session

---

### Example Workflow

1. **Configure dump triggers in canvasdump.h:**
   ```c
   // Graphics/include/canvasdump.h
   #define ENABLE_KEY_PRESS_DUMP 1              // User can press RED Key to dump
   #define ENABLE_PERIODIC_TIMER_DUMP 1        // Auto-dump every 5 minutes
   #define ENABLE_FULL_SCREEN_OSD_DUMP 0       // Disabled (too many files)
   #define ENABLE_BACKGROUND_COMPACTION_DUMP 0
   #define ENABLE_FOREGROUND_COMPACTION_DUMP 0
   
   // Optional: Adjust periodic dump interval
   #define PERIODIC_DUMP_INTERVAL_MINUTES 5    // Every 5 minutes
   ```

2. **Rebuild:**
   ```bash
   make clean
   make -j4
   ```

3. **Flash to device and test:**
   - Navigate through UI with PNG images
   - Wait for periodic timer to trigger (5 min) OR
   - Press RED Key to manually trigger dump

4. **Collect dumps from device:**
   ```bash
   # From your Windows machine
   scp -r root@device:/NDS/bin/images ./collected_bitmaps/
   ```

5. **Convert to BMP format:**
   ```bash
   cd /c/Projects/Logs/tataplay_cr850_issue/27Nov
   python image_header_generator.py
   # Select: 2 (Batch mode)
   # Input: ./collected_bitmaps/
   # Output format: 1 (BMP)
   # Output dir: ./output_bitmaps/
   ```

6. **View in Windows:**
   - Open output_bitmaps/ folder
   - All .bmp files are now viewable in Windows Photo Viewer or any image editor
   - Filename suffix tells you what triggered the dump:
     - `_KD` = RED Key press
     - `_PD` = Periodic timer
     - `_FS` = Full screen dump
     - `_BCP` = Background compaction
     - `_FCP` = Foreground compaction

---

## Usage Modes

### Mode 1: Interactive Mode (Single File)

**Best for:** Processing one or a few raw bitmap files with custom settings.

**Steps:**

1. **Select Mode 1** from the main menu
2. **Enter the input file path:**
   - Absolute path: `/c/Projects/Logs/file.raw`
   - Relative path: `./file.raw` or `file.raw`

3. **Filename Parsing:**
   - If the filename matches the pattern `img_<sequence>_<width>_<height>.raw`, the script automatically extracts width and height
   - Example: `img_0006_355_47.raw` → width=355, height=47
   - You can confirm or override the parsed values

4. **Select Data Format:**
   ```
   1 - DENSE (default)      → Direct binary data, no conversion
   2 - SPARSE               → Compressed format with chunks, converts to dense
   ```

5. **Select Color Format:**
   ```
   1 - RGB
   2 - RGBA (default)       → 4 bytes per pixel (red, green, blue, alpha)
   3 - ARGB                 → Alpha channel first
   4 - BGRA                 → Blue-green-red-alpha order
   5 - GRAY                 → Grayscale
   ```
   *Note:* Bytes per pixel is always 4 (RGBA)

6. **Byte Order:**
   - Choose `y` for little-endian (default, most common)
   - Choose `n` for big-endian

7. **Select Output Format:**
   ```
   1 - BMP (default)        → Windows Bitmap format
   2 - PPM                  → Portable Pixmap format
   3 - RAW_CUSTOM           → Custom raw format with custom header
   ```

8. **Enter Output File Path:**
   - Default: `<input_filename>_with_header.bmp` (or .ppm, .raw)
   - Custom: Provide any path you want

9. **Result:**
   - File is created with the header prepended to the bitmap data
   - Success/error messages are displayed

**Example Interactive Session:**

```bash
$ python image_header_generator.py
# Select: 1

Image Header Generator for Raw Bitmap Data
Filename Format: img_<sequence>_<width>_<height>.raw
Example: img_0006_355_47.raw (355x47, sequence 0006, 4 bytes per pixel RGBA)
======================================================================

Enter input raw bitmap file path: /c/Projects/raw_images/img_0001_640_480.raw

✓ Parsed filename successfully:
  Width: 640
  Height: 480
  Bytes Per Pixel: 4 (fixed for RGBA)

Use parsed values? (y/n, default=y): y

Data Format options:
  1 - DENSE (default) - Direct binary data, no conversion
  2 - SPARSE - Compressed format with chunks, will convert to dense
Select data format (default=1): 1
✓ Selected: DENSE

# ... continue with remaining prompts ...

✓ Successfully created: /c/Projects/raw_images/img_0001_640_480_with_header.bmp
  Format: BMP
  Data Format: DENSE
  Dimensions: 640x480
  Bytes Per Pixel: 4
  Color Format: RGBA
  File size: 1228968 bytes
  Header size: 54 bytes
  Bitmap data size: 1228800 bytes
```

---

### Mode 2: Batch Mode (Process Directory)

**Best for:** Processing many raw bitmap files at once with uniform settings.

**Steps:**

1. **Select Mode 2** from the main menu
2. **Enter the directory path** containing .raw files:
   - Absolute: `/c/Projects/raw_images/`
   - Relative: `./raw_images`
   - Windows path (Git Bash converts): `C:\Projects\raw_images\`

3. **Automatic File Discovery:**
   - Script finds all `.raw` files in the directory
   - Displays count of files found

4. **Select Data Format** (same as interactive mode)

5. **Select Output Format** (same as interactive mode)

6. **Enter Output Directory:**
   - Default: Same as input directory
   - Custom: Any directory path

7. **Batch Processing:**
   - Script processes all files sequentially
   - Shows success/failure for each file
   - Displays summary at the end

**Example Batch Session:**

```bash
$ python image_header_generator.py
# Select: 2

======================================================================
Batch Image Header Generator
======================================================================

Enter directory containing .raw files: /c/Projects/raw_images/

✓ Found 5 .raw files

Data Format options:
  1 - DENSE (default) - Direct binary data, no conversion
  2 - SPARSE - Compressed format with chunks, will convert to dense
Select data format (default=1): 1
✓ Selected: DENSE

Output Format options:
  1 - BMP (default)
  2 - PPM
  3 - RAW_CUSTOM
Select output format (default=1): 1

Enter output directory (default=/c/Projects/raw_images/): /c/Projects/output/

Processing: img_0001_640_480.raw
✓ Successfully created: /c/Projects/output/img_0001_640_480_with_header.bmp
  Format: BMP
  ...

# ... results for remaining files ...

======================================================================
Batch processing complete: 5 successful, 0 failed
======================================================================
```

---

## File Naming Convention

The script expects raw bitmap files in this format:

```
img_<sequence>_<width>_<height>[_<timestamp>_<trigger_code>].raw
```

### Components:
- **`img_`** - Fixed prefix
- **`<sequence>`** - 4-digit sequence number (e.g., 0001, 0042, 9999)
- **`<width>`** - Image width in pixels (integer)
- **`<height>`** - Image height in pixels (integer)
- **`[_<timestamp>_<trigger_code>]`** - Optional: timestamp and dump trigger context code
- **`.raw`** - File extension

### Trigger Context Codes:

The optional trigger code at the end of the filename indicates what event caused the raw bitmap to be created. These correspond to the build-time macros in `canvasdump.h`:

| Code | Macro Name | Meaning | Default |
|------|------------|---------|---------|
| **KD** | `ENABLE_KEY_PRESS_DUMP` | Key press Dump (RED Key) | Enabled |
| **PD** | `ENABLE_PERIODIC_TIMER_DUMP` | Periodic Dump (timer event) | Enabled |
| **FS** | `ENABLE_FULL_SCREEN_OSD_DUMP` | Full Screen OSD dump | Disabled ⚠️ |
| **BCP** | `ENABLE_BACKGROUND_COMPACTION_DUMP` | Background Compaction | Disabled |
| **FCP** | `ENABLE_FOREGROUND_COMPACTION_DUMP` | Foreground Compaction | Disabled |

### Examples:

**Basic Format (no context):**
- `img_0001_1280_720.raw` → 1280×720 pixels
- `img_0006_355_47.raw` → 355×47 pixels
- `img_9999_3840_2160.raw` → 3840×2160 pixels (4K)

**Extended Format with Timestamp and Context:**
- `img_0085_710_581_01Dec2025_08_15_29_PD.raw` → 710×581 pixels, periodic dump on 01-Dec-2025 08:15:29
- `img_0001_640_480_08Dec2025_09_39_43_FS.raw` → 640×480 pixels, full screen dump on 08-Dec-2025 09:39:43
- `img_0042_1920_1080_08Dec2025_10_20_15_KD.raw` → 1920×1080 pixels, RED Key press on 08-Dec-2025 10:20:15
- `img_0015_800_600_08Dec2025_11_05_00_BCP.raw` → 800×600 pixels, background compaction on 08-Dec-2025 11:05:00

### Parsing Behavior:
- The script automatically extracts **width** and **height** from the filename
- The optional timestamp and context code are **ignored during parsing** - only sequence, width, and height are used
- The regex pattern matches: `img_<digits>_<width>_<height>[_<anything>].raw`
- The context code helps identify which dump trigger created the file:
  - **KD** (Key press) - Enabled with `ENABLE_KEY_PRESS_DUMP 1` in canvasdump.h
  - **PD** (Periodic) - Enabled with `ENABLE_PERIODIC_TIMER_DUMP 1` in canvasdump.h
  - **FS** (Full Screen) - Enabled with `ENABLE_FULL_SCREEN_OSD_DUMP 1` in canvasdump.h
  - **BCP** (Background Compaction) - Enabled with `ENABLE_BACKGROUND_COMPACTION_DUMP 1` in canvasdump.h
  - **FCP** (Foreground Compaction) - Enabled with `ENABLE_FOREGROUND_COMPACTION_DUMP 1` in canvasdump.h
- If the filename doesn't match the pattern, you'll be prompted to manually enter width and height

---

## Output Formats

### BMP (Bitmap)
- **Extension:** `.bmp`
- **Header Size:** 54 bytes (14-byte file header + 40-byte DIB header)
- **Best For:** Windows compatibility, image viewers
- **Features:**
  - Top-down storage (negative height)
  - Uncompressed data
  - Supports custom palette

### PPM (Portable Pixmap)
- **Extension:** `.ppm`
- **Header:** ASCII header with metadata
- **Binary Format:** `P6` (raw binary) or `P3` (ASCII, slower)
- **Best For:** Unix/Linux compatibility, text processing
- **Features:**
  - Human-readable format comments
  - Wide software support

### RAW_CUSTOM
- **Extension:** `.raw`
- **Header Size:** 36 bytes
- **Header Structure:**
  ```
  - Bytes 0-5:   Magic signature "RAWIMG" (6 bytes)
  - Bytes 6-7:   Version (2 bytes, little-endian)
  - Bytes 8-11:  Width (4 bytes, little-endian)
  - Bytes 12-15: Height (4 bytes, little-endian)
  - Bytes 16:    Bytes per pixel (1 byte)
  - Bytes 17-24: Color format string, null-padded (8 bytes)
  - Bytes 25:    Byte order flag (1 byte)
  - Bytes 26-35: Reserved padding (10 bytes)
  ```

---

### Data Formats

### DENSE Format
- **Direct binary bitmap data** with no compression
- No format conversion needed
- Typical file size: `width × height × 4 bytes`
- Use this for standard raw bitmap files

### SPARSE Format
- **Compressed format with chunks**
- Structure:
  ```
  Bytes 0-3:    Number of chunks (uint32_t, little-endian)
  For each chunk:
    Bytes 0-3:  Offset in dense data (uint32_t)
    Bytes 4-7:  Chunk size (uint32_t)
    Bytes 8+:   Actual chunk data
  ```
- Script converts SPARSE to DENSE automatically
- Use for images with significant compression

---

## Practical Examples

### Example 1: Convert Single Raw File to BMP

```bash
cd /c/Projects/Logs/tataplay_cr850_issue/27Nov

python image_header_generator.py
# Select: 1 (Interactive)
# Input: /c/Projects/raw_images/img_0001_640_480.raw
# Use parsed values: y
# Data format: 1 (DENSE)
# Color format: 2 (RGBA)
# Byte order: y (little-endian)
# Output format: 1 (BMP)
# Output path: (press Enter for default)
```

**Result:** `img_0001_640_480_with_header.bmp` is created

---

### Example 2: Batch Convert All Files in Directory

```bash
python image_header_generator.py
# Select: 2 (Batch)
# Input directory: /c/Projects/raw_images/
# Data format: 1 (DENSE)
# Output format: 2 (PPM)
# Output directory: /c/Projects/output_ppm/
```

**Result:** All .raw files converted to PPM format in `output_ppm/`

---

### Example 3: Convert Sparse Format to Dense BMP

```bash
python image_header_generator.py
# Select: 1 (Interactive)
# Input: /c/Projects/sparse_images/img_0002_800_600.raw
# Data format: 2 (SPARSE)
# Output format: 1 (BMP)
```

**Result:** Sparse data is converted to dense and BMP header is added

---

## Troubleshooting

### Issue: "File not found" Error

**Cause:** Path doesn't exist or is incorrectly formatted

**Solutions:**
- Use absolute paths: `/c/Projects/file.raw`
- For Windows paths, Git Bash converts `C:\` to `/c/`
- Check that the file extension is `.raw`
- Use `ls` command to verify file exists:
  ```bash
  ls -la /c/Projects/raw_images/
  ```

---

### Issue: "Could not parse filename"

**Cause:** Filename doesn't match `img_<sequence>_<width>_<height>[_<timestamp>_<trigger_code>].raw` pattern

**Solutions:**
- Rename file to match the pattern
- Or manually enter width/height when prompted
- The script accepts optional timestamp and context code suffixes - they are ignored during parsing

**Valid Format Examples:**
- Basic: `img_0001_800_600.raw` ✓
- With context: `img_0001_800_600_08Dec2025_09_39_43_PD.raw` ✓
- With RED Key trigger: `img_0001_800_600_08Dec2025_10_20_15_KD.raw` ✓
- With full screen dump: `img_0001_800_600_08Dec2025_11_05_00_FS.raw` ✓
- With compaction: `img_0001_800_600_08Dec2025_12_30_45_BCP.raw` ✓

**Invalid Format Examples:**
- Wrong prefix: `image_0001_800_600.raw` ✗
- Missing sequence: `img_800_600.raw` ✗
- Wrong extension: `img_0001_800_600.txt` ✗
- Wrong code format: `img_0001_800_600_08Dec2025_INVALID.raw` ✗ (but will still parse width/height)

**Example fix:**
```bash
# Before: myimage_800_600.raw
# After: img_0001_800_600.raw
cd /c/Projects
mv myimage_800_600.raw img_0001_800_600.raw

# Or with context (timestamp and trigger code):
# Before: screen_dump.raw
# After: img_0001_800_600_08Dec2025_09_39_43_PD.raw
mv screen_dump.raw img_0001_800_600_08Dec2025_09_39_43_PD.raw
```

---

### Issue: "Error parsing sparse format"

**Cause:** File is not actually in sparse format, or data is corrupted

**Solutions:**
- Verify data format selection is correct
- Check if file should use DENSE format instead
- Verify raw data file is not corrupted

---

### Issue: Python Not Found

**Cause:** Python not installed or not in PATH

**Solutions:**
```bash
# Check Python installation
python --version

# If not found, install Python from:
# https://www.python.org/downloads/

# Or use Python from Anaconda/Miniconda:
# https://www.anaconda.com/download
```

---

### Issue: Permission Denied

**Cause:** Read/write permissions on input or output files

**Solutions:**
```bash
# Check file permissions
ls -la /c/Projects/raw_images/img_0001_640_480.raw

# Change permissions (Linux/Git Bash)
chmod 644 /c/Projects/raw_images/img_0001_640_480.raw
chmod 755 /c/Projects/output/
```

---

## Configuration Summary

| Setting | Default | Options |
|---------|---------|---------|
| Input Mode | Interactive | Interactive (1), Batch (2) |
| Data Format | DENSE | DENSE (1), SPARSE (2) |
| Color Format | RGBA | RGB, RGBA, ARGB, BGRA, GRAY |
| Byte Order | Little-endian | Little-endian, Big-endian |
| Output Format | BMP | BMP (1), PPM (2), RAW_CUSTOM (3) |

---

## Script Output Interpretation

### Success Output
```
✓ Successfully created: /path/to/output.bmp
  Format: BMP
  Data Format: DENSE
  Dimensions: 640x480
  Bytes Per Pixel: 4
  Color Format: RGBA
  File size: 1228968 bytes
  Header size: 54 bytes
  Bitmap data size: 1228800 bytes
```

- ✓ indicates successful operation
- All metadata is shown for verification

### Error Output
```
✗ File not found: /path/to/file.raw
✗ Error: [error message]
```

- ✗ indicates failure
- Error message describes the problem

---

## Advanced Usage

### Processing with Custom Scripts

You can import the module in your own Python scripts:

```python
from image_header_generator import ImageHeaderGenerator, ImageFormat, ColorFormat

# Create generator
gen = ImageHeaderGenerator(width=640, height=480, bpp=4, 
                          color_format=ColorFormat.RGBA, 
                          byte_order='little')

# Process file
gen.add_header_to_file('input.raw', 'output.bmp', 
                       format_type=ImageFormat.BMP)
```

---

## Performance Notes

- **Small files** (<10MB): Processing time < 1 second
- **Large files** (>100MB): Processing time depends on disk I/O
- **Batch mode:** Processing speed is linear with number of files
- **Sparse format:** Conversion overhead depends on number of chunks

---

## Support & Debugging

For detailed debugging, check the printed output:

1. **File Parsing Phase:**
   - Filename regex matching results
   - Dimension extraction confirmation

2. **Data Conversion Phase** (if SPARSE):
   - Number of chunks detected
   - Offset and size of each chunk
   - Successful deserialization message

3. **Header Generation Phase:**
   - Header type and size
   - Format-specific details

4. **File Writing Phase:**
   - Final file size
   - Header and bitmap data sizes

---

## Additional Resources

- **Python Documentation:** https://docs.python.org/3/
- **BMP Format:** https://en.wikipedia.org/wiki/BMP_file_format
- **PPM Format:** http://netpbm.sourceforge.net/doc/ppm.html
- **Git Bash Documentation:** https://git-scm.com/book/en/v2/Appendix-A:-Git-in-Other-Environments-Git-in-Bash

---

## Version Information

- **Script Version:** 1.0
- **Python Required:** 3.6+
- **Last Updated:** November 28, 2025
- **Platform:** Windows with Git Bash
