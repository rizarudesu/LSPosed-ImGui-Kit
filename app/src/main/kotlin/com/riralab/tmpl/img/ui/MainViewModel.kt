/*
 * Copyright (c) 2026 Rizaru-Riralabs (https://github.com/rizarudesu/LSPosed-ImGui-Kit)
 * SPDX-License-Identifier: MIT
 */

package com.riralab.tmpl.imgui.ui

import androidx.lifecycle.ViewModel
import androidx.lifecycle.ViewModelProvider
import com.riralab.tmpl.imgui.domain.model.FeatureKey
import com.riralab.tmpl.imgui.domain.model.ModuleStatus
import com.riralab.tmpl.imgui.domain.model.TargetPackage
import com.riralab.tmpl.imgui.domain.repository.FeatureConfigRepository
import com.riralab.tmpl.imgui.domain.repository.ModuleStatusRepository
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.flow.update

data class MainUiState(
    val moduleStatus: ModuleStatus = ModuleStatus(isModuleActive = false),
    val isActivated: Boolean = false,
) {
    val activeTargetPackage: String?
        get() = moduleStatus.lastAttachedPackage

    val isTargetRegistered: Boolean
        get() = activeTargetPackage != null && activeTargetPackage in TargetPackage.ALL

    val isVerified: Boolean
        get() = moduleStatus.isVerifiedFor(activeTargetPackage)

    val launchCandidatePackages: List<String>
        get() = if (!moduleStatus.isModuleActive) {
            emptyList()
        } else {
            activeTargetPackage?.let(::listOf) ?: TargetPackage.ALL
        }

    val isLaunchTargetDetected: Boolean
        get() = moduleStatus.isModuleActive && activeTargetPackage != null
}

class MainViewModel(
    private val moduleStatusRepository: ModuleStatusRepository,
    private val featureConfigRepository: FeatureConfigRepository,
) : ViewModel() {

    private val _state = MutableStateFlow(loadState())
    val state: StateFlow<MainUiState> = _state.asStateFlow()

    fun refresh() {
        _state.value = loadState()
    }

    fun setActivated(enabled: Boolean) {
        featureConfigRepository.setEnabled(FeatureKey.IMGUI_ACTIVATED, enabled)
        _state.update { it.copy(isActivated = enabled) }
    }

    fun clearStatus() {
        moduleStatusRepository.clearLastAttached()
        refresh()
    }

    private fun loadState(): MainUiState = MainUiState(
        moduleStatus = moduleStatusRepository.getStatus(),
        isActivated = featureConfigRepository.snapshot().isEnabled(FeatureKey.IMGUI_ACTIVATED),
    )

    class Factory(
        private val moduleStatusRepository: ModuleStatusRepository,
        private val featureConfigRepository: FeatureConfigRepository,
    ) : ViewModelProvider.Factory {
        @Suppress("UNCHECKED_CAST")
        override fun <T : ViewModel> create(modelClass: Class<T>): T =
            MainViewModel(moduleStatusRepository, featureConfigRepository) as T
    }
}
