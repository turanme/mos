# GitHub Setup Guide for ASCII-OS

## Problem: GitHub Repository Not Building

If your repository at `https://github.com/turanmertkaraca-bit/Asimpleahhos` isn't working, follow these steps to fix it.

---

## 🔍 Common Issues & Solutions

### Issue 1: Repository is Empty or Files Not Uploaded

**Check if this is the problem:**
- Visit your repo, do you see the files? (README.md, Makefile, src/main.c, etc.)
- If not, the files weren't uploaded properly

**Solution:**
```bash
# 1. Extract the tarball
tar -xzf uefi-ascii-os.tar.gz
cd uefi-ascii-os

# 2. Initialize git (if not already done)
git init

# 3. Add all files
git add .

# 4. Commit
git commit -m "Initial commit - ASCII-OS with draggable windows"

# 5. Add your GitHub remote
git remote add origin https://github.com/turanmertkaraca-bit/Asimpleahhos.git

# 6. Push to GitHub
git branch -M main
git push -u origin main --force
```

---

### Issue 2: .github Folder Not Uploaded

Git ignores `.github` by default in some setups.

**Solution:**
```bash
# Make sure .github folder is added
git add -f .github/
git add -f .github/workflows/
git add -f .github/workflows/build.yml
git commit -m "Add GitHub Actions workflow"
git push
```

---

### Issue 3: GitHub Actions Not Enabled

**Check:**
1. Go to your repo on GitHub
2. Click "Actions" tab
3. If it says "Actions disabled", click "Enable Actions"

**Enable Actions:**
1. Go to repo Settings
2. Scroll to "Actions" → "General"
3. Under "Actions permissions", select "Allow all actions"
4. Click "Save"

---

### Issue 4: Build Fails with "CRT0 not found"

This was the original error you showed in your screenshot.

**The Fix:**
The new Makefile and workflow should handle this, but if it still fails:

**Check the workflow file:**
```yaml
# In .github/workflows/build.yml
# Make sure this line exists:
- name: Build BOOTIA32.EFI
  run: |
    make GNUEFI_LIBDIR=/usr/lib GNUEFI_INCDIR=/usr/include/efi
```

**If workflow is missing this, update it:**
```bash
# Edit the workflow file
nano .github/workflows/build.yml

# Add the GNUEFI_LIBDIR=/usr/lib to the make command
# Save and push
git add .github/workflows/build.yml
git commit -m "Fix build paths for GitHub Actions"
git push
```

---

### Issue 5: Workflow File Has Wrong Branch Name

**Problem:** Workflow only triggers on `main` or `develop`, but your branch is `master`

**Check your branch:**
```bash
git branch
```

**Solution A - Rename branch to main:**
```bash
git branch -M main
git push -u origin main
```

**Solution B - Update workflow to match your branch:**
Edit `.github/workflows/build.yml`:
```yaml
on:
  push:
    branches: [ main, master, develop ]  # Add your branch name here
  pull_request:
    branches: [ main, master ]
```

---

## 📋 Complete Fresh Setup (Step-by-Step)

If nothing works, start fresh:

### Step 1: Prepare Local Repository
```bash
# Extract the tarball
tar -xzf uefi-ascii-os.tar.gz
cd uefi-ascii-os

# Verify all files are present
ls -la
# You should see: .github/, src/, tools/, examples/, README.md, Makefile, etc.

# Check the .github folder specifically
ls -la .github/workflows/
# You should see: build.yml
```

### Step 2: Initialize Git
```bash
# Initialize if not already done
git init

# Check current branch name
git branch

# If not on 'main', rename it
git branch -M main
```

### Step 3: Configure Git (if needed)
```bash
git config user.name "Your Name"
git config user.email "your-email@example.com"
```

### Step 4: Add All Files
```bash
# Add everything
git add .

# Verify .github was added
git status | grep .github
# Should show: new file: .github/workflows/build.yml

# If .github is missing:
git add -f .github/
git add -f .github/workflows/build.yml
```

### Step 5: Commit
```bash
git commit -m "Add ASCII-OS with desktop features and GitHub Actions"
```

### Step 6: Push to GitHub
```bash
# If this is your first push
git remote add origin https://github.com/turanmertkaraca-bit/Asimpleahhos.git
git push -u origin main --force

# If you've already set up the remote
git push origin main --force
```

### Step 7: Enable Actions on GitHub
1. Go to: https://github.com/turanmertkaraca-bit/Asimpleahhos
2. Click "Actions" tab
3. If disabled, click "I understand my workflows, go ahead and enable them"
4. Click on "Build ASCII-OS" workflow
5. You should see it running or completed

---

## 🧪 Testing the Build Locally First

Before pushing to GitHub, test the build locally:

