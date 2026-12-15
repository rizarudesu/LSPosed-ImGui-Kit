/*
 * Copyright (c) 2026 Rizaru-Riralabs (https://github.com/rizarudesu/LSPosed-ImGui-Kit)
 * SPDX-License-Identifier: MIT
 */

#pragma once

inline JavaVM *jvm = nullptr;
inline jclass UnityPlayer_cls = nullptr;
inline jfieldID UnityPlayer_CurrentActivity_fid = nullptr;

namespace detail {
struct JniThreadDetachGuard {
    JavaVM *vm = nullptr;
    bool attached = false;
    ~JniThreadDetachGuard() {
        if (attached && vm != nullptr) {
            vm->DetachCurrentThread();
        }
    }
};
} // namespace detail

inline JNIEnv *getEnv() {
    if (jvm == nullptr) {
        return nullptr;
    }
    JNIEnv *env = nullptr;
    int status = jvm->GetEnv(reinterpret_cast<void **>(&env), JNI_VERSION_1_6);
    if (status == JNI_EDETACHED) {
        status = jvm->AttachCurrentThread(&env, nullptr);
        if (status < 0) {
            LOGE("Error getting JNIEnv");
            return nullptr;
        }
        thread_local detail::JniThreadDetachGuard s_detachGuard;
        s_detachGuard.vm = jvm;
        s_detachGuard.attached = true;
    } else if (status != JNI_OK) {
        LOGE("GetEnv failed: %d", status);
        return nullptr;
    }
    return env;
}

inline void resolveUnityPlayer(JNIEnv *env, jobject gameClassLoader) {
    if (UnityPlayer_cls != nullptr || env == nullptr || gameClassLoader == nullptr) {
        return;
    }
    jclass clCls = env->FindClass("java/lang/ClassLoader");
    if (clCls == nullptr) {
        env->ExceptionClear();
        return;
    }
    jmethodID loadClassMid = env->GetMethodID(clCls, "loadClass", "(Ljava/lang/String;)Ljava/lang/Class;");
    if (loadClassMid == nullptr) {
        env->DeleteLocalRef(clCls);
        env->ExceptionClear();
        return;
    }

    jstring className = env->NewStringUTF("com.unity3d.player.UnityPlayer");
    auto localUnityCls = static_cast<jclass>(env->CallObjectMethod(gameClassLoader, loadClassMid, className));
    env->DeleteLocalRef(className);
    env->DeleteLocalRef(clCls);

    if (env->ExceptionCheck() || localUnityCls == nullptr) {
        env->ExceptionClear();
        LOGW("com.unity3d.player.UnityPlayer not found in target classloader");
        return;
    }

    UnityPlayer_cls = static_cast<jclass>(env->NewGlobalRef(localUnityCls));
    env->DeleteLocalRef(localUnityCls);

    UnityPlayer_CurrentActivity_fid = env->GetStaticFieldID(
        UnityPlayer_cls, "currentActivity", "Landroid/app/Activity;");
    if (env->ExceptionCheck()) {
        env->ExceptionClear();
        UnityPlayer_CurrentActivity_fid = nullptr;
    }
}

inline void clearJniExceptionIfAny(JNIEnv *env, const char *where) {
    if (env != nullptr && env->ExceptionCheck()) {
        env->ExceptionClear();
        LOGW("Cleared JNI exception in %s", where);
    }
}

