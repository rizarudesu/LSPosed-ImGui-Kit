## Summary

Describe the change and which module(s) it affects (`app`, `hook/feature/subwaysurf`, `hook/runtime`, `domain`, `data`, or `app/src/main/cpp/`).

## Checklist

- [ ] Unit tests pass (`gradle :domain:test :hook:api:testDebugUnitTest :hook:runtime:testDebugUnitTest :app:testDebugUnitTest`)
- [ ] Debug APK builds cleanly (`gradle :app:assembleDebug`)
- [ ] `arm64-v8a` offsets remain guarded with `#if defined(__aarch64__)`
- [ ] Gameplay/wallet IL2CPP calls are queued to the Unity main thread
