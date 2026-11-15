/**
 * @file LocFiles.cppm
 * @module openjuice.engine.localization:LocFiles
 * @brief Localization file classes that own their parsed contents.
 */
module;

#include "Macros.hpp"

export module openjuice.engine.localization:LocFiles;

import stdx;

import openjuice.engine.localization.Language;
import openjuice.engine.util;

import :LocalizationError;
import :LocFileReader;
import :LocTable;

using stdx::fs::Path;

BEGIN_MODULE_NAMESPACE(openjuice::engine::localization);

/**
 * @class AbstractLocFile
 * @brief Non-template base so differently-typed localization files can be handled uniformly.
 *
 * Owns the load/clear lifecycle but intentionally knows nothing about the value
 * type, which lets LocalizationService hold a mix of simple and record files and
 * load or clear them through one interface.
 *
 * @note Paths are resolved by the caller rather than here. Ops::fmt takes a
 * consteval format string, so the path template must be a compile-time constant,
 * which a stored member is not; LocalizationService owns the constexpr templates
 * and passes resolved paths in.
 */
export class AbstractLocFile {
protected:
    /**
     * @brief Parses the file at the given path into the owned table.
     * @param filePath The resolved path to parse.
     * @return An error representing the parsing failure, otherwise nothing.
     */
    [[nodiscard]]
    virtual Expected<void, ErrorDescription<LocalizationError>> parse(const Path& filePath) noexcept = 0;
public:
    virtual ~AbstractLocFile() = default;

    /**
     * @brief Loads a file, replacing any current contents.
     * @param filePath The resolved path to parse.
     * @return An error representing the parsing failure, otherwise nothing.
     */
    [[nodiscard]]
    Expected<void, ErrorDescription<LocalizationError>> load(const Path& filePath) noexcept {
        clear();
        return parse(filePath);
    }

    /**
     * @brief Parses an additional file into this one without clearing existing contents.
     *
     * Used when several files share one table, such as cards.txt and cards_2.txt.
     * Later entries overwrite earlier ones with the same key.
     *
     * @param filePath The resolved path to parse.
     * @return An error representing the parsing failure, otherwise nothing.
     */
    [[nodiscard]]
    Expected<void, ErrorDescription<LocalizationError>> loadInto(const Path& filePath) noexcept {
        return parse(filePath);
    }

    /**
     * @brief Removes all parsed entries.
     */
    virtual void clear() noexcept = 0;
};

/**
 * @class LocFile
 * @brief Typed base owning the table for a localization file.
 * @tparam V The value type stored for each key.
 *
 * Subclasses implement the schema-specific parsing and expose typed lookups
 * over the owned table.
 */
export template <typename V>
class LocFile : public AbstractLocFile {
protected:
    LocTable<V> table; ///< The parsed contents of the file.
public:
    void clear() noexcept override {
        table.clear();
    }
};

/**
 * @class SimpleLocFile
 * @brief A localization file in the form:
 * @code
 * < KEY >
 * Value text
 * @endcode
 */
export class SimpleLocFile final : public LocFile<String> {
protected:
    [[nodiscard]]
    Expected<void, ErrorDescription<LocalizationError>> parse(const Path& filePath) noexcept override {
        String currentKey;
        bool expectingValue = false;

        return LocFileReader::forEachLine(filePath, [&](const String& line) -> void {
            if (LocFileReader::isHeader(line)) {
                currentKey = LocFileReader::headerKey(line);
                expectingValue = true;
            } else if (expectingValue) {
                table.set(currentKey, util::unescapeText(line));
                expectingValue = false;
            }
        });
    }
public:
    /**
     * @brief Gets the text stored under a key.
     * @param key The lookup key.
     * @return The text, otherwise the error representing the key failure.
     */
    [[nodiscard]]
    Expected<String, LocalizationError> get(StringView key) const noexcept {
        return table.get(key);
    }
};

/**
 * @struct LocRecord
 * @brief Localized text of a single entry, such as a card or a unit.
 */
export struct LocRecord final {
    String name; ///< The display name.
    String description; ///< The description text.
    String flavor; ///< The flavor text.
};

/**
 * @class RecordLocFile
 * @brief A localization file in the form:
 * @code
 * < KEY >
 * name=Display name
 * descr=Description text
 * flavor=Flavor text
 * @endcode
 */
export class RecordLocFile final : public LocFile<LocRecord> {
public:
    /**
     * @enum FilterFor
     * @brief Decides which parsed records are kept in the table, filtering for only the chosen kind.
     */
    enum class FilterFor : u8 {
        ALL, ///< Keep every record, including those without a name.
        NAMED_ONLY, ///< Keep only records with a non-empty name.
    };
private:
    FilterFor filterFor; ///< Which records to keep when parsing.
protected:
    [[nodiscard]]
    Expected<void, ErrorDescription<LocalizationError>> parse(const Path& filePath) noexcept override {
        String currentKey;
        LocRecord current;

        auto flush = [&] -> void {
            if (currentKey.empty()) {
                return;
            }
            if (filterFor == FilterFor::NAMED_ONLY && current.name.empty()) {
                return;
            }
            table.set(currentKey, current);
        };

        Expected<void, ErrorDescription<LocalizationError>> result = LocFileReader::forEachLine(filePath, [&](const String& line) -> void {
            if (LocFileReader::isHeader(line)) {
                flush();
                currentKey = LocFileReader::headerKey(line);
                current = LocRecord();
            } else if (line.starts_with("name=")) {
                current.name = util::unescapeText(line.substr(5));
            } else if (line.starts_with("descr=")) {
                current.description = util::unescapeText(line.substr(6));
            } else if (line.starts_with("flavor=")) {
                current.flavor = util::unescapeText(line.substr(7));
            }
        });

        if (!result.has_value()) {
            return result;
        }

        flush();
        return {};
    }
public:
    /**
     * @brief Constructs a record file with the given entry filter.
     * @param filterFor Which records to keep when parsing.
     */
    explicit RecordLocFile(FilterFor filterFor = FilterFor::ALL) noexcept:
        filterFor{filterFor} {}

    /**
     * @brief Gets a record name by key.
     * @param key The lookup key.
     * @return The name, otherwise the error representing the key failure.
     */
    [[nodiscard]]
    Expected<String, LocalizationError> getName(StringView key) const noexcept {
        return table.project(key, &LocRecord::name);
    }

    /**
     * @brief Gets a record description by key.
     * @param key The lookup key.
     * @return The description, otherwise the error representing the key failure.
     */
    [[nodiscard]]
    Expected<String, LocalizationError> getDescription(StringView key) const noexcept {
        return table.project(key, &LocRecord::description);
    }

    /**
     * @brief Gets a record flavor text by key.
     * @param key The lookup key.
     * @return The flavor text, otherwise the error representing the key failure.
     */
    [[nodiscard]]
    Expected<String, LocalizationError> getFlavor(StringView key) const noexcept {
        return table.project(key, &LocRecord::flavor);
    }
};

END_MODULE_NAMESPACE();
