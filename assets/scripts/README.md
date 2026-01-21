# User Scripts Directory

This directory contains user scripts that are compiled as DLLs (Windows) or shared libraries (Linux/macOS) and loaded dynamically by the engine at runtime.

## How It Works

1. **Compilation**: User scripts are compiled separately from the engine as DLLs/shared libraries
2. **Loading**: The engine automatically discovers and loads all DLLs in this directory at startup
3. **Registration**: Each DLL exports a `RegisterScripts` function that registers script types with the engine
4. **Usage**: Scripts can be attached to GameObjects via ScriptComponent, just like built-in scripts

## Creating a New Script

### Step 1: Create Script Files

Create a header (`.h`) and implementation (`.cpp`) file for your script:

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
    void MyScript::OnStart() { }
    void MyScript::OnUpdate(float deltaTime) { }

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

1. Copy `CMakeLists.txt.template` to `CMakeLists.txt` in this directory
2. Update the template to include your script files
3. Build the user scripts DLL

### Step 3: Build

From your build directory:
```bash
cmake --build . --target UserScripts
```

The DLL will be placed in `assets/scripts/` and automatically loaded by the engine.

## Example Scripts

- **RotateScript**: A working example that rotates GameObjects around the Y axis. This was converted from a built-in script to demonstrate the dynamic loading system.
- **ExampleUserScript**: A simple example that moves GameObjects forward along the Z axis.

Both scripts demonstrate the complete pattern for creating user scripts.

## Important Notes

- **Include Path**: Use `#include "UserScriptInterface.h"` to access engine types
- **Namespace**: Scripts must be in the `ENGINE` namespace
- **Export Function**: Every DLL must export `extern "C" void RegisterScripts(ScriptRegistry*)`
- **Hot Reloading**: During development, you can rebuild the DLL and reload it without restarting the engine (future feature)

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