inline void displayKeyboard() {
    JNIEnv *env = getEnv();
    if (env == nullptr || UnityPlayer_cls == nullptr || UnityPlayer_CurrentActivity_fid == nullptr) {
        return;
    }

    jobject activity = env->GetStaticObjectField(UnityPlayer_cls, UnityPlayer_CurrentActivity_fid);
    if (env->ExceptionCheck() || activity == nullptr) {
        clearJniExceptionIfAny(env, "displayKeyboard:activity");
        return;
    }

    jclass ctxCls = env->FindClass("android/content/Context");
    if (env->ExceptionCheck() || ctxCls == nullptr) {
        clearJniExceptionIfAny(env, "displayKeyboard:Context");
        env->DeleteLocalRef(activity);
        return;
    }

    jfieldID imServiceFid = env->GetStaticFieldID(ctxCls, "INPUT_METHOD_SERVICE", "Ljava/lang/String;");
    jmethodID getSystemServiceMid = env->GetMethodID(ctxCls, "getSystemService", "(Ljava/lang/String;)Ljava/lang/Object;");
    if (env->ExceptionCheck() || imServiceFid == nullptr || getSystemServiceMid == nullptr) {
        clearJniExceptionIfAny(env, "displayKeyboard:ContextIds");
        env->DeleteLocalRef(ctxCls);
        env->DeleteLocalRef(activity);
        return;
    }

    auto imServiceStr = static_cast<jstring>(env->GetStaticObjectField(ctxCls, imServiceFid));
    jobject inputMethodManager = imServiceStr != nullptr
        ? env->CallObjectMethod(activity, getSystemServiceMid, imServiceStr)
        : nullptr;
    if (env->ExceptionCheck()) {
        clearJniExceptionIfAny(env, "displayKeyboard:getSystemService");
        if (inputMethodManager != nullptr) env->DeleteLocalRef(inputMethodManager);
        if (imServiceStr != nullptr) env->DeleteLocalRef(imServiceStr);
        env->DeleteLocalRef(ctxCls);
        env->DeleteLocalRef(activity);
        return;
    }

    if (inputMethodManager != nullptr) {
        jclass immCls = env->FindClass("android/view/inputmethod/InputMethodManager");
        jmethodID toggleSoftInputMid = immCls != nullptr
            ? env->GetMethodID(immCls, "toggleSoftInput", "(II)V")
            : nullptr;
        if (!env->ExceptionCheck() && immCls != nullptr && toggleSoftInputMid != nullptr) {
            env->CallVoidMethod(inputMethodManager, toggleSoftInputMid, 0, 2);
        }
        clearJniExceptionIfAny(env, "displayKeyboard:toggleSoftInput");
        if (immCls != nullptr) env->DeleteLocalRef(immCls);
        env->DeleteLocalRef(inputMethodManager);
    }

    if (imServiceStr != nullptr) env->DeleteLocalRef(imServiceStr);
    env->DeleteLocalRef(ctxCls);
    env->DeleteLocalRef(activity);
}

inline std::once_flag g_inputCacheOnce;
inline jclass MotionEvent_cls = nullptr;
inline jclass KeyEvent_cls = nullptr;
inline jmethodID MotionEvent_getX = nullptr;
inline jmethodID MotionEvent_getY = nullptr;
inline jmethodID MotionEvent_getAction = nullptr;
inline jmethodID KeyEvent_getUnicodeChar = nullptr;
inline jmethodID KeyEvent_getMetaState = nullptr;
inline jmethodID KeyEvent_getAction = nullptr;
inline jmethodID KeyEvent_getKeyCode = nullptr;

inline void initInputJniCache(JNIEnv *env) {
    std::call_once(g_inputCacheOnce, [env]() {
        jclass localMotion = env->FindClass("android/view/MotionEvent");
        if (!env->ExceptionCheck() && localMotion != nullptr) {
            MotionEvent_cls = static_cast<jclass>(env->NewGlobalRef(localMotion));
            MotionEvent_getX = env->GetMethodID(MotionEvent_cls, "getX", "()F");
            MotionEvent_getY = env->GetMethodID(MotionEvent_cls, "getY", "()F");
            MotionEvent_getAction = env->GetMethodID(MotionEvent_cls, "getAction", "()I");
            env->DeleteLocalRef(localMotion);
        }
        clearJniExceptionIfAny(env, "initInputJniCache:MotionEvent");

        jclass localKey = env->FindClass("android/view/KeyEvent");
        if (!env->ExceptionCheck() && localKey != nullptr) {
            KeyEvent_cls = static_cast<jclass>(env->NewGlobalRef(localKey));
            KeyEvent_getAction = env->GetMethodID(KeyEvent_cls, "getAction", "()I");
            KeyEvent_getKeyCode = env->GetMethodID(KeyEvent_cls, "getKeyCode", "()I");
            KeyEvent_getUnicodeChar = env->GetMethodID(KeyEvent_cls, "getUnicodeChar", "(I)I");
            KeyEvent_getMetaState = env->GetMethodID(KeyEvent_cls, "getMetaState", "()I");
            env->DeleteLocalRef(localKey);
        }
        clearJniExceptionIfAny(env, "initInputJniCache:KeyEvent");
    });
}

