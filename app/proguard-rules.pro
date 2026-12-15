-keep class com.riralab.tmpl.imgui.XposedEntry { *; }
-keep class * implements com.riralab.tmpl.imgui.hook.api.Hooker { *; }
-keep class * implements com.riralab.tmpl.imgui.hook.api.FeatureHook { *; }
-keep class com.riralab.tmpl.imgui.data.prefs.ConfigBridgeProvider { *; }
-keep class com.riralab.tmpl.imgui.hook.runtime.NativeImGuiLoader { *; }

-keepclassmembers class * {
    @de.robv.android.xposed.** *;
}

-keep class de.robv.android.xposed.** { *; }
-dontwarn de.robv.android.xposed.**