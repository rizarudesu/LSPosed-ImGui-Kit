package com.riralab.tmpl.imgui.core.common

fun ClassLoader.classOrNull(name: String): Class<*>? = try {
    Class.forName(name, false, this)
} catch (_: Throwable) {
    null
}