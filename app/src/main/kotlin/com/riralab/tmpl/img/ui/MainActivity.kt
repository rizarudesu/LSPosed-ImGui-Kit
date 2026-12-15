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
import androidx.activity.enableEdgeToEdge
import androidx.activity.viewModels
import androidx.compose.animation.animateContentSize
import androidx.compose.foundation.BorderStroke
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
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.selection.toggleable
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.Button
import androidx.compose.material3.CircularProgressIndicator
import androidx.compose.material3.ExperimentalMaterial3Api
import androidx.compose.material3.HorizontalDivider
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.Scaffold
import androidx.compose.material3.Surface
import androidx.compose.material3.Switch
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.material3.TopAppBar
import androidx.compose.material3.TopAppBarDefaults
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.produceState
import androidx.compose.runtime.saveable.rememberSaveable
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
import androidx.compose.ui.semantics.Role
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import androidx.core.graphics.drawable.toBitmap
import androidx.lifecycle.compose.collectAsStateWithLifecycle
import com.riralab.tmpl.imgui.ModuleApplication
import com.riralab.tmpl.imgui.R
import com.riralab.tmpl.imgui.ui.theme.ModuleTheme
import com.riralab.tmpl.imgui.ui.theme.ModuleThemeTokens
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
        enableEdgeToEdge()
        super.onCreate(savedInstanceState)
        setContent {
            ModuleTheme {
                Surface(
                    modifier = Modifier.fillMaxSize(),
                    color = MaterialTheme.colorScheme.background,
                ) {
                    val state by viewModel.state.collectAsStateWithLifecycle()
                    HomeScreen(
                        state = state,
                        refreshKey = resumeTick,
                        onRefresh = {
                            viewModel.refresh()
                            resumeTick += 1
                        },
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

private sealed interface LaunchTargetState {
    data object Loading : LaunchTargetState
    data class Ready(val app: ResolvedInstalledApp) : LaunchTargetState
    data object Unavailable : LaunchTargetState
}

@OptIn(ExperimentalMaterial3Api::class)
@Composable
private fun HomeScreen(
    state: MainUiState,
    refreshKey: Int,
    onRefresh: () -> Unit,
    onToggleActivated: (Boolean) -> Unit,
) {
    val context = LocalContext.current
    val launchState = rememberResolvedLaunchTargetState(
        isModuleActive = state.moduleStatus.isModuleActive,
        candidatePackages = state.launchCandidatePackages,
        refreshKey = refreshKey,
    )

    Scaffold(
        containerColor = MaterialTheme.colorScheme.background,
        topBar = {
            TopAppBar(
                colors = TopAppBarDefaults.topAppBarColors(
                    containerColor = MaterialTheme.colorScheme.background,
                    titleContentColor = MaterialTheme.colorScheme.onBackground,
                ),
                title = {
                    Text(
                        text = stringResource(R.string.home_title),
                        style = MaterialTheme.typography.titleLarge,
                        maxLines = 1,
                        overflow = TextOverflow.Ellipsis,
                    )
                },
                actions = {
                    OutlinedButton(
                        onClick = onRefresh,
                        shape = RoundedCornerShape(10.dp),
                        border = BorderStroke(1.dp, MaterialTheme.colorScheme.outlineVariant),
                        contentPadding = PaddingValues(horizontal = 12.dp, vertical = 0.dp),
                        modifier = Modifier
                            .padding(end = 12.dp)
                            .heightIn(min = 44.dp),
                    ) {
                        Text(
                            text = stringResource(R.string.action_refresh),
                            style = MaterialTheme.typography.labelMedium,
                        )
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
                .padding(horizontal = 16.dp, vertical = 8.dp),
            verticalArrangement = Arrangement.spacedBy(12.dp),
        ) {
            ModuleStatusBanner(state = state)

            LauncherControlPanel(
                isModuleActive = state.moduleStatus.isModuleActive,
                activated = state.isActivated,
                launchState = launchState,
                onToggleActivated = onToggleActivated,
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

            Text(
                text = stringResource(R.string.launcher_footer_credit),
                style = MaterialTheme.typography.labelSmall,
                color = MaterialTheme.colorScheme.onSurfaceVariant,
                modifier = Modifier.padding(horizontal = 4.dp, vertical = 2.dp),
            )
        }
    }
}

@Composable
private fun ModuleStatusBanner(state: MainUiState) {
    val status = state.moduleStatus
    val activeTarget = state.activeTargetPackage
    val statusColors = ModuleThemeTokens.statusColors

    val containerColor: Color
    val contentColor: Color
    val dotColor: Color
    val borderColor: Color
    val title: String
    val summary: String

    when {
        !status.isModuleActive -> {
            containerColor = statusColors.inactiveContainer
            contentColor = statusColors.onInactiveContainer
            dotColor = statusColors.inactiveDot
            borderColor = statusColors.inactiveBorder
            title = stringResource(R.string.lsp_status_inactive_title)
            summary = stringResource(R.string.lsp_status_inactive_summary)
        }

        state.isVerified && activeTarget != null -> {
            containerColor = statusColors.verifiedContainer
            contentColor = statusColors.onVerifiedContainer
            dotColor = statusColors.verifiedDot
            borderColor = statusColors.verifiedBorder
            title = stringResource(R.string.lsp_status_verified_title)
            val hookerName = status.lastAttachedHooker ?: stringResource(R.string.lsp_status_default_hooker)
            summary = stringResource(R.string.lsp_status_verified_body, hookerName, activeTarget)
        }

        else -> {
            containerColor = statusColors.awaitingContainer
            contentColor = statusColors.onAwaitingContainer
            dotColor = statusColors.awaitingDot
            borderColor = statusColors.awaitingBorder
            title = stringResource(R.string.lsp_status_active_awaiting_title)
            summary = stringResource(R.string.lsp_status_active_no_target)
        }
    }

    var guideExpanded by rememberSaveable { mutableStateOf(false) }

    Surface(
        modifier = Modifier
            .fillMaxWidth()
            .animateContentSize(),
        shape = RoundedCornerShape(14.dp),
        color = containerColor,
        contentColor = contentColor,
        border = BorderStroke(1.dp, borderColor),
        shadowElevation = 0.dp,
    ) {
        Column(modifier = Modifier.padding(horizontal = 14.dp, vertical = 12.dp)) {
            Row(
                modifier = Modifier.fillMaxWidth(),
                verticalAlignment = Alignment.CenterVertically,
                horizontalArrangement = Arrangement.SpaceBetween,
            ) {
                Row(
                    modifier = Modifier.weight(1f),
                    verticalAlignment = Alignment.CenterVertically,
                ) {
                    Box(
                        modifier = Modifier
                            .size(8.dp)
                            .clip(CircleShape)
                            .background(dotColor),
                    )
                    Spacer(Modifier.width(8.dp))
                    Text(
                        text = title,
                        style = MaterialTheme.typography.titleSmall,
                        maxLines = 1,
                        overflow = TextOverflow.Ellipsis,
                    )
                }
                if (!status.isModuleActive) {
                    TextButton(
                        onClick = { guideExpanded = !guideExpanded },
                        contentPadding = PaddingValues(horizontal = 10.dp, vertical = 0.dp),
                        modifier = Modifier.heightIn(min = 44.dp),
                    ) {
                        Text(
                            text = stringResource(
                                if (guideExpanded) R.string.action_hide_guide else R.string.action_show_guide,
                            ),
                            style = MaterialTheme.typography.labelMedium,
                            color = contentColor,
                        )
                    }
                }
            }
            Spacer(Modifier.height(4.dp))
            Text(
                text = summary,
                style = MaterialTheme.typography.bodySmall,
            )
            if (!status.isModuleActive && guideExpanded) {
                Spacer(Modifier.height(8.dp))
                HorizontalDivider(color = borderColor)
                Spacer(Modifier.height(8.dp))
                Text(
                    text = stringResource(R.string.lsp_status_inactive_steps),
                    style = MaterialTheme.typography.bodySmall,
                )
            }
        }
    }
}

@Composable
private fun LauncherControlPanel(
    isModuleActive: Boolean,
    activated: Boolean,
    launchState: LaunchTargetState,
    onToggleActivated: (Boolean) -> Unit,
    onOpenApp: (String) -> Unit,
) {
    Surface(
        modifier = Modifier.fillMaxWidth(),
        shape = RoundedCornerShape(14.dp),
        color = MaterialTheme.colorScheme.surface,
        contentColor = MaterialTheme.colorScheme.onSurface,
        border = BorderStroke(1.dp, MaterialTheme.colorScheme.outlineVariant),
        shadowElevation = 0.dp,
    ) {
        Column(modifier = Modifier.fillMaxWidth()) {
            Row(
                modifier = Modifier
                    .fillMaxWidth()
                    .heightIn(min = 64.dp)
                    .toggleable(
                        value = activated,
                        role = Role.Switch,
                        onValueChange = onToggleActivated,
                    )
                    .padding(horizontal = 16.dp, vertical = 14.dp),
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
                    )
                    Spacer(Modifier.height(2.dp))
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
                    onCheckedChange = null,
                )
            }

            if (isModuleActive) {
                HorizontalDivider(color = MaterialTheme.colorScheme.outlineVariant)
                LaunchTargetRow(
                    launchState = launchState,
                    onOpenApp = onOpenApp,
                )
            }
        }
    }
}

@Composable
private fun LaunchTargetRow(
    launchState: LaunchTargetState,
    onOpenApp: (String) -> Unit,
) {
    when (launchState) {
        LaunchTargetState.Loading -> {
            Row(
                modifier = Modifier
                    .fillMaxWidth()
                    .heightIn(min = 60.dp)
                    .padding(horizontal = 16.dp, vertical = 12.dp),
                verticalAlignment = Alignment.CenterVertically,
            ) {
                CircularProgressIndicator(
                    modifier = Modifier.size(18.dp),
                    strokeWidth = 2.dp,
                    color = MaterialTheme.colorScheme.primary,
                )
                Spacer(Modifier.width(12.dp))
                Text(
                    text = stringResource(R.string.open_apps_loading),
                    style = MaterialTheme.typography.bodySmall,
                    color = MaterialTheme.colorScheme.onSurfaceVariant,
                )
            }
        }

        is LaunchTargetState.Ready -> {
            val target = launchState.app
            Row(
                modifier = Modifier
                    .fillMaxWidth()
                    .heightIn(min = 64.dp)
                    .padding(horizontal = 16.dp, vertical = 12.dp),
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
                Button(
                    onClick = { onOpenApp(target.packageName) },
                    shape = RoundedCornerShape(10.dp),
                    contentPadding = PaddingValues(horizontal = 16.dp, vertical = 0.dp),
                    modifier = Modifier.heightIn(min = 44.dp),
                ) {
                    Text(
                        text = stringResource(R.string.open_apps_button),
                        style = MaterialTheme.typography.labelMedium,
                        fontWeight = FontWeight.SemiBold,
                    )
                }
            }
        }

        LaunchTargetState.Unavailable -> {
            Row(
                modifier = Modifier
                    .fillMaxWidth()
                    .heightIn(min = 56.dp)
                    .padding(horizontal = 16.dp, vertical = 12.dp),
                verticalAlignment = Alignment.CenterVertically,
            ) {
                Text(
                    text = stringResource(R.string.open_apps_unavailable),
                    style = MaterialTheme.typography.bodySmall,
                    color = MaterialTheme.colorScheme.onSurfaceVariant,
                )
            }
        }
    }
}

@Composable
private fun rememberResolvedLaunchTargetState(
    isModuleActive: Boolean,
    candidatePackages: List<String>,
    refreshKey: Int,
): LaunchTargetState {
    val context = LocalContext.current
    val appContext = context.applicationContext ?: context
    val iconSizePx = with(LocalDensity.current) { 40.dp.roundToPx() }
    val resolved by produceState<LaunchTargetState>(
        initialValue = if (isModuleActive) LaunchTargetState.Loading else LaunchTargetState.Unavailable,
        isModuleActive,
        candidatePackages,
        refreshKey,
    ) {
        if (!isModuleActive || candidatePackages.isEmpty()) {
            value = LaunchTargetState.Unavailable
        } else {
            value = LaunchTargetState.Loading
            val app = withContext(Dispatchers.IO) {
                candidatePackages.firstNotNullOfOrNull { pkg ->
                    resolveInstalledApp(appContext, pkg, iconSizePx)?.takeIf { it.hasLaunchIntent }
                }
            }
            value = if (app != null) LaunchTargetState.Ready(app) else LaunchTargetState.Unavailable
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
    val shape = RoundedCornerShape(10.dp)
    if (icon != null) {
        Image(
            bitmap = icon,
            contentDescription = appName,
            modifier = Modifier
                .size(40.dp)
                .clip(shape),
        )
    } else {
        Box(
            modifier = Modifier
                .size(40.dp)
                .clip(shape)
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
