package com.riralab.tmpl.imgui

import com.google.common.truth.Truth.assertThat
import com.riralab.tmpl.imgui.domain.model.FeatureConfig
import com.riralab.tmpl.imgui.domain.model.FeatureKey
import com.riralab.tmpl.imgui.domain.model.ModuleStatus
import com.riralab.tmpl.imgui.domain.model.TargetPackage
import com.riralab.tmpl.imgui.domain.repository.FeatureConfigRepository
import com.riralab.tmpl.imgui.domain.repository.ModuleStatusRepository
import com.riralab.tmpl.imgui.ui.MainViewModel
import org.junit.Test

class MainViewModelTest {

    private class FakeModuleStatusRepository(
        var currentStatus: ModuleStatus,
    ) : ModuleStatusRepository {
        var clearCalls: Int = 0
            private set

        override fun getStatus(): ModuleStatus = currentStatus

        override fun clearLastAttached() {
            clearCalls += 1
            currentStatus = currentStatus.copy(
                lastAttachedPackage = null,
                lastAttachedHooker = null,
                lastAttachedAtMillis = null,
            )
        }
    }

    private class FakeFeatureConfigRepository(
        initial: Map<String, Boolean> = emptyMap(),
    ) : FeatureConfigRepository {
        private val values = initial.toMutableMap()

        override fun snapshot(): FeatureConfig = FeatureConfig(values.toMap())

        override fun setEnabled(key: String, enabled: Boolean) {
            values[key] = enabled
        }
    }

    @Test
    fun `inactive module exposes no active target and is not verified`() {
        val repo = FakeModuleStatusRepository(
            ModuleStatus(isModuleActive = false),
        )
        val configRepo = FakeFeatureConfigRepository()

        val vm = MainViewModel(repo, configRepo)

        assertThat(vm.state.value.moduleStatus.isModuleActive).isFalse()
        assertThat(vm.state.value.activeTargetPackage).isNull()
        assertThat(vm.state.value.isVerified).isFalse()
        assertThat(vm.state.value.isActivated).isFalse()
        assertThat(vm.state.value.launchCandidatePackages).isEmpty()
        assertThat(vm.state.value.isLaunchTargetDetected).isFalse()
    }

    @Test
    fun `inactive module hides launch candidates even when stale attached package exists`() {
        val repo = FakeModuleStatusRepository(
            ModuleStatus(
                isModuleActive = false,
                lastAttachedPackage = TargetPackage.SUBWAY_SURF,
                lastAttachedHooker = "SubwaySurfHooker",
            ),
        )
        val vm = MainViewModel(repo, FakeFeatureConfigRepository())

        assertThat(vm.state.value.launchCandidatePackages).isEmpty()
        assertThat(vm.state.value.isLaunchTargetDetected).isFalse()
    }

    @Test
    fun `active module without detected target falls back to registered target packages`() {
        val repo = FakeModuleStatusRepository(
            ModuleStatus(isModuleActive = true),
        )
        val vm = MainViewModel(repo, FakeFeatureConfigRepository())

        assertThat(vm.state.value.launchCandidatePackages).isEqualTo(TargetPackage.ALL)
        assertThat(vm.state.value.isLaunchTargetDetected).isFalse()
    }

    @Test
    fun `active module with detected registered target marks verified and registered`() {
        val repo = FakeModuleStatusRepository(
            ModuleStatus(
                isModuleActive = true,
                lastAttachedPackage = TargetPackage.SUBWAY_SURF,
                lastAttachedHooker = "SubwaySurfHooker",
            ),
        )
        val configRepo = FakeFeatureConfigRepository(mapOf(FeatureKey.IMGUI_ACTIVATED to true))

        val vm = MainViewModel(repo, configRepo)

        assertThat(vm.state.value.activeTargetPackage).isEqualTo(TargetPackage.SUBWAY_SURF)
        assertThat(vm.state.value.isTargetRegistered).isTrue()
        assertThat(vm.state.value.isVerified).isTrue()
        assertThat(vm.state.value.isActivated).isTrue()
    }

    @Test
    fun `active module with detected unregistered package marks target unregistered`() {
        val repo = FakeModuleStatusRepository(
            ModuleStatus(isModuleActive = true),
        )
        val configRepo = FakeFeatureConfigRepository()
        val vm = MainViewModel(repo, configRepo)
        assertThat(vm.state.value.activeTargetPackage).isNull()

        repo.currentStatus = ModuleStatus(
            isModuleActive = true,
            lastAttachedPackage = "com.example.game",
            lastAttachedHooker = "CustomHooker",
        )
        vm.refresh()

        assertThat(vm.state.value.activeTargetPackage).isEqualTo("com.example.game")
        assertThat(vm.state.value.isTargetRegistered).isFalse()
        assertThat(vm.state.value.isVerified).isTrue()
        assertThat(vm.state.value.launchCandidatePackages).containsExactly("com.example.game")
        assertThat(vm.state.value.isLaunchTargetDetected).isTrue()
    }

    @Test
    fun `setActivated persists boolean flag and updates ui state`() {
        val repo = FakeModuleStatusRepository(ModuleStatus(isModuleActive = true))
        val configRepo = FakeFeatureConfigRepository()
        val vm = MainViewModel(repo, configRepo)

        assertThat(vm.state.value.isActivated).isFalse()

        vm.setActivated(true)
        assertThat(vm.state.value.isActivated).isTrue()
        assertThat(configRepo.snapshot().isEnabled(FeatureKey.IMGUI_ACTIVATED)).isTrue()

        vm.setActivated(false)
        assertThat(vm.state.value.isActivated).isFalse()
        assertThat(configRepo.snapshot().isEnabled(FeatureKey.IMGUI_ACTIVATED)).isFalse()
    }

    @Test
    fun `clearStatus resets last attached target and refreshes state`() {
        val repo = FakeModuleStatusRepository(
            ModuleStatus(
                isModuleActive = true,
                lastAttachedPackage = TargetPackage.SUBWAY_SURF,
                lastAttachedHooker = "SubwaySurfHooker",
            ),
        )
        val configRepo = FakeFeatureConfigRepository()
        val vm = MainViewModel(repo, configRepo)

        vm.clearStatus()

        assertThat(repo.clearCalls).isEqualTo(1)
        assertThat(vm.state.value.activeTargetPackage).isNull()
        assertThat(vm.state.value.isVerified).isFalse()
        assertThat(vm.state.value.launchCandidatePackages).isEqualTo(TargetPackage.ALL)
        assertThat(vm.state.value.isLaunchTargetDetected).isFalse()
    }
}
