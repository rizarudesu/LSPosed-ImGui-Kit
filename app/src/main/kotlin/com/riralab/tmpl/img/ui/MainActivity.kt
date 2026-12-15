/*
 * Copyright (c) 2026 Rizaru-Riralabs (https://github.com/rizarudesu/LSPosed-ImGui-Kit)
 * SPDX-License-Identifier: MIT
 */

package com.riralab.tmpl.imgui.ui

import android.content.Context
import android.content.Intent
import android.os.Bundle
import android.widget.Toast
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.activity.viewModels
import androidx.compose.foundation.Image
import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.PaddingValues
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.Button
import androidx.compose.material3.Card
import androidx.compose.material3.CardDefaults
import androidx.compose.material3.ElevatedCard
import androidx.compose.material3.ExperimentalMaterial3Api
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Scaffold
import androidx.compose.material3.Surface
import androidx.compose.material3.Switch
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.material3.TopAppBar
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.produceState
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.ImageBitmap
import androidx.compose.ui.graphics.asImageBitmap
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.platform.LocalDensity
import androidx.compose.ui.res.stringResource
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import androidx.core.graphics.drawable.toBitmap
import androidx.lifecycle.compose.collectAsStateWithLifecycle
import com.riralab.tmpl.imgui.ModuleApplication
import com.riralab.tmpl.imgui.R
import com.riralab.tmpl.imgui.ui.theme.ModuleTheme
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.withContext

class MainActivity : ComponentActivity() {

    private val viewModel: MainViewModel by viewModels {
        val container = (application as ModuleApplication).container
        MainViewModel.Factory(
            moduleStatusRepository = container.moduleStatusRepository,
            featureConfigRepository = container.featureConfigRepository,
        )
    }

    private var resumeTick by mutableIntStateOf(0)

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContent {
            ModuleTheme {
                Surface(modifier = Modifier.fillMaxSize()) {
                    val state by viewModel.state.collectAsStateWithLifecycle()
                    HomeScreen(
                        state = state,
                        refreshKey = resumeTick,
                        onRefresh = {
                            viewModel.refresh()
                            resumeTick += 1
                        },
                        onClearStatus = viewModel::clearStatus,
                        onToggleActivated = viewModel::setActivated,
                    )
                }
            }
        }
    }

    override fun onResume() {
        super.onResume()
        viewModel.refresh()
        resumeTick += 1
    }
}

private data class ResolvedInstalledApp(
    val packageName: String,
    val appName: String,
    val icon: ImageBitmap?,
    val hasLaunchIntent: Boolean,
)

private data class ResolvedTargetApp(
    val appName: String,
    val icon: ImageBitmap?,
)

@OptIn(ExperimentalMaterial3Api::class)
@Composable
private fun HomeScreen(
    state: MainUiState,
    refreshKey: Int,
    onRefresh: () -> Unit,
    onClearStatus: () -> Unit,
    onToggleActivated: (Boolean) -> Unit,
) {
    val context = LocalContext.current
    val launchTarget = rememberResolvedLaunchTarget(
        candidatePackages = state.launchCandidatePackages,
        refreshKey = refreshKey,
    )

    Scaffold(
        topBar = {
            TopAppBar(
                title = { Text(stringResource(R.string.home_title)) },
                actions = {
                    TextButton(onClick = onRefresh) {
                        Text(stringResource(R.string.action_refresh))
                    }
                },
            )
        },
    ) { padding ->
        Column(
            modifier = Modifier
                .fillMaxSize()
                .padding(padding)
                .verticalScroll(rememberScrollState())
                .padding(horizontal = 16.dp, vertical = 12.dp),
            verticalArrangement = Arrangement.spacedBy(12.dp),
        ) {
            LspModuleStatusCard(
                state = state,
                onRefresh = onRefresh,
            )
            if (state.moduleStatus.isModuleActive && launchTarget != null) {
                OpenAppsCard(
                    target = launchTarget,
                    isDetectedTarget = state.isLaunchTargetDetected,
                    onOpenApp = { packageName ->
                        if (!launchTargetApp(context, packageName)) {
                            Toast.makeText(
                                context,
                                context.getString(R.string.open_apps_launch_failed, packageName),
                                Toast.LENGTH_SHORT,
                            ).show()
                            onRefresh()
                        }
                    },
                )
            }
            ActivationCard(
                activated = state.isActivated,
                onToggle = onToggleActivated,
            )
            ActiveTargetCard(
                state = state,
                refreshKey = refreshKey,
                onClearStatus = onClearStatus,
            )
            Text(
                text = stringResource(R.string.home_subtitle),
                style = MaterialTheme.typography.bodySmall,
                color = MaterialTheme.colorScheme.onSurfaceVariant,
            )
            Text(
                text = stringResource(R.string.launcher_footer_credit),
                style = MaterialTheme.typography.labelSmall,
                color = MaterialTheme.colorScheme.onSurfaceVariant,
            )
        }
    }
}

