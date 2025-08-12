# anyClick Windows Build - Quick Start

## 🚀 **Quick Build (3 Steps)**

### **Step 1: Setup Environment**
```cmd
scripts\setup_windows_env.bat
```
This script will:
- ✅ Auto-detect Qt installation
- ✅ Set QT_DIR environment variable
- ✅ Verify Visual Studio, CMake, OpenSSL
- ✅ Guide you through any missing components

### **Step 2: Build Application**
```cmd
scripts\build_windows_enhanced.bat
```
This script will:
- ✅ Check all prerequisites
- ✅ Configure with CMake
- ✅ Build the project
- ✅ Create executable at `build\src\ui\qt\anyclick_gui.exe`

### **Step 3: Package & Test**
```cmd
scripts\package_windows_portable.bat
```
This script will:
- ✅ Bundle Qt dependencies
- ✅ Copy OpenSSL DLLs
- ✅ Create portable ZIP: `build\anyClick-windows-portable.zip`

## 📋 **Prerequisites (Install Once)**

1. **Visual Studio 2022 Community** - [Download](https://visualstudio.microsoft.com/downloads/)
   - Choose "Desktop development with C++"
   - Include MSVC v143 compiler and Windows SDK

2. **Qt 6.6.3 for MSVC 2022** - [Download](https://www.qt.io/download-qt-installer)
   - Choose MSVC 2022 64-bit version
   - Install to default location

3. **CMake 3.20+** - [Download](https://cmake.org/download/)
   - Add to PATH during installation

4. **OpenSSL Win64** - [Download](https://slproweb.com/products/Win32OpenSSL.html)
   - Choose Win64 version, install to default location

## 🔧 **Alternative Build Methods**

### **PowerShell Build**
```powershell
scripts\build_windows.ps1
```

### **Manual Build**
```cmd
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="%QT_DIR%" -DCMAKE_GENERATOR="Visual Studio 17 2022" -DCMAKE_GENERATOR_PLATFORM=x64
cmake --build build --config Release --parallel
```

## 🐛 **Troubleshooting**

### **"Visual Studio compiler not found"**
Run from Visual Studio Developer Command Prompt:
```cmd
"C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
```

### **"Qt installation not found"**
Set environment variable:
```cmd
set QT_DIR=C:\Qt\6.6.3\msvc2022_64
```

### **"CMake configuration failed"**
- Verify Qt installation path
- Check Visual Studio installation
- Ensure Windows SDK is installed

## 📁 **Build Output**

- **Executable**: `build\src\ui\qt\anyclick_gui.exe`
- **Portable Package**: `build\anyClick-windows-portable.zip`
- **Test Command**: `build\src\ui\qt\anyclick_gui.exe`

## 📚 **Detailed Documentation**

- **Full Guide**: [WINDOWS_BUILD_GUIDE.md](WINDOWS_BUILD_GUIDE.md)
- **Build Instructions**: [BUILD_INSTRUCTIONS.md](BUILD_INSTRUCTIONS.md)

## 🎯 **What You Get**

After successful build and packaging:
- ✅ Self-contained Windows executable
- ✅ All Qt dependencies bundled
- ✅ OpenSSL libraries included
- ✅ Portable ZIP for easy distribution
- ✅ No installation required for end users

## 🚨 **Important Notes**

- **Run as Administrator**: Some operations require admin privileges
- **Visual Studio**: Use Developer Command Prompt for best results
- **Qt Version**: Must be MSVC 2022 64-bit version
- **Environment**: Close/reopen command prompts after setting QT_DIR

---

**Need Help?** Check the detailed [WINDOWS_BUILD_GUIDE.md](WINDOWS_BUILD_GUIDE.md) for comprehensive troubleshooting and advanced options.
