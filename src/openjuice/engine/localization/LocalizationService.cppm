/**
 * @file LocalizationService.cppm
 * @module openjuice.engine.localization:LocalizationService
 * @brief Module file for managing parsing text from files.
 *
 * This file contains the implementation of the LocalizationService class.
 */
module;

#include "Macros.hpp"

export module openjuice.engine.localization:LocalizationService;

import stdx;

import openjuice.engine.localization.Language;
import openjuice.engine.settings;
import openjuice.engine.util;

import :LocFiles;
import :LocalizationError;

using stdx::collections::Vector;
using stdx::core::ReferenceWrapper;
using stdx::fs::Path;
using stdx::inject::Inject;
using stdx::inject::Named;
using stdx::inject::Singleton;
using stdx::mem::SharedPointer;
using stdx::meta::reflect::Class;
using stdx::net::Uri;
using stdx::util::logging::Logger;

using openjuice::engine::settings::SettingsService;

BEGIN_MODULE_NAMESPACE(openjuice::engine::localization);

/**
 * @class LocalizationService
 * @brief Service class for loading localization and game initialization.
 */
export class [[=Singleton]] LocalizationService final {
public:
    static constexpr StringView PATH_ABILITIES_FILE = "./assets/define/{:s}/abilities.txt"; ///< File containing ability localization.
    static constexpr StringView PATH_CARDARTISTS_FILE = "./assets/define/{:s}/cardartists.txt"; ///< File containing card artist localization.
    static constexpr StringView PATH_CARDS_FILE = "./assets/define/{:s}/cards.txt"; ///< File containing main cards localization.
    static constexpr StringView PATH_CARDS_2_FILE = "./assets/define/{:s}/cards_2.txt"; ///< File containing secondary cards localization.
    static constexpr StringView PATH_CARDS_BOUNTY_FILE = "./assets/define/{:s}/cards_bounty.txt"; ///< File containing bounty mode card localization.
    static constexpr StringView PATH_CARDS_COOP_FILE = "./assets/define/{:s}/cards_coop.txt"; ///< File containing co-op mode card localization.
    static constexpr StringView PATH_CARDS_EFFECT_COOP_FILE = "./assets/define/{:s}/cards_effect_coop.txt"; ///< File containing co-op mode card effect localization.
    static constexpr StringView PATH_CARDS_EFFECT_FILE = "./assets/define/{:s}/cards_effect.txt"; ///< File containing general card effect localization.
    static constexpr StringView PATH_CARDS_MISC_FILE = "./assets/define/{:s}/cards_misc.txt"; ///< File containing miscellaneous cards localization.
    static constexpr StringView PATH_CARDS_MUSHROOM_FILE = "./assets/define/{:s}/cards_mushroom.txt"; ///< File containing mushroom cards localization.
    static constexpr StringView PATH_CHALLENGES_FILE = "./assets/define/{:s}/challenges.txt"; ///< File containing challenge localization.
    static constexpr StringView PATH_CHAOS_MUTATORS_FILE = "./assets/define/{:s}/chaos_mutators.txt"; ///< File containing chaos mutator localization.
    static constexpr StringView PATH_CHARACTERSELECT_FILE = "./assets/define/{:s}/characterselect.txt"; ///< File containing character selection localization.
    static constexpr StringView PATH_CODEX_FILE = "./assets/define/{:s}/codex.txt"; ///< File containing codex/lore localization.
    static constexpr StringView PATH_COMMENT_FILE = "./assets/define/{:s}/comment.txt"; ///< File containing UI comments and messages.
    static constexpr StringView PATH_CONFIG_FILE = "./assets/define/{:s}/config.txt"; ///< File containing configuration settings localization.
    static constexpr StringView PATH_CONSUMABLES_FILE = "./assets/define/{:s}/consumables.txt"; ///< File containing consumable item localization.
    static constexpr StringView PATH_ERROR_FILE = "./assets/define/{:s}/error.txt"; ///< File containing error messages.
    static constexpr StringView PATH_EVENTNAMES_FILE = "./assets/define/{:s}/eventnames.txt"; ///< File containing event name localization.
    static constexpr StringView PATH_FIELDEVENTS_FILE = "./assets/define/{:s}/fieldevents.txt"; ///< File containing field event localization.
    static constexpr StringView PATH_FIELDNAMES_FILE = "./assets/define/{:s}/fieldnames.txt"; ///< File containing field name localization.
    static constexpr StringView PATH_GAME_MESSAGE_FILE = "./assets/define/{:s}/game_message.txt"; ///< File containing game message localization.
    static constexpr StringView PATH_GAME_NORMA_FILE = "./assets/define/{:s}/game_norma.txt"; ///< File containing norma level localization.
    static constexpr StringView PATH_GAME_SYSTEM_FILE = "./assets/define/{:s}/game_system.txt"; ///< File containing game system messages.
    static constexpr StringView PATH_GAME_TUTORIAL_FILE = "./assets/define/{:s}/game_tutorial.txt"; ///< File containing tutorial messages.
    static constexpr StringView PATH_LAUNCHER_FILE = "./assets/define/{:s}/launcher.txt"; ///< File containing launcher localization.
    static constexpr StringView PATH_MENUSCREENS_FILE = "./assets/define/{:s}/menuscreens.txt"; ///< File containing menu screen localization.
    static constexpr StringView PATH_MIXERS_FILE = "./assets/define/{:s}/mixers.txt"; ///< File containing mixer localization.
    static constexpr StringView PATH_MULTIPLAYER_FILE = "./assets/define/{:s}/multiplayer.txt"; ///< File containing multiplayer localization.
    static constexpr StringView PATH_PETS_FILE = "./assets/define/{:s}/pets.txt"; ///< File containing pet localization.
    static constexpr StringView PATH_PINS_FILE = "./assets/define/{:s}/pins.txt"; ///< File containing pin localization.
    static constexpr StringView PATH_PROFILE_FILE = "./assets/define/{:s}/profile.txt"; ///< File containing profile localization.
    static constexpr StringView PATH_RESULT_FILE = "./assets/define/{:s}/result.txt"; ///< File containing result screen localization.
    static constexpr StringView PATH_SHOP_FILE = "./assets/define/{:s}/shop.txt"; ///< File containing shop localization.
    static constexpr StringView PATH_UNIT_GAMES_FILE = "./assets/define/{:s}/unitgames.txt"; ///< File containing unit game localization.
    static constexpr StringView PATH_UNITS_FILE = "./assets/define/{:s}/units.txt"; ///< File containing unit localization.
    static constexpr StringView PATH_VOICEACTORS_FILE = "./assets/define/{:s}/voiceactors.txt"; ///< File containing voice actor localization.