@Composable
private fun OpenAppsCard(
    target: ResolvedInstalledApp,
    isDetectedTarget: Boolean,
    onOpenApp: (String) -> Unit,
) {
    ElevatedCard(modifier = Modifier.fillMaxWidth()) {
        Column(modifier = Modifier.padding(16.dp)) {
            Text(
                text = stringResource(R.string.open_apps_title),
                style = MaterialTheme.typography.labelMedium,
                color = MaterialTheme.colorScheme.primary,
            )
            Spacer(Modifier.height(8.dp))
            Row(
                modifier = Modifier.fillMaxWidth(),
                verticalAlignment = Alignment.CenterVertically,
            ) {
                TargetAppIcon(
                    appName = target.appName,
                    icon = target.icon,
                )
                Spacer(Modifier.width(12.dp))
                Column(
                    modifier = Modifier
                        .weight(1f)
                        .padding(end = 12.dp),
                ) {
                    Text(
                        text = target.appName,
                        style = MaterialTheme.typography.titleMedium,
                        maxLines = 1,
                        overflow = TextOverflow.Ellipsis,
                    )
                    Text(
                        text = target.packageName,
                        style = MaterialTheme.typography.bodySmall,
                        color = MaterialTheme.colorScheme.onSurfaceVariant,
                        maxLines = 1,
                        overflow = TextOverflow.Ellipsis,
                    )
                }
                Button(onClick = { onOpenApp(target.packageName) }) {
                    Text(stringResource(R.string.open_apps_button))
                }
            }
            Spacer(Modifier.height(8.dp))
            Text(
                text = stringResource(
                    if (isDetectedTarget) R.string.open_apps_detected_hint else R.string.open_apps_default_hint,
                ),
                style = MaterialTheme.typography.bodySmall,
                color = MaterialTheme.colorScheme.onSurfaceVariant,
            )
        }
    }
}

@Composable
private fun ActivationCard(
    activated: Boolean,
    onToggle: (Boolean) -> Unit,
) {
    ElevatedCard(modifier = Modifier.fillMaxWidth()) {
        Row(
            modifier = Modifier
                .fillMaxWidth()
                .padding(16.dp),
            verticalAlignment = Alignment.CenterVertically,
            horizontalArrangement = Arrangement.SpaceBetween,
        ) {
            Column(
                modifier = Modifier
                    .weight(1f)
                    .padding(end = 12.dp),
            ) {
                Text(
                    text = stringResource(R.string.activation_title),
                    style = MaterialTheme.typography.titleMedium,
                    fontWeight = FontWeight.SemiBold,
                )
                Spacer(Modifier.height(4.dp))
                Text(
                    text = stringResource(
                        if (activated) R.string.activation_summary_on else R.string.activation_summary_off,
                    ),
                    style = MaterialTheme.typography.bodySmall,
                    color = MaterialTheme.colorScheme.onSurfaceVariant,
                )
            }
            Switch(
                checked = activated,
                onCheckedChange = onToggle,
            )
        }
    }
}

