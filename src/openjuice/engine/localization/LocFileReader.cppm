/**
 * @file LocFileReader.cppm
 * @module openjuice.engine.localization:LocFileReader
 * @brief Line-level reader shared by the localization file parsers.
 */
module;

#include "Macros.hpp"

export module openjuice.engine.localization:LocFileReader;

import stdx;

import :LocalizationError;

using stdx::fs::Path;
using stdx::io::InputFileStream;
using stdx::io::Scanner;

BEGIN_MODULE_NAMESPACE(openjuice::engine::localization);

/**
 * @class LocFileReader
 * @brief Reads localization files line by line and provides the shared line syntax rules.
 *
 * Blank lines, comment lines starting with "//" and the "[EOF]" marker are skipped.
 * Header lines are written as "&lt;KEY&gt;" and hold the key of the entry that follows.
 */
export class LocFileReader final {
public:
    static constexpr StringView COMMENT_PREFIX = "//"; ///< A comment prefix used in the localization files.
    static constexpr StringView EOF_MARKER = "[EOF]"; ///< A marker used to denote the end of the file.

    LocFileReader() = delete("LocFileReader is a utility class and cannot be instantiated.");

    /**
     * @brief Checks whether a line carries content rather than being blank, a comment or the end marker.
     * @param line The line to check.
     * @return True if the line should be processed.
     */
    [[nodiscard]]
    static bool isContent(const String& line) noexcept {
        return !line.empty() && !line.starts_with(COMMENT_PREFIX) && line != EOF_MARKER;
    }

    /**
     * @brief Checks whether a line is an entry header of the form "&lt;KEY&gt;".
     * @param line The line to check.
     * @return True if the line is a header.
     */
    [[nodiscard]]
    static bool isHeader(const String& line) noexcept {
        return line.length() >= 2 && line[0] == '<' && line[line.length() - 1] == '>';
    }

    /**
     * @brief Extracts the key from a header line, trimming whitespace inside the brackets.
     * @param line A line for which isHeader returned true.
     * @return The trimmed key.
     */
    [[nodiscard]]
    static String headerKey(const String& line) {
        String inner = line.substr(1, line.length() - 2);
        usize begin = 0;
        usize end = inner.length();
        while (begin < end && Character::is_whitespace(inner[begin])) {
            ++begin;
        }
        while (end > begin && Character::is_whitespace(inner[end - 1])) {
            --end;
        }
        return inner.substr(begin, end - begin);
    }

    /**
     * @brief Opens a file and calls a visitor for every content line in order.
     * @tparam Visitor A callable taking a const String& line.
     * @param filePath Path to the file.
     * @param visit The callable invoked for each content line.
     * @return An error if the file is missing or cannot be opened, otherwise nothing.
     */
    template <typename Visitor>
    [[nodiscard]]
    static Expected<void, ErrorDescription<LocalizationError>> forEachLine(const Path& filePath, Visitor&& visit) noexcept {
        if (!stdx::fs::exists(filePath)) {
            return Unexpected<ErrorDescription<LocalizationError>>(
                Tags::IN_PLACE,
                LocalizationError::FILE_NOT_FOUND,
                Ops::fmt("Failed to find file {}!", filePath)
            );
        }
        InputFileStream file(filePath);
        if (!file.is_open()) {
            return Unexpected<ErrorDescription<LocalizationError>>(
                Tags::IN_PLACE,
                LocalizationError::FILE_OPEN_FAILURE,
                Ops::fmt("Failed to open file {}!", filePath)
            );
        }

        Scanner scanner(file);
        while (Expected<String, Scanner::Error> lineResult = scanner.next_line()) {
            const String& line = *lineResult;
            if (isContent(line)) {
                visit(line);
            }
        }

        return {};
    }
};

END_MODULE_NAMESPACE();