    static inline const Uri ORANGE_JUICE_WIKI_URL = "https://orangejuice.wiki"_uri; ///< The URL for the 100% Orange Juice! wiki

    using Error = LocalizationError; ///< Errors occurring in LocalizationService operations.
private:
    SharedPointer<Logger> logger; ///< The logger instance.

    RecordLocFile cards; ///< Card name, description and flavor texts, keyed by card key.
    RecordLocFile units{RecordLocFile::FilterFor::NAMED_ONLY}; ///< Unit name and description texts, keyed by unit key.
    SimpleLocFile cardArtistNames; ///< All card artist names.
    SimpleLocFile commentTexts; ///< All comment texts.
    SimpleLocFile configTexts; ///< All config menu texts.
    SimpleLocFile errorTexts; ///< All error messages.
    SimpleLocFile fieldNames; ///< All field names.
    SimpleLocFile gameMessages; ///< All game messages.
    SimpleLocFile gameNormaTexts; ///< All messages issued during norma.
    SimpleLocFile gameSystemTexts; ///< All game system texts.
    SimpleLocFile menuScreenTexts; ///< All menu screen texts.
    SimpleLocFile resultTexts; ///< All result screen texts.
    SimpleLocFile voiceActorNames; ///< All voice actor names.

    Language language; ///< The language code currently being used by the game.

