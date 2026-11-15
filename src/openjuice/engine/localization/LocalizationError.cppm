/**
 * @file LocalizationError.cppm
 * @module openjuice.engine.localization:LocalizationError
 * @brief Error codes shared by the localization classes.
 */
module;

#include "Macros.hpp"

export module openjuice.engine.localization:LocalizationError;

import stdx;

BEGIN_MODULE_NAMESPACE(openjuice::engine::localization);

/**
 * @enum LocalizationError
 * @brief Enumeration of errors occurring in localization lookups and file parsing.
 */
export enum class LocalizationError : u8 {
    EMPTY_KEY, ///< The key was empty
    INVALID_KEY, ///< The key did not map anywhere
    FILE_NOT_FOUND, ///< No such file was found
    FILE_OPEN_FAILURE, ///< The file could not be opened
    FILE_READ_FAILURE, ///< The file failed to parse
};

END_MODULE_NAMESPACE();

using openjuice::engine::localization::LocalizationError;

namespace stdx::fmt {
    template <>
    struct Formatter<LocalizationError> {
        constexpr FormatParseContext::iterator parse(FormatParseContext& ctx) noexcept {
            return ctx.begin();
        }

        FormatContext::iterator format(LocalizationError err, FormatContext& ctx) const {
            StringView name;
            switch (err) {
                case LocalizationError::EMPTY_KEY:
                    name = "Empty key";
                    break;
                case LocalizationError::INVALID_KEY:
                    name = "Invalid key";
                    break;
                case LocalizationError::FILE_NOT_FOUND:
                    name = "File not found";
                    break;
                case LocalizationError::FILE_OPEN_FAILURE:
                    name = "File open failure";
                    break;
                case LocalizationError::FILE_READ_FAILURE:
                    name = "File read failure";
                    break;
            }
            return format_to(ctx.out(), "{}", name);
        }
    };
}

SPECIALIZE_FORMATTER(LocalizationError);
