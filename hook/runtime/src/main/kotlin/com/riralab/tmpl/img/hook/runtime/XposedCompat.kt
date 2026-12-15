/*
 * Copyright (c) 2026 Rizaru-Riralabs (https://github.com/rizarudesu/LSPosed-ImGui-Kit)
 * SPDX-License-Identifier: MIT
 */

package com.riralab.tmpl.imgui.hook.runtime

import com.riralab.tmpl.imgui.core.common.Logger
import de.robv.android.xposed.XC_MethodHook
import de.robv.android.xposed.XposedBridge
import de.robv.android.xposed.XposedHelpers

object XposedCompat {

    fun classOrNull(name: String, classLoader: ClassLoader): Class<*>? = try {
        XposedHelpers.findClass(name, classLoader)
    } catch (_: Throwable) {
        null
    }

    fun hook(clazz: Class<*>, method: String, vararg types: Class<*>, callback: XC_MethodHook): Boolean = try {
        XposedBridge.hookMethod(clazz.getDeclaredMethod(method, *types), callback)
        true
    } catch (t: Throwable) {
        false
    }

    fun hookAll(clazz: Class<*>, method: String, callback: XC_MethodHook, logger: Logger) {
        try {
            val found = clazz.declaredMethods.filter { it.name == method }
            if (found.isEmpty()) {
                logger.w("no method $method in ${clazz.name}")
                return
            }
            found.forEach { XposedBridge.hookMethod(it, callback) }
        } catch (t: Throwable) {
            logger.e("hookAll $method failed", t)
        }
    }
}