@Composable
private fun LspModuleStatusCard(
    state: MainUiState,
    onRefresh: () -> Unit,
) {
    val status = state.moduleStatus
    val activeTarget = state.activeTargetPackage

    val containerColor: Color
    val contentColor: Color
    val title: String
    val body: String

    when {
        !status.isModuleActive -> {
            containerColor = MaterialTheme.colorScheme.errorContainer
            contentColor = MaterialTheme.colorScheme.onErrorContainer
            title = stringResource(R.string.lsp_status_inactive_title)
            body = stringResource(R.string.lsp_status_inactive_body)
        }

        state.isVerified && activeTarget != null -> {
            containerColor = MaterialTheme.colorScheme.primaryContainer
            contentColor = MaterialTheme.colorScheme.onPrimaryContainer
            title = stringResource(R.string.lsp_status_verified_title)
            val hookerName = status.lastAttachedHooker ?: stringResource(R.string.lsp_status_default_hooker)
            body = stringResource(R.string.lsp_status_verified_body, hookerName, activeTarget)
        }

        else -> {
            containerColor = MaterialTheme.colorScheme.secondaryContainer
            contentColor = MaterialTheme.colorScheme.onSecondaryContainer
            title = stringResource(R.string.lsp_status_active_awaiting_title)
            body = stringResource(R.string.lsp_status_active_no_target)
        }
    }

    Card(
        modifier = Modifier.fillMaxWidth(),
        colors = CardDefaults.cardColors(
            containerColor = containerColor,
            contentColor = contentColor,
        ),
    ) {
        Column(modifier = Modifier.padding(14.dp)) {
            Row(
                modifier = Modifier.fillMaxWidth(),
                verticalAlignment = Alignment.CenterVertically,
                horizontalArrangement = Arrangement.SpaceBetween,
            ) {
                Text(
                    text = title,
                    style = MaterialTheme.typography.titleSmall,
                    fontWeight = FontWeight.SemiBold,
                    modifier = Modifier.weight(1f),
                )
                TextButton(
                    onClick = onRefresh,
                    contentPadding = PaddingValues(horizontal = 8.dp, vertical = 0.dp),
                ) {
                    Text(
                        text = stringResource(R.string.action_refresh),
                        color = contentColor,
                    )
                }
            }
            Spacer(Modifier.height(4.dp))
            Text(
                text = body,
                style = MaterialTheme.typography.bodySmall,
            )
        }
    }
}

@Composable
private fun ActiveTargetCard(
    state: MainUiState,
    refreshKey: Int,
    onClearStatus: () -> Unit,
) {
    val activePkg = state.activeTargetPackage
    ElevatedCard(modifier = Modifier.fillMaxWidth()) {
        Column(modifier = Modifier.padding(16.dp)) {
            Row(
                modifier = Modifier.fillMaxWidth(),
                verticalAlignment = Alignment.CenterVertically,
                horizontalArrangement = Arrangement.SpaceBetween,
            ) {
                Text(
                    text = stringResource(R.string.active_target_label),
                    style = MaterialTheme.typography.labelMedium,
                    color = MaterialTheme.colorScheme.primary,
                )
                if (activePkg != null) {
                    TextButton(
                        onClick = onClearStatus,
                        contentPadding = PaddingValues(horizontal = 8.dp, vertical = 0.dp),
                    ) {
                        Text(stringResource(R.string.action_clear_target))
                    }
                }
            }
            Spacer(Modifier.height(6.dp))
            if (activePkg == null) {
                Text(
                    text = stringResource(R.string.no_active_target),
                    style = MaterialTheme.typography.titleMedium,
                )
                Spacer(Modifier.height(2.dp))
                Text(
                    text = stringResource(R.string.no_active_target_hint),
                    style = MaterialTheme.typography.bodySmall,
                    color = MaterialTheme.colorScheme.onSurfaceVariant,
                )
            } else {
                val resolved = rememberResolvedTargetApp(activePkg, refreshKey)
                Row(
                    modifier = Modifier.fillMaxWidth(),
                    verticalAlignment = Alignment.CenterVertically,
                ) {
                    TargetAppIcon(
                        appName = resolved.appName,
                        icon = resolved.icon,
                    )
                    Spacer(Modifier.width(12.dp))
                    Column(modifier = Modifier.weight(1f)) {
                        Text(
                            text = resolved.appName,
                            style = MaterialTheme.typography.titleMedium,
                            maxLines = 1,
                            overflow = TextOverflow.Ellipsis,
                        )
                        Text(
                            text = activePkg,
                            style = MaterialTheme.typography.bodySmall,
                            color = MaterialTheme.colorScheme.onSurfaceVariant,
                            maxLines = 1,
                            overflow = TextOverflow.Ellipsis,
                        )
                    }
                }
                Spacer(Modifier.height(8.dp))
                Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                    if (state.isTargetRegistered) {
                        TargetBadge(
                            text = stringResource(R.string.badge_hook_dedicated),
                            containerColor = MaterialTheme.colorScheme.primaryContainer,
                            contentColor = MaterialTheme.colorScheme.onPrimaryContainer,
                        )
                    }
                    state.moduleStatus.lastAttachedHooker?.let { hookerName ->
                        TargetBadge(
                            text = hookerName,
                            containerColor = MaterialTheme.colorScheme.secondaryContainer,
                            contentColor = MaterialTheme.colorScheme.onSecondaryContainer,
                        )
                    }
                }
            }
        }
    }
}

