// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <atomic>
#include <concepts>
#include <cstddef>
#include <utility>

#include "common/types.h"

namespace Core {

class RefcountObject {
public:
    RefcountObject() = default;
    virtual ~RefcountObject() = default;

    RefcountObject(const RefcountObject&) = delete;
    RefcountObject& operator=(const RefcountObject&) = delete;
    RefcountObject(RefcountObject&&) = delete;
    RefcountObject& operator=(RefcountObject&&) = delete;

    void Acquire() const noexcept {
        refcount_.fetch_add(1, std::memory_order_acquire);
    }

    void Release() const noexcept {
        if (refcount_.fetch_sub(1, std::memory_order_acq_rel) == 1) {
            delete this;
        }
    }

    u32 Count() const noexcept {
        return refcount_.load(std::memory_order_relaxed);
    }

private:
    mutable std::atomic<u32> refcount_{0};
};

template <typename T>
class RefcountPtr {
public:
    constexpr RefcountPtr() noexcept = default;
    constexpr RefcountPtr(std::nullptr_t) noexcept {}

    explicit RefcountPtr(T* ptr) noexcept : ptr_(ptr) {
        if (ptr_) {
            ptr_->Acquire();
        }
    }

    RefcountPtr(const RefcountPtr& other) noexcept : ptr_(other.ptr_) {
        if (ptr_) {
            ptr_->Acquire();
        }
    }

    template <typename U>
        requires std::convertible_to<U*, T*>
    RefcountPtr(const RefcountPtr<U>& other) noexcept : ptr_(other.get()) {
        if (ptr_) {
            ptr_->Acquire();
        }
    }

    RefcountPtr(RefcountPtr&& other) noexcept : ptr_(std::exchange(other.ptr_, nullptr)) {}

    template <typename U>
        requires std::convertible_to<U*, T*>
    RefcountPtr(RefcountPtr<U>&& other) noexcept : ptr_(other.Detach()) {}

    ~RefcountPtr() {
        if (ptr_) {
            ptr_->Release();
        }
    }

    RefcountPtr& operator=(std::nullptr_t) noexcept {
        Reset();
        return *this;
    }

    RefcountPtr& operator=(const RefcountPtr& other) noexcept {
        if (this != &other) {
            RefcountPtr(other).Swap(*this);
        }
        return *this;
    }

    template <typename U>
        requires std::convertible_to<U*, T*>
    RefcountPtr& operator=(const RefcountPtr<U>& other) noexcept {
        RefcountPtr(other).Swap(*this);
        return *this;
    }

    RefcountPtr& operator=(RefcountPtr&& other) noexcept {
        if (this != &other) {
            RefcountPtr(std::move(other)).Swap(*this);
        }
        return *this;
    }

    template <typename U>
        requires std::convertible_to<U*, T*>
    RefcountPtr& operator=(RefcountPtr<U>&& other) noexcept {
        RefcountPtr(std::move(other)).Swap(*this);
        return *this;
    }

    void Reset(T* ptr = nullptr) noexcept {
        RefcountPtr(ptr).Swap(*this);
    }

    void Swap(RefcountPtr& other) noexcept {
        std::swap(ptr_, other.ptr_);
    }

    T* Detach() noexcept {
        return std::exchange(ptr_, nullptr);
    }

    T* get() const noexcept {
        return ptr_;
    }

    T* operator->() const noexcept {
        return ptr_;
    }

    T& operator*() const noexcept {
        return *ptr_;
    }

    explicit operator bool() const noexcept {
        return ptr_ != nullptr;
    }

    template <typename U>
    bool operator==(const RefcountPtr<U>& other) const noexcept {
        return ptr_ == other.get();
    }

    bool operator==(std::nullptr_t) const noexcept {
        return ptr_ == nullptr;
    }

private:
    T* ptr_{nullptr};
};

template <typename T, typename... Args>
RefcountPtr<T> MakeRefcount(Args&&... args) {
    return RefcountPtr<T>(new T(std::forward<Args>(args)...));
}

template <typename T, typename U>
RefcountPtr<T> StaticRefcountCast(const RefcountPtr<U>& ptr) noexcept {
    return RefcountPtr<T>(static_cast<T*>(ptr.get()));
}

} // namespace Core
