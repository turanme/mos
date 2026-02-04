# ASCII-OS Quick Start Guide

Get up and running with ASCII-OS in 5 minutes!

## For the Impatient

```bash
# 1. Install dependencies (Ubuntu/Debian/WSL)
sudo apt update
sudo apt install -y build-essential gnu-efi gcc-multilib xorriso

# 2. Build
make

# 3. Create ISO
./tools/make_iso_uefi32.sh out/BOOTIA32.EFI out/ascii-os.iso

# 4. Test (optional - requires QEMU)
sudo apt install qemu-system-x86 ovmf
./examples/run_qemu_uefi32.sh out/ascii-os.iso
```

## What You Get

After building, you'll have:
- `out/BOOTIA32.EFI` - The bootable UEFI application
- `out/ascii-os.iso` - A bootable ISO image

## Using ASCII-OS

### Boot Options

**In QEMU (Testing):**
```bash
./examples/run_qemu_uefi32.sh out/ascii-os.iso
```

**On Real Hardware (Method 1 - Manual):**
1. Format USB drive as FAT32
2. Create directory: `/EFI/BOOT/`
3. Copy: `out/BOOTIA32.EFI` → `/EFI/BOOT/BOOTIA32.EFI`
4. Boot from USB (UEFI mode, Secure Boot disabled)

**On Real Hardware (Method 2 - Rufus on Windows):**
1. Download Rufus from https://rufus.ie/
2. Select your USB drive
3. Choose `ascii-os.iso` as boot selection
4. Set: GPT, UEFI (non CSM), FAT32
5. Click START and choose "DD Image mode"
6. Boot from USB (UEFI mode, Secure Boot disabled)

### Main Menu

When ASCII-OS boots, you'll see a modern GNOME-style interface:
- **Mouse Pointer** - Use your mouse to click apps (if detected)
- **Application Grid** - Click or press hotkeys
- **N** - Notepad (text editor)
- **C** - Calculator  
- **E** - Editor (edit sample.txt)
- **D** - Donut (ASCII animation)
- **Q** - Quit to firmware

### Controls

- **Mouse** - Click app icons to launch (if mouse detected)
- **Arrow Keys** - Move cursor (keyboard fallback)
- **N/C/E/D/Q** - Quick launch hotkeys

### In Applications

- **Arrow Keys** - Move cursor
- **F2** - Save file (in Notepad/Editor)
- **F3** - Reload file (in Editor)
- **ESC** - Return to main menu

## Troubleshooting

### Build Fails: "gnu-efi not found"
```bash
sudo apt install gnu-efi
```

### Build Fails: "32-bit compilation failed"
```bash
sudo apt install gcc-multilib
```

### QEMU Fails: "OVMF not found"
```bash
sudo apt install ovmf
# Note: 32-bit OVMF may not be available on all distros
# You can still test on real hardware
```

### Real Hardware Won't Boot
- Check: UEFI mode enabled (not Legacy/CSM)
- Check: Secure Boot disabled
- Check: File is at `/EFI/BOOT/BOOTIA32.EFI` on USB
- Check: USB is FAT32 formatted
- Note: 64-bit UEFI systems won't boot 32-bit applications

## Next Steps

- Read **README.md** for detailed documentation
- Read **CONTRIBUTING.md** to add your own applications
- Read **PROJECT_SUMMARY.md** for technical details

## System Requirements

**Build Host:**
- Linux (Ubuntu 20.04+, Debian 11+, or WSL2)
- ~100MB disk space
- Internet connection (for dependencies)

**Target System:**
- 32-bit UEFI firmware
- 512MB+ RAM recommended
- No OS installation required

## Key Files

```
uefi-ascii-os/
├── Makefile                   # Build system
├── src/main.c                 # All source code (single file)
├── tools/make_iso_uefi32.sh   # ISO creator
├── examples/run_qemu_uefi32.sh # QEMU launcher
└── out/                       # Build output
    ├── BOOTIA32.EFI           # ← Your UEFI app
    └── ascii-os.iso           # ← Bootable ISO
```

## Development

To modify ASCII-OS:

1. Edit `src/main.c`
2. Run `make`
3. Test in QEMU or real hardware

Example - Change the title:
```c
// In src/main.c, find:
SPrint(buf, sizeof(buf), L"ASCII-OS  \u2022  Activities  \u2022  Files  \u2022  Apps");

// Change to:
SPrint(buf, sizeof(buf), L"My Custom OS  \u2022  Menu  \u2022  Apps");
```

Then rebuild:
```bash
make clean
make
```

## Getting Help

- **Documentation**: See README.md
- **Examples**: Check CONTRIBUTING.md
- **Issues**: Report bugs on GitHub
- **UEFI Learning**: https://wiki.osdev.org/UEFI

## Success Criteria

You've successfully built ASCII-OS if:
- ✅ `make` completes without errors
- ✅ `out/BOOTIA32.EFI` file exists (~100KB)
- ✅ File boots in QEMU or on hardware
- ✅ Main menu appears with options N/C/E/D/Q
- ✅ Applications launch when you press keys

Happy hacking! 🚀