@Composable
private fun rememberResolvedLaunchTarget(
    candidatePackages: List<String>,
    refreshKey: Int,
): ResolvedInstalledApp? {
    val context = LocalContext.current
    val appContext = context.applicationContext ?: context
    val iconSizePx = with(LocalDensity.current) { 40.dp.roundToPx() }
    val resolved by produceState<ResolvedInstalledApp?>(
        initialValue = null,
        candidatePackages,
        refreshKey,
    ) {
        value = if (candidatePackages.isEmpty()) {
            null
        } else {
            withContext(Dispatchers.IO) {
                candidatePackages.firstNotNullOfOrNull { pkg ->
                    resolveInstalledApp(appContext, pkg, iconSizePx)?.takeIf { it.hasLaunchIntent }
                }
            }
        }
    }
    return resolved
}

@Composable
private fun rememberResolvedTargetApp(
    packageName: String,
    refreshKey: Int,
): ResolvedTargetApp {
    val context = LocalContext.current
    val appContext = context.applicationContext ?: context
    val iconSizePx = with(LocalDensity.current) { 40.dp.roundToPx() }
    val resolved by produceState(
        initialValue = ResolvedTargetApp(appName = packageName, icon = null),
        packageName,
        refreshKey,
    ) {
        value = withContext(Dispatchers.IO) {
            resolveInstalledApp(appContext, packageName, iconSizePx)?.let {
                ResolvedTargetApp(appName = it.appName, icon = it.icon)
            } ?: ResolvedTargetApp(appName = packageName, icon = null)
        }
    }
    return resolved
}

private fun resolveInstalledApp(
    context: Context,
    packageName: String,
    iconSizePx: Int,
): ResolvedInstalledApp? = runCatching {
    val pm = context.packageManager
    val info = pm.getApplicationInfo(packageName, 0)
    val label = pm.getApplicationLabel(info).toString().trim().ifEmpty { packageName }
    val bitmap = pm.getApplicationIcon(info).toBitmap(iconSizePx, iconSizePx).asImageBitmap()
    val hasLaunchIntent = pm.getLaunchIntentForPackage(packageName) != null
    ResolvedInstalledApp(
        packageName = packageName,
        appName = label,
        icon = bitmap,
        hasLaunchIntent = hasLaunchIntent,
    )
}.getOrNull()

private fun launchTargetApp(context: Context, packageName: String): Boolean {
    val launchIntent = context.packageManager.getLaunchIntentForPackage(packageName) ?: return false
    launchIntent.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
    return runCatching {
        context.startActivity(launchIntent)
        true
    }.getOrDefault(false)
}

@Composable
private fun TargetAppIcon(
    appName: String,
    icon: ImageBitmap?,
) {
    if (icon != null) {
        Image(
            bitmap = icon,
            contentDescription = appName,
            modifier = Modifier
                .size(40.dp)
                .clip(RoundedCornerShape(10.dp)),
        )
    } else {
        Box(
            modifier = Modifier
                .size(40.dp)
                .clip(CircleShape)
                .background(MaterialTheme.colorScheme.secondaryContainer),
            contentAlignment = Alignment.Center,
        ) {
            Text(
                text = appName.take(1).uppercase(),
                style = MaterialTheme.typography.titleMedium,
                fontWeight = FontWeight.SemiBold,
                color = MaterialTheme.colorScheme.onSecondaryContainer,
            )
        }
    }
}

@Composable
private fun TargetBadge(
    text: String,
    containerColor: Color,
    contentColor: Color,
) {
    Box(
        modifier = Modifier
            .clip(RoundedCornerShape(6.dp))
            .background(containerColor)
            .padding(horizontal = 6.dp, vertical = 2.dp),
    ) {
        Text(
            text = text,
            style = MaterialTheme.typography.labelSmall,
            color = contentColor,
        )
    }
}
