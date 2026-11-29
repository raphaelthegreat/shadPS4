// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <cstddef>
#include <iterator>

namespace Core {

template <typename T>
struct ForwardListNode {
    T* next{};
};

template <typename T, auto Link = &T::next>
class ForwardList {
public:
    class Iterator {
    public:
        using iterator_category = std::forward_iterator_tag;
        using value_type = T;
        using difference_type = std::ptrdiff_t;
        using pointer = T*;
        using reference = T&;

        Iterator() = default;

        reference operator*() const {
            return *entry;
        }

        pointer operator->() const {
            return entry;
        }

        Iterator& operator++() {
            entry = entry->*Link;
            return *this;
        }

        Iterator operator++(int) {
            auto prev = *this;
            ++*this;
            return prev;
        }

        bool operator==(const Iterator&) const = default;

    private:
        explicit Iterator(T* entry_) : entry{entry_} {}

        T* entry{};
        friend class ForwardList;
    };

    using iterator = Iterator;

    ForwardList() = default;
    ForwardList(const ForwardList&) = delete;
    ForwardList& operator=(const ForwardList&) = delete;

    iterator begin() const {
        return iterator{first};
    }

    iterator end() const {
        return {};
    }

    T& push_back(T& entry) {
        entry.*Link = nullptr;
        *last = &entry;
        last = &(entry.*Link);
        return entry;
    }

    T* unlink_after(T* previous) {
        auto* link = previous ? &(previous->*Link) : &first;
        auto* entry = *link;
        if (entry) {
            *link = entry->*Link;
            if (!*link) {
                last = link;
            }
            entry->*Link = nullptr;
        }
        return entry;
    }

private:
    T* first{};
    T** last{&first};
};

} // namespace Core
