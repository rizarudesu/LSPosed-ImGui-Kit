/*
 * Copyright (c) 2026 Rizaru-Riralabs (https://github.com/rizarudesu/LSPosed-ImGui-Kit)
 * SPDX-License-Identifier: MIT
 */

package com.riralab.tmpl.imgui.data.prefs

import android.content.ContentProvider
import android.content.ContentValues
import android.content.SharedPreferences
import android.database.Cursor
import android.net.Uri
import android.os.Binder
import android.os.Bundle
import android.os.Process
import com.riralab.tmpl.imgui.core.config.ConfigContract
import com.riralab.tmpl.imgui.domain.model.TargetPackage

class ConfigBridgeProvider : ContentProvider() {

    private lateinit var prefs: SharedPreferences
    private lateinit var statusPrefs: SharedPreferences

    override fun onCreate(): Boolean {
        val ctx = context ?: return false
        prefs = openFeaturePreferences(ctx)
        statusPrefs = openStatusPreferences(ctx)
        return true
    }

    override fun call(method: String, arg: String?, extras: Bundle?): Bundle? {
        val ctx = context ?: return null
        if (!isAuthorizedCaller(ctx)) {
            return null
        }
        return when (method) {
            ConfigContract.METHOD_SNAPSHOT -> snapshotBundle()
            ConfigContract.METHOD_REPORT_HOOK -> recordHookAttachment(arg, extras)
            else -> null
        }
    }

    private fun isAuthorizedCaller(ctx: android.content.Context): Boolean {
        if (Binder.getCallingUid() == Process.myUid()) return true
        val caller = callingPackage ?: return false
        return caller == ctx.packageName || caller in TargetPackage.ALL
    }

    private fun recordHookAttachment(arg: String?, extras: Bundle?): Bundle {
        val packageName = (extras?.getString(ConfigContract.EXTRA_ATTACHED_PACKAGE) ?: arg)
            ?.trim()
            ?.take(MAX_REPORT_STRING_LENGTH)
            ?.takeIf { it.isNotEmpty() }
            ?: return Bundle.EMPTY
        val hookerName = extras?.getString(ConfigContract.EXTRA_ATTACHED_HOOKER)
            ?.trim()
            ?.take(MAX_REPORT_STRING_LENGTH)
            ?.takeIf { it.isNotEmpty() }
        val editor = statusPrefs.edit()
            .putString(ConfigContract.EXTRA_ATTACHED_PACKAGE, packageName)
            .putLong(ConfigContract.EXTRA_ATTACHED_AT, System.currentTimeMillis())
        if (hookerName != null) {
            editor.putString(ConfigContract.EXTRA_ATTACHED_HOOKER, hookerName)
        } else {
            editor.remove(ConfigContract.EXTRA_ATTACHED_HOOKER)
        }
        editor.apply()
        return Bundle.EMPTY
    }

    private companion object {
        const val MAX_REPORT_STRING_LENGTH = 256
    }

    private fun snapshotBundle(): Bundle {
        val all = prefs.all
        val booleanEntries = all.mapNotNull { (key, value) ->
            (value as? Boolean)?.let { key to it }
        }
        val keys = ArrayList<String>(booleanEntries.size)
        val values = BooleanArray(booleanEntries.size)
        for ((index, entry) in booleanEntries.withIndex()) {
            keys += entry.first
            values[index] = entry.second
        }
        return Bundle().apply {
            putStringArrayList(ConfigContract.EXTRA_KEYS, keys)
            putBooleanArray(ConfigContract.EXTRA_VALUES, values)
        }
    }

    override fun query(
        uri: Uri,
        projection: Array<out String>?,
        selection: String?,
        selectionArgs: Array<out String>?,
        sortOrder: String?,
    ): Cursor? = null

    override fun getType(uri: Uri): String? = null

    override fun insert(uri: Uri, values: ContentValues?): Uri? = null

    override fun delete(uri: Uri, selection: String?, selectionArgs: Array<out String>?): Int = 0

    override fun update(
        uri: Uri,
        values: ContentValues?,
        selection: String?,
        selectionArgs: Array<out String>?,
    ): Int = 0
}