    /**
     * @brief Collects every localization file as a non-owning reference, for uniform load and clear.
     * @return References to the files owned by this service.
     */
    [[nodiscard]]
    Vector<ReferenceWrapper<AbstractLocFile>> allFiles() noexcept {
        return {
            Ops::ref<AbstractLocFile>(cards),
            Ops::ref<AbstractLocFile>(units),
            Ops::ref<AbstractLocFile>(cardArtistNames),
            Ops::ref<AbstractLocFile>(commentTexts),
            Ops::ref<AbstractLocFile>(configTexts),
            Ops::ref<AbstractLocFile>(errorTexts),
            Ops::ref<AbstractLocFile>(fieldNames),
            Ops::ref<AbstractLocFile>(gameMessages),
            Ops::ref<AbstractLocFile>(gameNormaTexts),
            Ops::ref<AbstractLocFile>(gameSystemTexts),
            Ops::ref<AbstractLocFile>(menuScreenTexts),
            Ops::ref<AbstractLocFile>(resultTexts),
            Ops::ref<AbstractLocFile>(voiceActorNames),
        };
    }

    /**
     * @brief Initializes all localization files by parsing their respective paths.
     * @return True if every file loaded successfully.
     *
     * @note Each Ops::fmt call must name a path constant inline: the format string
     * is consteval, so it cannot be forwarded through a helper parameter.
     */
    [[nodiscard]]
    bool init() noexcept {
        #ifndef NDEBUG
        logger->debug("Now loading localization contents...");
        #endif

        bool successful = true;

        auto check = [&](Expected<void, ErrorDescription<Error>> result) -> void {
            if (!result.has_value()) {
                logger->warn("Failed to load file, error {}!", result.error().message());
                successful = false;
            }
        };

        check(cards.load(Ops::fmt(PATH_CARDS_FILE, language)));
        check(cards.loadInto(Ops::fmt(PATH_CARDS_2_FILE, language)));
        check(units.load(Ops::fmt(PATH_UNITS_FILE, language)));
        check(cardArtistNames.load(Ops::fmt(PATH_CARDARTISTS_FILE, language)));
        check(commentTexts.load(Ops::fmt(PATH_COMMENT_FILE, language)));
        check(configTexts.load(Ops::fmt(PATH_CONFIG_FILE, language)));
        check(errorTexts.load(Ops::fmt(PATH_ERROR_FILE, language)));
        check(fieldNames.load(Ops::fmt(PATH_FIELDNAMES_FILE, language)));
        check(gameMessages.load(Ops::fmt(PATH_GAME_MESSAGE_FILE, language)));
        check(gameNormaTexts.load(Ops::fmt(PATH_GAME_NORMA_FILE, language)));
        check(gameSystemTexts.load(Ops::fmt(PATH_GAME_SYSTEM_FILE, language)));
        check(menuScreenTexts.load(Ops::fmt(PATH_MENUSCREENS_FILE, language)));
        check(resultTexts.load(Ops::fmt(PATH_RESULT_FILE, language)));
        check(voiceActorNames.load(Ops::fmt(PATH_VOICEACTORS_FILE, language)));

        #ifndef NDEBUG
        logger->debug("Loading localization complete!");
        #endif

        return successful;
    }

    /**
     * @brief Clears all localization files, to be performed at cleanup.
     */
    void cleanup() noexcept {
        #ifndef NDEBUG
        logger->debug("Now cleaning localization contents...");
        #endif

        for (AbstractLocFile& file : allFiles()) {
            file.clear();
        }

        #ifndef NDEBUG
        logger->debug("Cleaning localization complete!");
        #endif
    }
public:
    /**
     * @brief Constructs a new LocalizationService object.
     * @param logger The injected logger.
     * @param settings The injected settings service.
     */
    [[=Inject]]
    LocalizationService(
        [[=Named(*Class<LocalizationService>().name())]] SharedPointer<Logger> logger,
        SharedPointer<SettingsService> settings
    ):
        logger{Ops::move(logger)},
        language{settings->getLanguage()} {
        if (init()) {
            this->logger->info("Successfully loaded all text assets!");
        } else {
            this->logger->warn("Text assets were not successfully initialized!");
        }
    }

    /**
     * @brief Destroy the LocalizationService object
     */
    ~LocalizationService() {
        cleanup();
    }

    /**
     * @brief Gets a card name by key.
     * @param key The lookup key.
     * @return The name, otherwise the error representing the key failure.
     */
    [[nodiscard]]
    Expected<String, Error> getCardName(StringView key) const noexcept {
        return cards.getName(key);
    }

