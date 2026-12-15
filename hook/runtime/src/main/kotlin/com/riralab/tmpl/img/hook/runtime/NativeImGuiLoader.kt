package com.riralab.tmpl.imgui.hook.runtime

import android.annotation.SuppressLint
import android.content.Context
import android.os.Build
import android.os.Process
import com.riralab.tmpl.imgui.domain.model.FeatureKey
import com.riralab.tmpl.imgui.hook.api.HookContext
import java.io.File
import java.io.FileOutputStream
import java.io.InputStream
import java.util.concurrent.atomic.AtomicBoolean

/**
 * Extracts and loads the bundled native ImGui library (`libxposedmenu.so`)
 * into the target Unity game process when [FeatureKey.IMGUI_ACTIVATED] is enabled.
 */
object NativeImGuiLoader {

    private const val LIB_FILE_NAME = "libxposedmenu.so"
    private val loaded = AtomicBoolean(false)

    @SuppressLint("UnsafeDynamicallyLoadedCode")
    fun installIfActivated(context: HookContext): Boolean {
        if (!context.isMainProcess) {
            context.logger.d("skip non-main process ${context.processName}")
            return false
        }
        if (!context.featureEnabled(FeatureKey.IMGUI_ACTIVATED)) {
            context.logger.i("ImGui menu deactivated for ${context.packageName}; skipping native injection")
            return false
        }
        if (!loaded.compareAndSet(false, true)) {
            context.logger.d("ImGui native library already loaded in ${context.packageName}")
            return true
        }

        return try {
            val (abi, stream) = openNativeLibraryStream()
                ?: error("Native library $LIB_FILE_NAME not found in module APK for supported ABIs")

            val targetDir = context.appContext.codeCacheDir ?: context.appContext.cacheDir
            val outFile = File(targetDir, LIB_FILE_NAME)
            val tmpFile = File(targetDir, "$LIB_FILE_NAME.tmp")

            stream.use { input ->
                FileOutputStream(tmpFile).use { output ->
                    input.copyTo(output)
                }
            }
            if (outFile.exists()) {
                outFile.delete()
            }
            if (!tmpFile.renameTo(outFile)) {
                error("Failed to move extracted $LIB_FILE_NAME to ${outFile.absolutePath}")
            }
            outFile.setReadOnly()
            outFile.setExecutable(true, true)

            System.load(outFile.absolutePath)
            nativeInit(context.appContext, context.classLoader)
            context.logger.i("ImGui native library loaded ($abi) for ${context.packageName}")
            true
        } catch (t: Throwable) {
            loaded.set(false)
            context.logger.e("Failed to load $LIB_FILE_NAME", t)
            false
        }
    }

    private fun openNativeLibraryStream(): Pair<String, InputStream>? {
        val loader = NativeImGuiLoader::class.java.classLoader ?: return null
        val candidateAbis = if (Process.is64Bit()) {
            Build.SUPPORTED_64_BIT_ABIS
        } else {
            Build.SUPPORTED_32_BIT_ABIS
        }
        for (abi in candidateAbis) {
            val resourcePath = "lib/$abi/$LIB_FILE_NAME"
            val stream = loader.getResourceAsStream(resourcePath)
            if (stream != null) {
                return abi to stream
            }
        }
        return null
    }

    @JvmStatic
    private external fun nativeInit(appContext: Context, gameClassLoader: ClassLoader)
}