```bash
# Install dependencies
sudo apt update
sudo apt install -y build-essential gnu-efi gcc-multilib xorriso

# Try to build
make clean
make

# If it succeeds locally, it should succeed on GitHub
# If it fails, you'll see the exact error
```

**Common local build errors:**

**Error: "CRT0 object not found"**
```bash
# Install gnu-efi
sudo apt install gnu-efi

# Try with explicit paths
make GNUEFI_LIBDIR=/usr/lib GNUEFI_INCDIR=/usr/include/efi
```

**Error: "32-bit compiler not available"**
```bash
# Install 32-bit support
sudo apt install gcc-multilib
```

---

## 🔬 Debugging GitHub Actions

### View Build Logs
1. Go to your repo on GitHub
2. Click "Actions" tab
3. Click on the latest workflow run
4. Click on "build" job
5. Expand the failed step to see error messages

### Common Errors in Actions:

**"Please install gnu-efi package"**
- The workflow should install it, but check the "Install dependencies" step succeeded

**"ERROR: CRT0 object not found"**
- Make sure the Makefile has the updated path detection
- Check that the build command includes `GNUEFI_LIBDIR=/usr/lib`

**"No such file or directory: src/main.c"**
- Files weren't uploaded properly
- Re-push with `git add .` and `git push --force`

---

## 📁 Required File Structure

Your repository MUST have this structure:

```
Asimpleahhos/
├── .github/
│   └── workflows/
│       └── build.yml          ← CRITICAL - This makes Actions work
├── .gitignore
├── CONTRIBUTING.md
├── IMPROVEMENTS.md
├── LICENSE
├── Makefile                   ← CRITICAL - Build instructions
├── PROJECT_SUMMARY.md
├── QUICKSTART.md
├── README.md
├── UI_PREVIEW.md
├── examples/
│   └── run_qemu_uefi32.sh
├── src/
│   └── main.c                 ← CRITICAL - The actual code
├── tools/
│   └── make_iso_uefi32.sh
└── test.sh
```

**Verify this structure:**
```bash
# In your local repo
find . -name "*.yml" -o -name "*.c" -o -name "Makefile" | sort
```

Should show:
```
./.github/workflows/build.yml
./Makefile
./src/main.c
```

---

## 🎯 Quick Diagnosis Checklist

Run through this checklist:

- [ ] Repository has files visible on GitHub
- [ ] `.github/workflows/build.yml` exists in repo
- [ ] Actions are enabled in repo settings
- [ ] Latest commit triggered a workflow run
- [ ] Workflow shows in "Actions" tab
- [ ] Build logs are accessible
- [ ] Local build works with `make`

**If all checked and still fails:**
- Check the Actions tab for specific error
- Look at the build logs (expand all steps)
- Copy the error message and we can fix it

---

## 🆘 Still Not Working?

### Option 1: Create New Repository
Sometimes it's easier to start fresh:

1. Create a new repo on GitHub (different name)
2. Extract the tarball
3. Follow "Complete Fresh Setup" above
4. Push to the new repo

### Option 2: Manual Build (Skip Actions)
You can build locally and upload the artifacts:

```bash
# Build locally
make
./tools/make_iso_uefi32.sh out/BOOTIA32.EFI out/ascii-os.iso

# Upload to GitHub Releases manually:
# 1. Go to your repo
# 2. Click "Releases" → "Create a new release"
# 3. Upload BOOTIA32.EFI and ascii-os.iso
```

### Option 3: Check Repository Privacy
If the repository is private and Actions are disabled for private repos:
- Go to Settings → Actions → General
- Enable Actions for private repositories

---

## 📞 Getting Help

**If you share:**
1. Link to your GitHub Actions run (the failed one)
2. Screenshot of the error in Actions
3. Output of `git status` locally

We can diagnose the exact issue!

**Common solutions summary:**
- 90% of issues: Files not uploaded → Re-push with `git add . && git push --force`
- 8% of issues: Actions not enabled → Enable in Settings
- 2% of issues: Wrong branch name → Update workflow or rename branch

---

## ✅ Success Indicators

You'll know it's working when:

1. ✅ Actions tab shows "Build ASCII-OS" workflow
2. ✅ Latest run has green checkmark ✓
3. ✅ Artifacts section shows `ascii-os-build.zip`
4. ✅ You can download BOOTIA32.EFI and ascii-os.iso
5. ✅ Badge at top of README shows "passing"

---

## 🎉 After It Works

Once the build succeeds:

1. Download artifacts from Actions tab
2. Flash `ascii-os.iso` to USB with Rufus
3. Boot and enjoy your draggable-window ASCII desktop!

**Add a status badge to your README:**
```markdown
![Build Status](https://github.com/turanmertkaraca-bit/Asimpleahhos/workflows/Build%20ASCII-OS/badge.svg)
```

Good luck! 🚀
