/*
 * Copyright (c) 2026 Rizaru-Riralabs (https://github.com/rizarudesu/LSPosed-ImGui-Kit)
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <cstdint>
#include <utility>

template <typename T>
class Pointer;

template <typename R, typename... Args>
class Pointer<R(Args...)> {
public:
    Pointer() = default;
    explicit Pointer(uintptr_t offset)
        : m_Function(reinterpret_cast<R (*)(Args...)>(offset)) {}

    inline Pointer &operator=(uintptr_t offset) {
        m_Function = reinterpret_cast<R (*)(Args...)>(offset);
        return *this;
    }

    inline bool isValid() const {
        return m_Function != nullptr;
    }

    inline R operator()(Args... args) const {
        return m_Function(std::forward<Args>(args)...);
    }

private:
    R (*m_Function)(Args...) = nullptr;
};
