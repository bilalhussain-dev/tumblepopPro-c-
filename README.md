# 🎮 Tumble Pop Game - Complete Setup Guide

## 📋 Table of Contents
1. [System Requirements](#system-requirements)
2. [Installation Steps](#installation-steps)
3. [Project Structure](#project-structure)
4. [Compilation Instructions](#compilation-instructions)
5. [Running the Game](#running-the-game)
6. [Controls](#controls)
7. [Troubleshooting](#troubleshooting)
8. [Features & Concepts](#features--concepts)

---

## 💻 System Requirements

### Operating Systems Supported:
- Ubuntu/Debian Linux (Recommended)
- Windows 10/11 with MinGW
- Any Linux distribution with g++ and SFML

### Software Requirements:
- C++ Compiler (g++)
- SFML 2.5+ library
- Terminal/Command Prompt access

---

## 🔧 Installation Steps

### For Linux (Ubuntu/Debian)

#### Step 1: Update System
```bash
sudo apt-get update
```

#### Step 2: Install G++ Compiler
```bash
sudo apt-get install g++
```

Verify installation:
```bash
g++ --version
```
Expected output: `g++ (Ubuntu ...) version X.X.X`

#### Step 3: Install SFML Library
```bash
sudo apt-get install libsfml-dev
```

This installs:
- SFML Graphics
- SFML Audio
- SFML Window
- SFML System

#### Step 4: Verify SFML Installation
```bash
dpkg -l | grep sfml
```

---

### For Windows (MinGW)

#### Step 1: Install MinGW-w64

1. **Download MinGW-w64 Installer:**
   - Visit: https://sourceforge.net/projects/mingw-w64/
   - Download the installer (mingw-w64-install.exe)

2. **Run Installer with these settings:**
   - Version: Latest
   - Architecture: `x86_64` (64-bit)
   - Threads: `posix`
   - Exception: `seh`
   - Build revision: Latest

3. **Install Location:**
   - Default: `C:\Program Files\mingw-w64\`

4. **Add to System PATH:**
   - Right-click "This PC" → Properties
   - Click "Advanced system settings"
   - Click "Environment Variables"
   - Under "System variables", find "Path"
   - Click "Edit" → "New"
   - Add: `C:\Program Files\mingw-w64\x86_64-X.X.X-posix-seh-rt_vX-rev0\mingw64\bin`
   - Click "OK" on all windows

5. **Verify Installation:**
   ```cmd
   g++ --version
   ```

#### Step 2: Install SFML for Windows

1. **Download SFML:**
   - Visit: https://www.sfml-dev.org/download/sfml/2.5.1/
   - Download: "GCC 7.3.0 MinGW (DW2) - 64-bit" or matching your MinGW version

2. **Extract SFML:**
   - Extract to: `C:\SFML`
   - Your structure should be:
     ```
     C:\SFML\
     ├── bin\
     ├── include\
     └── lib\
     ```

3. **Copy DLL Files:**
   - Copy all `.dll` files from `C:\SFML\bin\` 
   - To your project folder (where your .cpp file is)

---

## 📁 Project Structure

Create this exact folder structure:

```
tumblepop_game/
│
├── tumblepop.cpp          ← Your main C++ code file
│
└── Data/                  ← Resources folder
    ├── bg.png             ← Background image (Image 1)
    ├── block1.png         ← Block texture (Image 2)
    ├── player.png         ← Player sprite (Image 6)
    └── mus.ogg            ← Background music file
```

### Step-by-Step Folder Setup:

1. **Create Main Folder:**
   ```bash
   mkdir ~/Desktop/tumblepop_game
   cd ~/Desktop/tumblepop_game
   ```

2. **Create Data Subfolder:**
   ```bash
   mkdir Data
   ```

3. **Copy Resources:**
   - Save Image 1 as `Data/bg.png`
   - Save Image 2 as `Data/block1.png`
   - Save Image 6 as `Data/player.png`
   - Copy `mus.ogg` to `Data/mus.ogg`

4. **Create Code File:**
   - Copy the complete code into `tumblepop.cpp`

---

## ⚙️ Compilation Instructions

### Linux Compilation

#### Method 1: Two-Step Compilation (Recommended)
```bash
# Step 1: Compile source to object file
g++ -c tumblepop.cpp

# Step 2: Link with SFML libraries
g++ tumblepop.o -o sfml-app -lsfml-graphics -lsfml-audio -lsfml-window -lsfml-system
```

#### Method 2: One-Step Compilation
```bash
g++ tumblepop.cpp -o sfml-app -lsfml-graphics -lsfml-audio -lsfml-window -lsfml-system
```

#### Expected Output:
```
(No output means successful compilation)
```

#### What the Flags Mean:
- `-c` : Compile only, don't link
- `-o` : Specify output file name
- `-lsfml-graphics` : Link SFML graphics library
- `-lsfml-audio` : Link SFML audio library
- `-lsfml-window` : Link SFML window library
- `-lsfml-system` : Link SFML system library

---

### Windows Compilation

#### Open Command Prompt in Project Folder:
```cmd
cd Desktop\tumblepop_game
```

#### Compile with SFML Paths:
```cmd
g++ -c tumblepop.cpp -I C:\SFML\include

g++ tumblepop.o -o sfml-app -L C:\SFML\lib -lsfml-graphics -lsfml-audio -lsfml-window -lsfml-system
```

#### What the Flags Mean:
- `-I C:\SFML\include` : Include SFML headers
- `-L C:\SFML\lib` : Look for SFML libraries here

---

## 🚀 Running the Game

### Linux:
```bash
./sfml-app
```

### Windows:
```cmd
sfml-app.exe
```

Or simply double-click `sfml-app.exe`

### Expected Startup Output:
```
=== PHASE 1 GAME STARTED ===
Total blocks in level: 47
Controls: Arrow Keys=Move, Space=Jump, R=Random Platform, S=Save, Esc=Quit
```

---

## 🎮 Controls

| Key | Action |
|-----|--------|
| **← →** | Move Left/Right |
| **Space** | Jump |
| **R** | Add Random Platform |
| **S** | Save Level to File |
| **Escape** | Quit Game |

---

## 🐛 Troubleshooting

### Problem 1: "g++: command not found"
**Solution:**
```bash
# Linux:
sudo apt-get install g++

# Windows: Add MinGW to PATH (see installation steps)
```

---

### Problem 2: "SFML/Graphics.hpp: No such file or directory"
**Linux Solution:**
```bash
sudo apt-get install libsfml-dev
```

**Windows Solution:**
- Check SFML is extracted to `C:\SFML`
- Verify include path: `-I C:\SFML\include`

---

### Problem 3: "undefined reference to `sf::..."
**Solution:**
Make sure you're linking all SFML libraries:
```bash
-lsfml-graphics -lsfml-audio -lsfml-window -lsfml-system
```

Order matters! Graphics before window before system.

---

### Problem 4: "ERROR: Cannot load Data/bg.png"
**Solution:**
- Verify folder structure matches [Project Structure](#project-structure)
- Check file names are exactly: `bg.png`, `block1.png`, `player.png`
- Ensure you're running from the `tumblepop_game` folder
- File names are case-sensitive on Linux!

---

### Problem 5: "WARNING: Cannot load Data/mus.ogg"
**Possible Causes:**
1. File is missing or misnamed
2. Audio codec not installed (Linux)

**Linux Solution:**
```bash
sudo apt-get install libvorbis-dev libogg-dev
```

**Note:** Game will run without music, this is just a warning.

---

### Problem 6: Windows - Missing DLL errors
**Error Message:**
```
sfml-graphics-2.dll not found
sfml-audio-2.dll not found
```

**Solution:**
Copy ALL `.dll` files from `C:\SFML\bin\` to your game folder:
- sfml-graphics-2.dll
- sfml-window-2.dll
- sfml-system-2.dll
- sfml-audio-2.dll
- openal32.dll

---

### Problem 7: Player Falls Through Floor
**Cause:** Level array not initialized properly

**Solution:**
The code already handles this. If you modified the code, ensure:
```cpp
create_level_platforms(lvl, HEIGHT, WIDTH);
```
is called before the game loop.

---

### Problem 8: Black Screen / Nothing Renders
**Checklist:**
- [ ] Background image loaded?
- [ ] Window created successfully?
- [ ] Resources in `Data/` folder?
- [ ] Running from correct directory?

**Debug Command:**
```bash
ls -la Data/
```
Should show all 4 files: bg.png, block1.png, player.png, mus.ogg

---

## 📚 Features & Concepts

### C++ Concepts Demonstrated:

| Concept | Location in Code | Example |
|---------|-----------------|---------|
| **Selections (if/else)** | Lines 38-42, 60-72, 115-123 | Collision detection, boundary checks |
| **Loops (for/while)** | Lines 31-44, 288-309 | Level rendering, game loop |
| **Arrays** | Throughout | 2D level grid: `char** lvl` |
| **Functions** | 11 functions | Modular code organization |
| **Pointers** | Lines 63-65, 145-157 | Dynamic memory, array access |
| **Bitwise Operations** | Lines 78-80, 86-92 | Movement direction flags |
| **rand()** | Lines 234-240 | Random platform generation |
| **File Handling** | Lines 196-223 | Save/load level data |

---

## 🎯 Testing Checklist

Before submitting, verify:

- [ ] Code compiles without errors
- [ ] Code compiles without warnings
- [ ] Game window opens
- [ ] Background image displays
- [ ] Player sprite visible
- [ ] Music plays (or warning shown)
- [ ] Player moves left/right with arrow keys
- [ ] Player jumps with spacebar
- [ ] Player has gravity (falls)
- [ ] Player lands on platforms
- [ ] Player cannot move through blocks
- [ ] Press 'R' adds random platform
- [ ] Press 'S' saves level file
- [ ] Press 'Escape' closes game cleanly
- [ ] No memory leaks (proper cleanup)

---

## 📦 Creating Submission Package

### Step 1: Clean Build Files (Optional)
```bash
rm *.o sfml-app level_saved.txt
```

### Step 2: Create ZIP Archive

**Linux:**
```bash
cd ~/Desktop
zip -r tumblepop_game.zip tumblepop_game/
```

**Windows:**
- Right-click `tumblepop_game` folder
- Select "Send to" → "Compressed (zipped) folder"

### Step 3: Verify ZIP Contents
Your ZIP should contain:
```
tumblepop_game.zip
├── tumblepop.cpp
├── README.md (this file)
└── Data/
    ├── bg.png
    ├── block1.png
    ├── player.png
    └── mus.ogg
```

**Do NOT include:**
- `.o` object files
- `sfml-app` executable
- `level_saved.txt` (generated file)

---

## 📝 Assignment Submission Checklist

- [ ] All required C++ concepts used
- [ ] Code compiles on both Linux and Windows
- [ ] Proper comments explaining each function
- [ ] No OOP/classes used (as per requirements)
- [ ] Only allowed SFML functions used
- [ ] Error handling for missing files
- [ ] Memory properly allocated and freed
- [ ] Game runs without crashes
- [ ] README.md included
- [ ] All resources in Data/ folder
- [ ] ZIP file created

---

## 🎓 Learning Outcomes

After completing this project, you should understand:

1. ✅ How to compile C++ programs with external libraries
2. ✅ Working with 2D arrays using pointers
3. ✅ Dynamic memory allocation and deallocation
4. ✅ File I/O operations (reading and writing)
5. ✅ Game loop structure and event handling
6. ✅ Basic physics (gravity, jumping)
7. ✅ Collision detection algorithms
8. ✅ Random number generation
9. ✅ Bitwise operations for flags
10. ✅ Modular programming with functions

---

## 📞 Quick Reference Commands

### Full Compilation (Copy-Paste Ready)

**Linux:**
```bash
cd ~/Desktop/tumblepop_game
g++ -c tumblepop.cpp
g++ tumblepop.o -o sfml-app -lsfml-graphics -lsfml-audio -lsfml-window -lsfml-system
./sfml-app
```

**Windows:**
```cmd
cd Desktop\tumblepop_game
g++ -c tumblepop.cpp -I C:\SFML\include
g++ tumblepop.o -o sfml-app -L C:\SFML\lib -lsfml-graphics -lsfml-audio -lsfml-window -lsfml-system
sfml-app.exe
```

---

## 🏆 Success Criteria

Your game is working correctly if:

1. ✅ Window opens showing background
2. ✅ Player sprite visible and animated position
3. ✅ Player responds to arrow key input
4. ✅ Player jumps when spacebar pressed
5. ✅ Player falls due to gravity
6. ✅ Player stands on platforms
7. ✅ Player cannot walk through blocks
8. ✅ Music plays in background
9. ✅ Random platforms can be added with 'R'
10. ✅ Level can be saved with 'S'

---

## 📄 Additional Notes

### Performance Tips:
- Game runs at 60 FPS (capped by `setFramerateLimit(60)`)
- VSync enabled to prevent screen tearing
- Optimized collision detection (only checks nearby cells)

### Extension Ideas (Phase 2):
- Add enemies (octopus sprites)
- Implement scoring system
- Add multiple levels
- Create power-ups
- Add player animations
- Implement sound effects

---

## 🙏 Credits

- **SFML Library:** https://www.sfml-dev.org/
- **Game Concept:** Tumble Pop (Inspired by classic arcade game)
- **Course:** C++ Programming Fundamentals

---

## 📧 Support

If you encounter issues not covered in this guide:

1. Check error messages carefully
2. Verify all installation steps completed
3. Ensure file/folder names match exactly
4. Try recompiling from scratch
5. Check SFML documentation: https://www.sfml-dev.org/documentation/

---

**Last Updated:** 01,December 2025  
**Version:** 1.0 - Phase 1  
**Tested On:** Ubuntu 22.04 LTS, Windows 10/11

---

## ✨ Good Luck!

You're now ready to compile and run your Tumble Pop game!

If everything works correctly, you should see the game window open with a beautiful background, platforms, and a character you can control. Press the arrow keys to move, spacebar to jump, and have fun testing your creation!

Remember: This is **Phase 1**. Phase 2 will add enemies, scoring, animations, and more advanced features!

🎮 **Happy Gaming!** 🎮