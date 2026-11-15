/**
 * @file LocTable.cppm
 * @module openjuice.engine.localization:LocTable
 * @brief Generic key-to-value table used to store localized text.
 */
module;

#include "Macros.hpp"

export module openjuice.engine.localization:LocTable;

import stdx;

import :LocalizationError;

using stdx::collections::HashMap;

BEGIN_MODULE_NAMESPACE(openjuice::engine::localization);

/**
 * @class LocTable
 * @brief Keyed lookup table holding localized values.
 * @tparam V The type stored under each key.
 */
export template <typename V>
class LocTable final {
private:
    HashMap<String, V> entries; ///< The stored entries.
public:
    /**
     * @brief Gets the value stored under a key.
     * @param key The lookup key.
     * @return The value, otherwise the error representing the key failure.
     */
    [[nodiscard]]
    Expected<V, LocalizationError> get(StringView key) const noexcept {
        if (key.empty()) {
            return Unexpected(LocalizationError::EMPTY_KEY);
        }

        if (auto it = entries.find(String(key)); it != entries.end()) {
            return it->second;
        } else {
            return Unexpected(LocalizationError::INVALID_KEY);
        }
    }

    /**
     * @brief Gets a single member of the value stored under a key.
     * @tparam Mem The type of the member.
     * @param key The lookup key.
     * @param member Pointer to the member to read.
     * @return The member value, otherwise the error representing the key failure.
     */
    template <typename Mem>
    [[nodiscard]]
    Expected<Mem, LocalizationError> project(StringView key, Mem V::* member) const noexcept {
        if (key.empty()) {
            return Unexpected(LocalizationError::EMPTY_KEY);
        }

        if (auto it = entries.find(String(key)); it != entries.end()) {
            return Ops::invoke(member, it->second);
        } else {
            return Unexpected(LocalizationError::INVALID_KEY);
        }
    }

    /**
     * @brief Stores a value under a key, replacing any previous value.
     * @param key The key to store under.
     * @param value The value to store.
     */
    void set(StringView key, V value) {
        entries[String(key)] = Ops::move(value);
    }

    /**
     * @brief Removes all entries.
     */
    void clear() noexcept {
        entries.clear();
    }
};

END_MODULE_NAMESPACE();
