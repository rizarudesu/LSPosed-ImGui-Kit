/*
 * Copyright (c) 2026 Rizaru-Riralabs (https://github.com/rizarudesu/LSPosed-ImGui-Kit)
 * SPDX-License-Identifier: MIT
 */

#pragma once

// C++ headers
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cinttypes>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <limits>
#include <mutex>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

// C / Android headers
#include <EGL/egl.h>
#include <GLES2/gl2.h>
#include <android/input.h>
#include <android/keycodes.h>
#include <android/log.h>
#include <dirent.h>
#include <dlfcn.h>
#include <fcntl.h>
#include <jni.h>
#include <pthread.h>
#include <sys/stat.h>
#include <sys/system_properties.h>
#include <unistd.h>

// External libraries
#include <dobby.h>
#include <KittyInclude.hpp>
#include <KittyMemory.hpp>
#include <KittyScanner.hpp>
#include <MemoryPatch.hpp>
#include <imgui.h>
#include <imgui_internal.h>
#include <imgui_impl_android.h>
#include <imgui_impl_opengl3.h>

// Internal headers
#include "log.h"
#include "ptr.h"
#include "input.h"
#include "Misc.h"
#include "JNIStuff.h"
#include "GameValues.h"
#include "Pointers.h"
#include "Patches.h"
#include "Hooks.h"
#include "../Menu.h"