inline bool handleImGuiInputEvent(JNIEnv *env, jobject inputEvent) {
    if (!init.load() || env == nullptr || inputEvent == nullptr) {
        return false;
    }

    initInputJniCache(env);

    if (MotionEvent_cls != nullptr &&
        MotionEvent_getX != nullptr &&
        MotionEvent_getY != nullptr &&
        MotionEvent_getAction != nullptr &&
        env->IsInstanceOf(inputEvent, MotionEvent_cls)) {
        float x = env->CallFloatMethod(inputEvent, MotionEvent_getX);
        float y = env->CallFloatMethod(inputEvent, MotionEvent_getY);
        int32_t eventAction = env->CallIntMethod(inputEvent, MotionEvent_getAction);
        if (env->ExceptionCheck()) {
            clearJniExceptionIfAny(env, "handleImGuiInputEvent:MotionEvent");
            return false;
        }
        int32_t maskedAction = eventAction & AMOTION_EVENT_ACTION_MASK;

        std::lock_guard<std::mutex> lock(g_imguiMutex);
        ImGui_ImplAndroid_HandleInputEvent(x, y, maskedAction);
        return ImGui::GetIO().WantCaptureMouse;
    }

    if (KeyEvent_cls != nullptr &&
        KeyEvent_getAction != nullptr &&
        KeyEvent_getKeyCode != nullptr &&
        env->IsInstanceOf(inputEvent, KeyEvent_cls)) {
        int32_t action = env->CallIntMethod(inputEvent, KeyEvent_getAction);
        int32_t keyCode = env->CallIntMethod(inputEvent, KeyEvent_getKeyCode);
        if (env->ExceptionCheck()) {
            clearJniExceptionIfAny(env, "handleImGuiInputEvent:KeyEvent");
            return false;
        }

        int32_t unicodeChar = 0;
        if (action == AKEY_EVENT_ACTION_DOWN &&
            KeyEvent_getUnicodeChar != nullptr &&
            KeyEvent_getMetaState != nullptr) {
            int32_t metaState = env->CallIntMethod(inputEvent, KeyEvent_getMetaState);
            unicodeChar = env->CallIntMethod(inputEvent, KeyEvent_getUnicodeChar, metaState);
            if (env->ExceptionCheck()) {
                clearJniExceptionIfAny(env, "handleImGuiInputEvent:KeyUnicode");
                unicodeChar = 0;
            }
        }

        std::lock_guard<std::mutex> lock(g_imguiMutex);
        ImGuiIO &io = ImGui::GetIO();
        if (action == AKEY_EVENT_ACTION_DOWN) {
            io.AddKeyEvent(ImGui_ImplAndroid_KeyCodeToImGuiKey(keyCode), true);
            if (unicodeChar > 0) {
                io.AddInputCharacter(static_cast<unsigned int>(unicodeChar));
            }
        } else if (action == AKEY_EVENT_ACTION_UP) {
            io.AddKeyEvent(ImGui_ImplAndroid_KeyCodeToImGuiKey(keyCode), false);
        }
        return io.WantCaptureKeyboard;
    }

    return false;
}

inline jboolean (*old_nativeInjectEvent)(JNIEnv *env, jobject thiz, jobject inputEvent) = nullptr;
inline jboolean nativeInjectEvent(JNIEnv *env, jobject thiz, jobject inputEvent) {
    if (handleImGuiInputEvent(env, inputEvent)) {
        return JNI_TRUE;
    }
    return old_nativeInjectEvent(env, thiz, inputEvent);
}

inline jboolean (*old_nativeInjectEvent2)(JNIEnv *env, jobject thiz, jobject inputEvent, jint displayId) = nullptr;
inline jboolean nativeInjectEvent2(JNIEnv *env, jobject thiz, jobject inputEvent, jint displayId) {
    if (handleImGuiInputEvent(env, inputEvent)) {
        return JNI_TRUE;
    }
    return old_nativeInjectEvent2(env, thiz, inputEvent, displayId);
}
