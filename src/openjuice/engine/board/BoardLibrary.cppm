/**
 * @file BoardLibrary.cppm
 * @module openjuice.engine.board:BoardLibrary
 * @brief Implementation of the BoardLibrary class.
 *
 * This file contains the implementation of the BoardLibrary class, which is used to load and manage boards.
 */

module;

#include "Macros.hpp"

export module openjuice.engine.board:BoardLibrary;

import :Board;
import :FieldEvent;

import stdx;

import openjuice.unit;

using stdx::collections::Vector;
using stdx::data::toml::Toml;
using stdx::fs::DirectoryEntry;
using stdx::fs::DirectoryIterator;
using stdx::fs::Path;
using stdx::inject::Inject;
using stdx::inject::Named;
using stdx::inject::Singleton;
using stdx::mem::Pointers;
using stdx::mem::SharedPointer;
using stdx::meta::reflect::Class;
using stdx::ranges::IotaView;
using stdx::util::logging::Logger;

using openjuice::unit::BossEnemyFactory;

BEGIN_MODULE_NAMESPACE(openjuice::engine::board);

/**
 * @class BoardLibrary
 * @brief Service class for loading and managing boards.
 *
 * The BoardLibrary class is a service class that loads and manages boards from files.
 */
export class [[=Singleton]] BoardLibrary final {
public:
    /**
     * @enum Error
     * @brief Enumeration of errors occurring in BoardLibrary operations
     */
    enum class Error : u8 {
        DIRECTORY_NOT_FOUND, ///< The directory containing boards was not found
        INVALID_TOML_ARRAY, ///< A TOML array was not valid or contained invalid data
        INVALID_TOML_ARRAY_SIZE, ///< A TOML array had an invalid size
        CORRUPTED_LIBRARY_TOML, ///< The TOML file storing the board library is corrupted or has invalid data
    };
private:
    static constexpr StringView MAPS_DIR = "./maps"; ///< The maps directory path.

    SharedPointer<Logger> logger; ///< The logger instance.

    Vector<SharedPointer<Board::Info>> boardList; ///< List of loaded boards.

    /**
     * @brief Get the board information for a given ID.
     * @param id The ID of the board (0 returns nullptr, representing no board).
     * @return SharedPointer to board information (nullptr if id is 0)
     */
    [[nodiscard]]
    SharedPointer<Board::Info> infoAt(u32 id) const noexcept
        pre (id < boardList.size()) {
        #ifndef NDEBUG
        logger->debug("Returning board ID: {}...", id);
        #endif 

        return id > 0
            ? boardList[id - 1]
            : nullptr;
    }
public:
    /**
     * @brief Construct the board library with an injected logger factory.
     * @param logger The injected logger.
     */
    [[=Inject]]
    explicit BoardLibrary([[=Named(*Class<BoardLibrary>().name())]] SharedPointer<Logger> logger):
        logger{Ops::move(logger)} {
        if (Expected<void, ErrorDescription<Error>> r = loadBoards(); r.has_value()) {
            this->logger->info("Successfully loaded {} boards!", boardList.size());
        } else {
            this->logger->warn(
                "Board libraries were not successfully initialized! Error description: {}, {} boards successfully loaded.",
                r.error().message(),
                boardList.size()
            );
        }
    }

    /**
     * @brief Private destructor to prevent destruction.
     */
    ~BoardLibrary() = default;

