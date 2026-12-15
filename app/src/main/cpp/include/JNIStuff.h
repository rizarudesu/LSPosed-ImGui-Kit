#pragma once

inline JavaVM *jvm = nullptr;
inline jclass UnityPlayer_cls = nullptr;
inline jfieldID UnityPlayer_CurrentActivity_fid = nullptr;
inline jobject g_appContext = nullptr;

inline JNIEnv *getEnv() {
    if (jvm == nullptr) {
        return nullptr;
    }
    JNIEnv *env = nullptr;
    int status = jvm->GetEnv(reinterpret_cast<void **>(&env), JNI_VERSION_1_6);
    if (status < 0) {
        status = jvm->AttachCurrentThread(&env, nullptr);
        if (status < 0) {
            LOGE("Error getting JNIEnv");
            return nullptr;
        }
    }
    return env;
}

inline void resolveUnityPlayer(JNIEnv *env, jobject gameClassLoader) {
    if (gameClassLoader == nullptr) {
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

inline void displayKeyboard() {
    JNIEnv *env = getEnv();
    if (env == nullptr || UnityPlayer_cls == nullptr || UnityPlayer_CurrentActivity_fid == nullptr) {
        return;
    }

    jobject activity = env->GetStaticObjectField(UnityPlayer_cls, UnityPlayer_CurrentActivity_fid);
    if (activity == nullptr) {
        return;
    }

    jclass ctxCls = env->FindClass("android/content/Context");
    jfieldID imServiceFid = env->GetStaticFieldID(ctxCls, "INPUT_METHOD_SERVICE", "Ljava/lang/String;");
    jmethodID getSystemServiceMid = env->GetMethodID(ctxCls, "getSystemService", "(Ljava/lang/String;)Ljava/lang/Object;");
    auto imServiceStr = static_cast<jstring>(env->GetStaticObjectField(ctxCls, imServiceFid));
    jobject inputMethodManager = env->CallObjectMethod(activity, getSystemServiceMid, imServiceStr);

    if (inputMethodManager != nullptr) {
        jclass immCls = env->FindClass("android/view/inputmethod/InputMethodManager");
        jmethodID toggleSoftInputMid = env->GetMethodID(immCls, "toggleSoftInput", "(II)V");
        env->CallVoidMethod(inputMethodManager, toggleSoftInputMid, 0, 2);
        env->DeleteLocalRef(immCls);
        env->DeleteLocalRef(inputMethodManager);
    }

    env->DeleteLocalRef(imServiceStr);
    env->DeleteLocalRef(ctxCls);
    env->DeleteLocalRef(activity);
}

inline jmethodID MotionEvent_getX = nullptr;
inline jmethodID MotionEvent_getY = nullptr;
inline jmethodID MotionEvent_getAction = nullptr;
inline jmethodID KeyEvent_getUnicodeChar = nullptr;
inline jmethodID KeyEvent_getMetaState = nullptr;
inline jmethodID KeyEvent_getAction = nullptr;
inline jmethodID KeyEvent_getKeyCode = nullptr;

inline bool handleImGuiInputEvent(JNIEnv *env, jobject inputEvent) {
    if (!init || inputEvent == nullptr) {
        return false;
    }

    jclass motionEventCls = env->FindClass("android/view/MotionEvent");
    jclass keyEventCls = env->FindClass("android/view/KeyEvent");
    bool captured = false;

    if (motionEventCls != nullptr && env->IsInstanceOf(inputEvent, motionEventCls)) {
        if (!MotionEvent_getX) {
            MotionEvent_getX = env->GetMethodID(motionEventCls, "getX", "()F");
        }
        if (!MotionEvent_getY) {
            MotionEvent_getY = env->GetMethodID(motionEventCls, "getY", "()F");
        }
        if (!MotionEvent_getAction) {
            MotionEvent_getAction = env->GetMethodID(motionEventCls, "getAction", "()I");
        }

        float x = env->CallFloatMethod(inputEvent, MotionEvent_getX);
        float y = env->CallFloatMethod(inputEvent, MotionEvent_getY);
        int32_t eventAction = env->CallIntMethod(inputEvent, MotionEvent_getAction);
        int32_t maskedAction = eventAction & AMOTION_EVENT_ACTION_MASK;

        ImGui_ImplAndroid_HandleInputEvent(x, y, maskedAction);
        captured = ImGui::GetIO().WantCaptureMouse;
    } else if (keyEventCls != nullptr && env->IsInstanceOf(inputEvent, keyEventCls)) {
        ImGuiIO &io = ImGui::GetIO();
        if (!KeyEvent_getAction) {
            KeyEvent_getAction = env->GetMethodID(keyEventCls, "getAction", "()I");
        }
        if (!KeyEvent_getKeyCode) {
            KeyEvent_getKeyCode = env->GetMethodID(keyEventCls, "getKeyCode", "()I");
        }
        int32_t action = env->CallIntMethod(inputEvent, KeyEvent_getAction);
        int32_t keyCode = env->CallIntMethod(inputEvent, KeyEvent_getKeyCode);

        if (action == AKEY_EVENT_ACTION_DOWN) {
            if (!KeyEvent_getUnicodeChar) {
                KeyEvent_getUnicodeChar = env->GetMethodID(keyEventCls, "getUnicodeChar", "(I)I");
            }
            if (!KeyEvent_getMetaState) {
                KeyEvent_getMetaState = env->GetMethodID(keyEventCls, "getMetaState", "()I");
            }
            io.AddKeyEvent(ImGui_ImplAndroid_KeyCodeToImGuiKey(keyCode), true);
            int32_t metaState = env->CallIntMethod(inputEvent, KeyEvent_getMetaState);
            int32_t unicodeChar = env->CallIntMethod(inputEvent, KeyEvent_getUnicodeChar, metaState);
            if (unicodeChar > 0) {
                io.AddInputCharacter(static_cast<unsigned int>(unicodeChar));
            }
        } else if (action == AKEY_EVENT_ACTION_UP) {
            io.AddKeyEvent(ImGui_ImplAndroid_KeyCodeToImGuiKey(keyCode), false);
        }
        captured = io.WantCaptureKeyboard;
    }

    if (motionEventCls != nullptr) env->DeleteLocalRef(motionEventCls);
    if (keyEventCls != nullptr) env->DeleteLocalRef(keyEventCls);
    return captured;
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
