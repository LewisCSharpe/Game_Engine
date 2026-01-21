# Dynamic Script Loading System

## Overview

The engine now supports **dynamic script loading** similar to Unity's script system. User scripts can be compiled separately as DLLs (Windows) or shared libraries (Linux/macOS) and loaded at runtime without recompiling the entire engine.

## Architecture

### How It Works

1. **Built-in Scripts**: Scripts in `src/scripts/` are compiled directly into the engine (if any exist)
2. **User Scripts**: Scripts in `assets/scripts/` are compiled as separate DLLs and loaded dynamically
3. **Registration**: Both types register with `ScriptRegistry` and work identically from the user's perspective

### Components

- **ScriptLoader**: Discovers and loads script DLLs from `assets/scripts/`
- **ScriptRegistry**: Manages all registered scripts (both built-in and dynamic)
- **UserScriptInterface.h**: Header file that user scripts include to access engine types

## Setting Up User Scripts

### Step 1: Create Your Script

Create your script files in `assets/scripts/`:

**MyScript.h:**
```cpp
#pragma once
#include "UserScriptInterface.h"

namespace ENGINE
{
    class MyScript : public Script
    {
    public:
        virtual void OnStart() override;
        virtual void OnUpdate(float deltaTime) override;
    };
}
```

**MyScript.cpp:**
```cpp
#include "MyScript.h"
#include "GameObject.h"
#include "TransformComponent.h"

namespace ENGINE
{
    void MyScript::OnStart() 
    {
        // Initialization code
    }

    void MyScript::OnUpdate(float deltaTime) 
    {
        // Update code
    }

    // REQUIRED: Export this function for DLL loading
    extern "C" void RegisterScripts(ScriptRegistry* registry)
    {
        registry->RegisterScript("MyScript", []() {
            return std::make_shared<MyScript>();
        });
    }
}
```

### Step 2: Set Up CMake

1. Copy `assets/scripts/CMakeLists.txt.template` to `assets/scripts/CMakeLists.txt`
2. The template is already configured - no changes needed unless you have custom dependencies

### Step 3: Add to Main CMakeLists.txt

Add this to your root `CMakeLists.txt` (after `add_subdirectory(src)`):

```cmake
# Add user scripts subdirectory (optional - can build separately)
option(BUILD_USER_SCRIPTS "Build user scripts as DLLs" ON)
if(BUILD_USER_SCRIPTS)
    add_subdirectory(assets/scripts)
endif()
```

### Step 4: Build

**Option A: Build with Engine**
```bash
cmake --build . --target UserScripts
```

**Option B: Build Separately**
```bash
cd assets/scripts
mkdir build
cd build
cmake ..
cmake --build .
```

The DLL will be placed in `assets/scripts/` and automatically loaded by the engine at startup.

## Usage in Editor/Game

Once loaded, user scripts appear in the script dropdown just like built-in scripts:

1. Select a GameObject in the editor
2. Add a ScriptComponent
3. Choose your script from the dropdown (e.g., "MyScript")
4. The script will execute just like built-in scripts

## File Structure

```
Game_Engine/
├── src/
│   └── scripts/
│       ├── Script.h              # Base script class
│       ├── ScriptRegistry.h      # Script registration system
│       ├── ScriptLoader.h        # DLL loading system
│       └── UserScriptInterface.h # Interface for user scripts
│
└── assets/
    └── scripts/
        ├── CMakeLists.txt        # Build configuration (copy from template)
        ├── UserScriptInterface.h # Copy of interface header
        ├── MyScript.h            # Your script header
        ├── MyScript.cpp         # Your script implementation
        └── MyScript.dll          # Compiled DLL (output)
```

## Important Notes

### Required Export Function

Every user script DLL **must** export this function:

```cpp
extern "C" void RegisterScripts(ScriptRegistry* registry)
{
    // Register all script types in this DLL
    registry->RegisterScript("ScriptName", []() {
        return std::make_shared<ScriptName>();
    });
}
```

### Include Paths

- Use `#include "UserScriptInterface.h"` to access engine types
- This header is available in `assets/scripts/` for easy inclusion
- All engine headers are accessible via the CMake include paths

### Namespace

- Scripts must be in the `ENGINE` namespace
- This matches the engine's namespace structure

### Hot Reloading (Future)

Currently, scripts are loaded once at startup. Future enhancements could include:
- Hot-reloading during development
- Script compilation from the editor
- Runtime script validation

## Troubleshooting

### DLL Not Loading

1. **Check DLL exists**: Verify the DLL is in `assets/scripts/`
2. **Check exports**: Ensure `RegisterScripts` is exported (use `dumpbin /exports` on Windows)
3. **Check dependencies**: Ensure all DLL dependencies are available (e.g., engine DLLs if using shared libraries)

### Script Not Appearing

1. **Check registration**: Verify `RegisterScripts` is called and registers the script
2. **Check name**: Ensure script name matches what you're looking for
3. **Check console**: Look for registration messages in the console output

### Compilation Errors

1. **Include paths**: Verify CMakeLists.txt has correct include paths
2. **Engine headers**: Ensure you can access engine headers (check `#include` statements)
3. **C++ standard**: Ensure C++17 is enabled

## Example

See `assets/scripts/ExampleUserScript.h` and `ExampleUserScript.cpp` for a complete working example.

## Benefits

✅ **No Engine Recompilation**: Add scripts without rebuilding the engine  
✅ **Faster Iteration**: Compile only your scripts during development  
✅ **Modular Design**: Scripts are separate from engine code  
✅ **Unity-like Workflow**: Familiar development experience  
✅ **Runtime Loading**: Scripts loaded dynamically at startup  

## Limitations

- Scripts must be C++ (not a scripting language like Lua)
- DLL dependencies must be available at runtime
- Hot-reloading not yet implemented (requires restart)
- Cross-platform: Currently optimized for Windows (DLL), Linux/macOS support included but may need testing
