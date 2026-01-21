#pragma once

/**
 * @file UserScriptInterface.h
 * @brief Interface header for user scripts compiled as DLLs
 * 
 * This header should be included by user scripts in assets/scripts.
 * It provides the necessary includes and defines the registration interface.
 * 
 * User scripts must:
 * 1. Include this header
 * 2. Inherit from ENGINE::Script
 * 3. Export a RegisterScripts function that registers their script types
 * 
 * Example:
 * 
 * #include "UserScriptInterface.h"
 * 
 * class MyScript : public ENGINE::Script
 * {
 *     void OnStart() override { }
 *     void OnUpdate(float deltaTime) override { }
 * };
 * 
 * extern "C" void RegisterScripts(ENGINE::ScriptRegistry* registry)
 * {
 *     registry->RegisterScript("MyScript", []() {
 *         return std::make_shared<MyScript>();
 *     });
 * }
 */

#include "Script.h"
#include "ScriptRegistry.h"
#include <memory>
#include <functional>

// This header is meant to be included by user scripts
// The engine will provide the necessary paths during compilation
