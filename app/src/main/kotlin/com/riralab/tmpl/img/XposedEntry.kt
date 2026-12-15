/*
 * Copyright (c) 2026 Rizaru-Riralabs (https://github.com/rizarudesu/LSPosed-ImGui-Kit)
 * SPDX-License-Identifier: MIT
 */

package com.riralab.tmpl.imgui

import android.app.Application
import android.app.Instrumentation
import com.riralab.tmpl.imgui.di.AppHookCatalog
import com.riralab.tmpl.imgui.hook.api.HookContext
import com.riralab.tmpl.imgui.hook.runtime.ConfigReader
import com.riralab.tmpl.imgui.hook.runtime.HookDispatcher
import com.riralab.tmpl.imgui.hook.runtime.HookStatusReporter
import com.riralab.tmpl.imgui.hook.runtime.XposedLogger
import de.robv.android.xposed.IXposedHookLoadPackage
import de.robv.android.xposed.XC_MethodHook
import de.robv.android.xposed.XposedBridge
import de.robv.android.xposed.XposedHelpers
import de.robv.android.xposed.callbacks.XC_LoadPackage.LoadPackageParam
import java.util.concurrent.atomic.AtomicBoolean

class XposedEntry : IXposedHookLoadPackage {

    override fun handleLoadPackage(lpparam: LoadPackageParam) {
        if (lpparam.packageName == BuildConfig.APPLICATION_ID) return

        val catalog = AppHookCatalog()
        if (catalog.hookerFor(lpparam.packageName) == null && catalog.fallbackHooker() == null) {
            return
        }
        if (!instrumentationHooked.compareAndSet(false, true)) return

        val logger = XposedLogger(lpparam.packageName)
        val dispatcher = HookDispatcher(catalog) { ctx, hooker ->
            HookStatusReporter(ctx.appContext, BuildConfig.APPLICATION_ID)
                .report(ctx.packageName, hooker.javaClass.simpleName)
        }

        try {
            XposedHelpers.findAndHookMethod(
                Instrumentation::class.java,
                "callApplicationOnCreate",
                Application::class.java,
                object : XC_MethodHook() {
                    override fun afterHookedMethod(param: MethodHookParam) {
                        val app = param.args[0] as? Application ?: return
                        if (app.packageName != lpparam.packageName) return
                        if (!dispatched.compareAndSet(false, true)) return

                        try {
                            dispatcher.dispatch(
                                HookContext(
                                    classLoader = lpparam.classLoader,
                                    packageName = lpparam.packageName,
                                    processName = lpparam.processName,
                                    config = ConfigReader(app, BuildConfig.APPLICATION_ID).snapshot(),
                                    logger = logger,
                                    appContext = app,
                                ),
                            )
                        } catch (t: Throwable) {
                            logger.e("dispatch failed", t)
                        }
                    }
                },
            )
        } catch (t: Throwable) {
            instrumentationHooked.set(false)
            XposedBridge.log(t)
        }
    }

    private companion object {
        val instrumentationHooked = AtomicBoolean(false)
        val dispatched = AtomicBoolean(false)
    }
}