    /**
     * @brief Gets a card description by key.
     * @param key The lookup key.
     * @return The description, otherwise the error representing the key failure.
     */
    [[nodiscard]]
    Expected<String, Error> getCardDescription(StringView key) const noexcept {
        return cards.getDescription(key);
    }

    /**
     * @brief Gets a card flavor text by key.
     * @param key The lookup key.
     * @return The flavor text, otherwise the error representing the key failure.
     */
    [[nodiscard]]
    Expected<String, Error> getCardFlavor(StringView key) const noexcept {
        return cards.getFlavor(key);
    }

    /**
     * @brief Gets a card artist name by key.
     * @param key The lookup key.
     * @return The card artist name, otherwise the error representing the key failure.
     */
    [[nodiscard]]
    Expected<String, Error> getCardArtistName(StringView key) const noexcept {
        return cardArtistNames.get(key);
    }

    /**
     * @brief Gets a comment text by key.
     * @param key The lookup key.
     * @return The comment text, otherwise the error representing the key failure.
     */
    [[nodiscard]]
    Expected<String, Error> getCommentText(StringView key) const noexcept {
        return commentTexts.get(key);
    }

    /**
     * @brief Gets a config text by key.
     * @param key The lookup key.
     * @return The config text, otherwise the error representing the key failure.
     */
    [[nodiscard]]
    Expected<String, Error> getConfigText(StringView key) const noexcept {
        return configTexts.get(key);
    }

    /**
     * @brief Gets an error text by key.
     * @param key The lookup key.
     * @return The error text, otherwise the error representing the key failure.
     */
    [[nodiscard]]
    Expected<String, Error> getErrorText(StringView key) const noexcept {
        return errorTexts.get(key);
    }

    /**
     * @brief Gets a field name by key.
     * @param key The lookup key.
     * @return The field name, otherwise the error representing the key failure.
     */
    [[nodiscard]]
    Expected<String, Error> getFieldName(StringView key) const noexcept {
        return fieldNames.get(key);
    }

    /**
     * @brief Gets a game message by key.
     * @param key The lookup key.
     * @return The game message, otherwise the error representing the key failure.
     */
    [[nodiscard]]
    Expected<String, Error> getGameMessage(StringView key) const noexcept {
        return gameMessages.get(key);
    }

    /**
     * @brief Gets a norma text by key.
     * @param key The lookup key.
     * @return The norma text, otherwise the error representing the key failure.
     */
    [[nodiscard]]
    Expected<String, Error> getGameNormaText(StringView key) const noexcept {
        return gameNormaTexts.get(key);
    }

    /**
     * @brief Gets a game system text by key.
     * @param key The lookup key.
     * @return The game system text, otherwise the error representing the key failure.
     */
    [[nodiscard]]
    Expected<String, Error> getGameSystemText(StringView key) const noexcept {
        return gameSystemTexts.get(key);
    }

    /**
     * @brief Gets a menu screen text by key.
     * @param key The lookup key.
     * @return The menu screen text, otherwise the error representing the key failure.
     */
    [[nodiscard]]
    Expected<String, Error> getMenuScreenText(StringView key) const noexcept {
        return menuScreenTexts.get(key);
    }

    /**
     * @brief Gets a result text by key.
     * @param key The lookup key.
     * @return The result text, otherwise the error representing the key failure.
     */
    [[nodiscard]]
    Expected<String, Error> getResultText(StringView key) const noexcept {
        return resultTexts.get(key);
    }

    /**
     * @brief Gets a unit name by key.
     * @param key The lookup key.
     * @return The unit name, otherwise the error representing the key failure.
     */
    [[nodiscard]]
    Expected<String, Error> getUnitName(StringView key) const noexcept {
        return units.getName(key);
    }

    /**
     * @brief Gets a unit description by key.
     * @param key The lookup key.
     * @return The unit description, otherwise the error representing the key failure.
     */
    [[nodiscard]]
    Expected<String, Error> getUnitDescription(StringView key) const noexcept {
        return units.getDescription(key);
    }

    /**
     * @brief Gets a voice actor name by key.
     * @param key The lookup key.
     * @return The voice actor name, otherwise the error representing the key failure.
     */
    [[nodiscard]]
    Expected<String, Error> getVoiceActorName(StringView key) const noexcept {
        return voiceActorNames.get(key);
    }
};

END_MODULE_NAMESPACE();
