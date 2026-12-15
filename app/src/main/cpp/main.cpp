#include "includes.h"

namespace {
std::atomic<bool> g_hackThreadStarted{false};
}

EGLBoolean (*old_eglSwapBuffers)(EGLDisplay dpy, EGLSurface surface) = nullptr;
EGLBoolean hook_eglSwapBuffers(EGLDisplay dpy, EGLSurface surface) {
    eglQuerySurface(dpy, surface, EGL_WIDTH, &glWidth);
    eglQuerySurface(dpy, surface, EGL_HEIGHT, &glHeight);

    if (glWidth > 0 && glHeight > 0) {
        if (!init) {
            SetupImGui();
            init = true;
        }

        ImGuiIO &io = ImGui::GetIO();
        io.DisplaySize = ImVec2(static_cast<float>(glWidth), static_cast<float>(glHeight));

        if (io.WantTextInput && !iskeyboardopen) {
            displayKeyboard();
            iskeyboardopen = true;
        } else if (!io.WantTextInput && iskeyboardopen) {
            displayKeyboard();
            iskeyboardopen = false;
        }

        ImGui_ImplOpenGL3_NewFrame();
        ImGui::NewFrame();

        DrawMenu();

        ImGui::EndFrame();
        ImGui::Render();
        glViewport(0, 0, static_cast<int>(io.DisplaySize.x), static_cast<int>(io.DisplaySize.y));
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    }

    Patches();

    return old_eglSwapBuffers(dpy, surface);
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

    DobbyHookSM("libEGL.so",
                "eglSwapBuffers",
                reinterpret_cast<void *>(hook_eglSwapBuffers),
                reinterpret_cast<void **>(&old_eglSwapBuffers));

    LOGI("ImGui menu initialized");
    return nullptr;
}

extern "C" JNIEXPORT void JNICALL
Java_com_riralab_tmpl_imgui_hook_runtime_NativeImGuiLoader_nativeInit(
    JNIEnv *env,
    jclass,
    jobject appContext,
    jobject gameClassLoader
) {
    if (g_appContext == nullptr && appContext != nullptr) {
        g_appContext = env->NewGlobalRef(appContext);
    }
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
