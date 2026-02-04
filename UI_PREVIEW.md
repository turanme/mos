# ASCII-OS UI Preview

## Modern GNOME-Inspired Interface

ASCII-OS now features a completely redesigned interface inspired by GNOME desktop environment, using only ASCII/Unicode characters.

### Interface Elements

#### Top Bar (Row 0)
```
■ Activities                    ASCII-OS                    ♫ ☼ 14:30 ⚡
```
- **Left**: Activities button with square icon (like GNOME)
- **Center**: Application name
- **Right**: System tray icons (volume, network, time, power)
- **Color**: White text on black background (dark theme)

#### Application Grid (Main Window)
```
╔══════════════════════════════════════╗
║ Applications                 ○ □ ✕ ║
╠══════════════════════════════════════╣
║                                      ║
║      ✎ Notepad      Σ Calculator    ║
║                                      ║
║                                      ║
║      ☰ Editor       ● Donut         ║
║                                      ║
║                                      ║
║      ⛔ Quit                         ║
║                                      ║
╚══════════════════════════════════════╝
```
- **Modern flat design** with double-line borders
- **Window controls** in title bar (minimize, maximize, close)
- **Drop shadow** effect (using shade characters)
- **Colorful icons** for each application
- **Grid layout** resembling GNOME's app overview

#### Dock (Bottom Bar - Row 24)
```
◦◦ |  ✎  |  Σ  |  ☰  |  ●  |  ⛔  |              Use mouse to click
```
- **Dark background** (GNOME-style dock)
- **Colorful icons** with separators
- **Grid button** on far left (◦◦)
- **Hint text** on right
- **Icons**: 
  - ✎ (Pencil) = Notepad - Yellow
  - Σ (Sigma) = Calculator - Cyan
  - ☰ (Menu) = Editor - Green
  - ● (Dot) = Donut - Magenta
  - ⛔ (No Entry) = Quit - Red

### Mouse Pointer

When mouse is detected:
```
▶   (Right-pointing triangle)
```

When using keyboard:
```
+   (Crosshair)
```

### Window Example (Notepad)

```
╔═════════════════════════════════════════════════════════════╗
║ Notepad                                          ○ □ ✕     ║
╠═════════════════════════════════════════════════════════════╣
║                                                             ║
║  Hello World!                                               ║
║  This is ASCII-OS with a modern interface.                 ║
║  ▶                                                          ║
║                                                             ║
║                                                             ║
║                                                             ║
║                                                             ║
║                                                             ║
║                                                             ║
║                                                             ║
║                                                             ║
║                                                             ║
║                                                             ║
║                                                             ║
╚═════════════════════════════════════════════════════════════╝
                  Type text. F2=Save, ESC=Exit
░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░
```

Note the shadow effect (░ characters) on right and bottom edges.

## Color Scheme

### Top Bar
- Background: Black (EFI_BLACK)
- Text: White/Light Gray (EFI_WHITE / EFI_LIGHTGRAY)

### Windows
- Background: Blue (EFI_BLUE) - like GNOME's default accent
- Text: White (EFI_WHITE)
- Title: Yellow (EFI_YELLOW)
- Controls: Light Gray (EFI_LIGHTGRAY)

### Dock
- Background: Dark Gray (EFI_DARKGRAY)
- Icons: 
  - Notepad: Yellow (EFI_YELLOW)
  - Calculator: Cyan (EFI_CYAN)
  - Editor: Green (EFI_GREEN)
  - Donut: Magenta (EFI_MAGENTA)
  - Quit: Light Red (EFI_LIGHTRED)
- Text: White (EFI_WHITE)

### Mouse Pointer
- White on black (EFI_WHITE on EFI_BLACK)

## Unicode Characters Used

### Box Drawing
- `╔` `╗` `╚` `╝` - Double line corners
- `═` - Double horizontal line
- `║` - Double vertical line
- `╠` `╣` - Double line T-junctions

