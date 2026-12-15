/*
 * Copyright (c) 2026 Rizaru-Riralabs (https://github.com/rizarudesu/LSPosed-ImGui-Kit)
 * SPDX-License-Identifier: MIT
 */

package com.riralab.tmpl.imgui.ui.theme

import androidx.compose.foundation.isSystemInDarkTheme
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Typography
import androidx.compose.material3.darkColorScheme
import androidx.compose.material3.lightColorScheme
import androidx.compose.runtime.Composable
import androidx.compose.runtime.CompositionLocalProvider
import androidx.compose.runtime.Immutable
import androidx.compose.runtime.ReadOnlyComposable
import androidx.compose.runtime.staticCompositionLocalOf
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.TextStyle
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.sp

@Immutable
data class ModuleStatusColors(
    val verifiedContainer: Color,
    val onVerifiedContainer: Color,
    val verifiedDot: Color,
    val verifiedBorder: Color,
    val awaitingContainer: Color,
    val onAwaitingContainer: Color,
    val awaitingDot: Color,
    val awaitingBorder: Color,
    val inactiveContainer: Color,
    val onInactiveContainer: Color,
    val inactiveDot: Color,
    val inactiveBorder: Color,
)

private val LightColorScheme = lightColorScheme(
    primary = Color(0xFF006B87),
    onPrimary = Color(0xFFFFFFFF),
    primaryContainer = Color(0xFFD6F2FA),
    onPrimaryContainer = Color(0xFF003544),
    secondary = Color(0xFF334155),
    onSecondary = Color(0xFFFFFFFF),
    secondaryContainer = Color(0xFFE9EFF8),
    onSecondaryContainer = Color(0xFF1E293B),
    background = Color(0xFFF4F7FB),
    onBackground = Color(0xFF0F172A),
    surface = Color(0xFFFFFFFF),
    onSurface = Color(0xFF0F172A),
    surfaceVariant = Color(0xFFE9EFF8),
    onSurfaceVariant = Color(0xFF475569),
    outline = Color(0xFF94A3B8),
    outlineVariant = Color(0xFFC9D6E8),
    error = Color(0xFFC92A47),
    onError = Color(0xFFFFFFFF),
    errorContainer = Color(0xFFFDECEF),
    onErrorContainer = Color(0xFF8C1830),
)

private val DarkColorScheme = darkColorScheme(
    primary = Color(0xFF00D4F5),
    onPrimary = Color(0xFF041E26),
    primaryContainer = Color(0xFF083947),
    onPrimaryContainer = Color(0xFFB3F2FC),
    secondary = Color(0xFF9CB0D1),
    onSecondary = Color(0xFF0F172A),
    secondaryContainer = Color(0xFF181F33),
    onSecondaryContainer = Color(0xFFE2E8F0),
    background = Color(0xFF0B0E17),
    onBackground = Color(0xFFF0F4FC),
    surface = Color(0xFF121726),
    onSurface = Color(0xFFF0F4FC),
    surfaceVariant = Color(0xFF181F33),
    onSurfaceVariant = Color(0xFF9CB0D1),
    outline = Color(0xFF47577A),
    outlineVariant = Color(0xFF2A3652),
    error = Color(0xFFFF5470),
    onError = Color(0xFF2F040E),
    errorContainer = Color(0xFF34131D),
    onErrorContainer = Color(0xFFFFD5DD),
)

private val LightStatusColors = ModuleStatusColors(
    verifiedContainer = Color(0xFFE2F7EE),
    onVerifiedContainer = Color(0xFF095238),
    verifiedDot = Color(0xFF0D7A52),
    verifiedBorder = Color(0xFF9EDEC4),
    awaitingContainer = Color(0xFFE8EFF9),
    onAwaitingContainer = Color(0xFF1E3A5F),
    awaitingDot = Color(0xFF9A6300),
    awaitingBorder = Color(0xFFBBD0EB),
    inactiveContainer = Color(0xFFFDECEF),
    onInactiveContainer = Color(0xFF8C1830),
    inactiveDot = Color(0xFFC92A47),
    inactiveBorder = Color(0xFFF3B8C4),
)

private val DarkStatusColors = ModuleStatusColors(
    verifiedContainer = Color(0xFF0E2D22),
    onVerifiedContainer = Color(0xFF9EF4CD),
    verifiedDot = Color(0xFF2EE59D),
    verifiedBorder = Color(0xFF1B5742),
    awaitingContainer = Color(0xFF1A243B),
    onAwaitingContainer = Color(0xFFDCE6F7),
    awaitingDot = Color(0xFFF5B749),
    awaitingBorder = Color(0xFF31446D),
    inactiveContainer = Color(0xFF34131D),
    onInactiveContainer = Color(0xFFFFD5DD),
    inactiveDot = Color(0xFFFF5470),
    inactiveBorder = Color(0xFF662438),
)

private val LocalStatusColors = staticCompositionLocalOf { LightStatusColors }

private val ModuleTypography = Typography(
    titleLarge = TextStyle(
        fontSize = 19.sp,
        lineHeight = 24.sp,
        fontWeight = FontWeight.Bold,
        letterSpacing = (-0.2).sp,
    ),
    titleMedium = TextStyle(
        fontSize = 15.sp,
        lineHeight = 20.sp,
        fontWeight = FontWeight.SemiBold,
    ),
    titleSmall = TextStyle(
        fontSize = 14.sp,
        lineHeight = 18.sp,
        fontWeight = FontWeight.SemiBold,
    ),
    bodySmall = TextStyle(
        fontSize = 12.5.sp,
        lineHeight = 17.sp,
        fontWeight = FontWeight.Normal,
    ),
    labelMedium = TextStyle(
        fontSize = 12.sp,
        lineHeight = 16.sp,
        fontWeight = FontWeight.Medium,
    ),
    labelSmall = TextStyle(
        fontSize = 11.sp,
        lineHeight = 14.sp,
        fontWeight = FontWeight.Medium,
    ),
)

object ModuleThemeTokens {
    val statusColors: ModuleStatusColors
        @Composable
        @ReadOnlyComposable
        get() = LocalStatusColors.current
}

@Composable
fun ModuleTheme(
    darkTheme: Boolean = isSystemInDarkTheme(),
    content: @Composable () -> Unit,
) {
    val colorScheme = if (darkTheme) DarkColorScheme else LightColorScheme
    val statusColors = if (darkTheme) DarkStatusColors else LightStatusColors

    CompositionLocalProvider(LocalStatusColors provides statusColors) {
        MaterialTheme(
            colorScheme = colorScheme,
            typography = ModuleTypography,
            content = content,
        )
    }
}