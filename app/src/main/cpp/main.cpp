/*
 * Copyright (c) 2026 Rizaru-Riralabs (https://github.com/rizarudesu/LSPosed-ImGui-Kit)
 * SPDX-License-Identifier: MIT
 */

#include "includes.h"

namespace {
std::atomic<bool> g_hackThreadStarted{false};
EGLContext g_lastEglCtx = EGL_NO_CONTEXT;
[[gnu::used]] static const char kRizaruSignature[] =
    "LSPosed-ImGui-Kit | Copyright (c) 2026 Rizaru-Riralabs | https://github.com/rizarudesu/LSPosed-ImGui-Kit";
}

EGLBoolean (*old_eglSwapBuffers)(EGLDisplay dpy, EGLSurface surface) = nullptr;
EGLBoolean hook_eglSwapBuffers(EGLDisplay dpy, EGLSurface surface) {
    eglQuerySurface(dpy, surface, EGL_WIDTH, &glWidth);
    eglQuerySurface(dpy, surface, EGL_HEIGHT, &glHeight);

    if (glWidth > 0 && glHeight > 0) {
        bool wantTextInput = false;
        {
            std::lock_guard<std::mutex> lock(g_imguiMutex);
            EGLContext currentCtx = eglGetCurrentContext();
            if (!init.load()) {
                SetupImGui();
                g_lastEglCtx = currentCtx;
                init.store(true);
            } else if (currentCtx != EGL_NO_CONTEXT && currentCtx != g_lastEglCtx) {
                ImGui_ImplOpenGL3_Shutdown();
                ImGui_ImplOpenGL3_Init("#version 100");
                g_lastEglCtx = currentCtx;
                LOGI("Reinitialized ImGui OpenGL3 backend after EGLContext change");
            }

            ImGuiIO &io = ImGui::GetIO();
            io.DisplaySize = ImVec2(static_cast<float>(glWidth), static_cast<float>(glHeight));
            wantTextInput = io.WantTextInput;

            ImGui_ImplOpenGL3_NewFrame();
            ImGui::NewFrame();

            DrawMenu();

            ImGui::EndFrame();
            ImGui::Render();
        }

        if (wantTextInput && !iskeyboardopen) {
            displayKeyboard();
            iskeyboardopen = true;
        } else if (!wantTextInput && iskeyboardopen) {
            displayKeyboard();
            iskeyboardopen = false;
        }

        glViewport(0, 0, glWidth, glHeight);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    }

    Patches();

    return old_eglSwapBuffers != nullptr ? old_eglSwapBuffers(dpy, surface) : EGL_FALSE;
}

using eglGetProcAddressFn = __eglMustCastToProperFunctionPointerType (*)(const char *);
eglGetProcAddressFn old_eglGetProcAddress = nullptr;
__eglMustCastToProperFunctionPointerType hook_eglGetProcAddress(const char *procname) {
    __eglMustCastToProperFunctionPointerType fn =
        old_eglGetProcAddress != nullptr ? old_eglGetProcAddress(procname) : nullptr;
    if (procname != nullptr && std::strcmp(procname, "eglSwapBuffers") == 0 && fn != nullptr) {
        if (old_eglSwapBuffers == nullptr) {
            old_eglSwapBuffers = reinterpret_cast<EGLBoolean (*)(EGLDisplay, EGLSurface)>(fn);
        }
        return reinterpret_cast<__eglMustCastToProperFunctionPointerType>(hook_eglSwapBuffers);
    }
    return fn;
}

void *hack_thread(void *) {
    ElfScanner il2cppElf;
    do {
        sleep(1);
        il2cppElf = ElfScanner::findElf("libil2cpp.so");
    } while (!il2cppElf.isValid());
    g_il2cppBaseMap = il2cppElf.baseSegment();

    do {
        sleep(1);
        unityMaps = ElfScanner::findElf("libunity.so");
    } while (!unityMaps.isValid());

    RegisterNativeFn nativeInjectEventFn =
        unityMaps.findRegisterNativeFn("nativeInjectEvent", "(Landroid/view/InputEvent;)Z");
    if (nativeInjectEventFn.isValid()) {
        HOOKD_ABS(nativeInjectEventFn.fnPtr, nativeInjectEvent);
    } else {
        nativeInjectEventFn =
            unityMaps.findRegisterNativeFn("nativeInjectEvent", "(Landroid/view/InputEvent;I)Z");
        if (nativeInjectEventFn.isValid()) {
            HOOKD_ABS(nativeInjectEventFn.fnPtr, nativeInjectEvent2);
        } else {
            LOGE("nativeInjectEvent not found; ImGui input will not work");
        }
    }

    Pointers();
    InitPatches();
    Hooks();

    const bool gotSwapHooked = hookElfGotSymbol(
        unityMaps,
        "eglSwapBuffers",
        reinterpret_cast<void *>(hook_eglSwapBuffers),
        reinterpret_cast<void **>(&old_eglSwapBuffers));
    const bool gotProcHooked = hookElfGotSymbol(
        unityMaps,
        "eglGetProcAddress",
        reinterpret_cast<void *>(hook_eglGetProcAddress),
        reinterpret_cast<void **>(&old_eglGetProcAddress));

    if (gotSwapHooked || gotProcHooked) {
        LOGI("Installed libunity.so GOT hooks (eglSwapBuffers=%d, eglGetProcAddress=%d)",
             gotSwapHooked ? 1 : 0, gotProcHooked ? 1 : 0);
    } else if (unityMaps.isNative()) {
        LOGW("GOT hook unavailable; falling back to DobbyHookSM on libEGL.so");
        DobbyHookSM("libEGL.so",
                    "eglSwapBuffers",
                    reinterpret_cast<void *>(hook_eglSwapBuffers),
                    reinterpret_cast<void **>(&old_eglSwapBuffers));
    } else {
        LOGE("Skipping inline libEGL.so hook under binary translation; ImGui overlay disabled");
    }

    LOGI("librizarurira.so initialized (Rizaru-Riralabs)");
    return nullptr;
}

extern "C" JNIEXPORT void JNICALL
Java_com_riralab_tmpl_imgui_hook_runtime_NativeImGuiLoader_nativeInit(
    JNIEnv *env,
    jclass,
    jobject /* appContext */,
    jobject gameClassLoader
) {
    if (UnityPlayer_cls == nullptr && gameClassLoader != nullptr) {
        resolveUnityPlayer(env, gameClassLoader);
    }

    if (!g_hackThreadStarted.exchange(true)) {
        pthread_t ntid;
        int ret = pthread_create(&ntid, nullptr, hack_thread, nullptr);
        if (ret != 0) {
            g_hackThreadStarted.store(false);
            LOGE("pthread_create failed: %s", strerror(ret));
        } else {
            pthread_detach(ntid);
        }
    }
}

JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM *vm, void *) {
    jvm = vm;
    return JNI_VERSION_1_6;
}