### Icons
- `■` `◦` - Square/dot for Activities and grid
- `✎` - Pencil (Notepad)
- `Σ` - Sigma (Calculator)
- `☰` - Hamburger menu (Editor)
- `●` - Filled circle (Donut)
- `⛔` - No entry sign (Quit)
- `○` - Circle (Minimize)
- `□` - Square (Maximize)
- `✕` - X (Close)
- `♫` - Music note (Volume)
- `☼` - Sun (Network/Brightness)
- `⚡` - Lightning (Power)
- `▶` - Right pointer (Mouse cursor)

### Shadow
- `░` - Light shade (shadow effect)
- `▒` - Medium shade

## Interaction Design

### Click Targets

Mouse clicks are detected in these areas:

1. **Dock Icons** (row 24):
   - X positions: 15-16 (Notepad), 19-20 (Calc), 23-24 (Editor), 27-28 (Donut), 31-32 (Quit)

2. **App Grid** (center window):
   - Notepad: rows 8, columns 24-33
   - Calculator: row 8, columns 44-55
   - Editor: row 11, columns 24-31
   - Donut: row 11, columns 44-51
   - Quit: row 14, columns 24-29

3. **Keyboard Shortcuts** (always available):
   - N, C, E, D, Q (case insensitive)

### Mouse Features

- **Auto-detection**: Checks for `EFI_SIMPLE_POINTER_PROTOCOL` on boot
- **Smooth movement**: Polls mouse state every 50ms
- **Click detection**: Tracks left button state changes
- **Boundary clamping**: Cursor stays within screen (0-79, 1-24)
- **Keyboard fallback**: Arrow keys work if no mouse

### Visual Feedback

- Pointer changes based on input method (▶ for mouse, + for keyboard)
- Icons are color-coded for easy identification
- Window controls provide familiar UI patterns
- Hover states could be added (currently click-only)

## Design Philosophy

This interface combines:

1. **GNOME's modern aesthetics**:
   - Dark top bar
   - Flat window design
   - Centered app grid
   - Dock at bottom
   - System tray icons

2. **ASCII art constraints**:
   - Text-mode only (80x25)
   - Unicode box-drawing characters
   - UEFI color palette (16 colors)
   - Character-cell precision

3. **TempleOS inspiration**:
   - Direct UEFI environment
   - Simple, immediate interface
   - No bloat or complexity
   - Hackable single-file design

## Comparison: Old vs New

### Old Interface
```
╭──────────────────────────────────╮
│          Main Menu               │
├──────────────────────────────────┤
│  [N] Notepad                     │
│  [C] Calculator                  │
│  [E] Editor                      │
│  [D] Donut Animation             │
│  [Q] Quit to Firmware            │
╰──────────────────────────────────╯

[N]otepad  [C]alc  [E]ditor  [D]onut  [Q]uit
```

### New Interface
```
■ Activities                    ASCII-OS                    ♫ ☼ 14:30 ⚡

╔══════════════════════════════════════╗
║ Applications                 ○ □ ✕ ║
╠══════════════════════════════════════╣
║                                      ║
║      ✎ Notepad      Σ Calculator    ║
║                                      ║
║      ☰ Editor       ● Donut         ║
║                                      ║
║      ⛔ Quit                         ║
║                                      ║
╚══════════════════════════════════════╝
                                       
Click an app or press N/C/E/D/Q

◦◦ |  ✎  |  Σ  |  ☰  |  ●  |  ⛔  |              Use mouse to click
```

Key improvements:
- Modern GNOME-style top bar with system icons
- Flat design with shadows
- Visual icons for each app
- Mouse pointer support
- Color-coded interface elements
- Professional window decorations
- Clickable dock at bottom

## Technical Notes

All of this is achieved using:
- Standard UEFI text console (no graphics mode)
- Unicode characters from the Basic Multilingual Plane
- UEFI's 16-color text attribute system
- Simple Pointer Protocol for mouse input
- Character-by-character screen drawing

The entire UI fits within the UEFI text console's limitations while providing a surprisingly modern and polished experience!
