# User Scripts Directory

This directory contains user scripts that are compiled as DLLs and loaded dynamically by the engine at runtime.

## How It Works

1. **Compilation**: User scripts are compiled separately from the engine as DLLs
2. **Loading**: The engine automatically discovers and loads all DLLs in this directory at startup
3. **Registration**: Scripts auto-register themselves using the `REGISTER_USER_SCRIPT` macro
4. **Usage**: Scripts can be attached to GameObjects via ScriptComponent

## Creating a New Script

### Step 1: Create Script Files

Create a header (`.h`) and implementation (`.cpp`) file in this directory:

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
#include "UserScriptInterface.h"
#include "GameObject.h"
#include "TransformComponent.h"

namespace ENGINE
{
    void MyScript::OnStart() { }
    void MyScript::OnUpdate(float deltaTime) { }
}

// Auto-register this script (must be at global scope, outside namespace)
REGISTER_USER_SCRIPT(ENGINE::MyScript, "MyScript", MyScript)
```

### Step 2: Build

**During Development (with engine):**
- Build the engine normally - scripts compile automatically

**In Built Engine (standalone):**
1. Build the engine (sets up build files automatically)
2. Open Visual Studio → File → Open → CMake...
3. Navigate to: `out/build/x64-Debug/bin/assets/scripts/ScriptBuilding/`
4. Select `CMakeLists.txt`
5. Build → Build All (`Ctrl+Shift+B`)

## Important Notes

- **Include Path**: Use `#include "UserScriptInterface.h"` to access engine types
- **Namespace**: Scripts must be in the `ENGINE` namespace
- **Auto-Registration**: Use `REGISTER_USER_SCRIPT(ENGINE::MyScript, "MyScript", MyScript)` at global scope (outside namespace)
- **No Manual Registration**: You don't need to edit any registration files - just add the macro!
- **Auto-Discovery**: All `.cpp` files in this directory are automatically included - just add files and rebuild

## File Organization

- **Script files** (`.cpp`, `.h`) go directly in `assets/scripts/`
- **Build files** (CMakeLists.txt, RegisterScripts.cpp) are in `assets/scripts/ScriptBuilding/`
- **DLL output** goes to `assets/scripts/` (same directory as script files)

## Available Engine Components

User scripts can access:
- `GameObject` - The object the script is attached to
- `TransformComponent` - Position, rotation, scale
- `RenderComponent` - Mesh and material
- `CameraComponent` - Camera settings
- `PhysicsComponent` - Physics properties
- `InputComponent` - Input handling
- And more...

See the engine source code for available components and their APIs.