    /**
     * @brief Load boards into the boardList.
     * @param directory (Optional) The directory to load maps from.
     */
    [[nodiscard]]
    Expected<void, ErrorDescription<Error>> loadBoards(StringView directory = MAPS_DIR) {
        #ifndef NDEBUG
        logger->debug("Loading boards from directory: {}...", directory);
        #endif
        
        if (!stdx::fs::exists(directory)) {
            return Unexpected<ErrorDescription<Error>>(
                Tags::IN_PLACE,
                Error::DIRECTORY_NOT_FOUND,
                Ops::fmt("The directory {} was not found!", directory)
            );
        }
        for (const DirectoryEntry& entry : DirectoryIterator(directory)) {
            if (entry.is_regular_file() && entry.path().extension() == ".toml") {
                Toml data = Toml::parse_file(entry.path());

                const Toml::Table& table = data.as_table();

                u32 boardId = table["id"].value<u32>().value_or(0);
                String boardName = table["name"].value<String>().value_or("");
                u8 boardWidth = table["width"].value<u8>().value_or(0);
                u8 boardHeight = table["height"].value<u8>().value_or(0);

                if (boardId == 0 || boardName.empty() || boardWidth == 0 || boardHeight == 0) {
                    return Unexpected<ErrorDescription<Error>>(
                        Tags::IN_PLACE,
                        Error::CORRUPTED_LIBRARY_TOML,
                        "Corrupted board library TOML file!"
                    );
                }

                Array<Pair<u8, u8>, Board::Info::MAX_PLAYERS> homePanels;
                const Toml* homePanelsNode = table["homePanels"].node();
                if (homePanelsNode != nullptr && homePanelsNode->is_array()) {
                    const Toml::Array& homePanelsData = homePanelsNode->as_array();
                    for (usize i : IotaView(0uz, Math::min(Board::Info::MAX_PLAYERS, homePanelsData.size()))) {
                        if (homePanelsData[i].is_array()) {
                            const Toml::Array& panel = homePanelsData[i].as_array();
                            if (panel.size() != 2) {
                                return Unexpected<ErrorDescription<Error>>(
                                    Tags::IN_PLACE,
                                    Error::INVALID_TOML_ARRAY_SIZE,
                                    Ops::fmt("Invalid homePanels size: expected 2, got {}", panel.size())
                                );
                            }
                            homePanels[i] = {
                                panel[0].as_or<u8>(0),
                                panel[1].as_or<u8>(0),
                            };
                        } else {
                            return Unexpected<ErrorDescription<Error>>(
                                Tags::IN_PLACE,
                                Error::INVALID_TOML_ARRAY,
                                "Invalid homePanels format!"
                            );
                        }
                    }
                } else {
                    return Unexpected<ErrorDescription<Error>>(
                        Tags::IN_PLACE,
                        Error::INVALID_TOML_ARRAY,
                        "Invalid homePanels format!"
                    );
                }

                u8 bossId = BossEnemyFactory::idOf(table["boss"].value<String>().value_or("")).value_or(0);

                Board::Info::FieldEvents fieldEvents = {};
                const Toml* eventsNode = table["events"].node();
                if (eventsNode != nullptr && eventsNode->is_array()) {
                    const Toml::Array& eventsData = eventsNode->as_array();
                    for (usize i : IotaView(0uz, Math::min(Board::Info::MAX_FIELD_EVENTS, eventsData.size()))) {
                        fieldEvents[i] = FieldEvent::fromString(eventsData[i].as_or<String>(""));
                    }
                }

                boardList.push_back(Pointers::shared<Board::Info>(boardId, boardName, entry.path(), boardWidth, boardHeight, bossId, homePanels, fieldEvents));
            }
        }

        #ifndef NDEBUG
        logger->debug("Loading board library complete!");
        #endif

        return {};
    }

    /**
     * @brief Access board information by ID using array syntax.
     * @param id The ID of the board (0 returns nullptr, representing no board).
     * @return SharedPointer to board information (nullptr if id is 0)
     */
    [[nodiscard]]
    SharedPointer<Board> operator[](u32 id) const {
        return Pointers::shared<Board>(infoAt(id));
    }
};

END_MODULE_NAMESPACE();

using openjuice::engine::board::BoardLibrary;

namespace stdx::fmt {
    template <>
    struct Formatter<BoardLibrary::Error> {
        constexpr FormatParseContext::iterator parse(FormatParseContext& ctx) noexcept {
            return ctx.begin();
        }

        FormatContext::iterator format(BoardLibrary::Error err, FormatContext& ctx) const {
            StringView name;
            switch (err) {
                case BoardLibrary::Error::DIRECTORY_NOT_FOUND:
                    name = "Directory not found"; 
                    break;
                case BoardLibrary::Error::INVALID_TOML_ARRAY:
                    name = "Invalid TOML array"; 
                    break;
                case BoardLibrary::Error::INVALID_TOML_ARRAY_SIZE:
                    name = "Invalid TOML array size"; 
                    break;
                case BoardLibrary::Error::CORRUPTED_LIBRARY_TOML:
                    name = "Corrupted library TOML";
                    break;
            }
            return format_to(ctx.out(), "{}", name);
        }
    };
}

SPECIALIZE_FORMATTER(BoardLibrary::Error);
