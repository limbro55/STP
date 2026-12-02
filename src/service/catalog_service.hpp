#pragma once

#include "domain/models.hpp"

#include <stdexcept>
#include <vector>

namespace rental {

class CatalogRepository {
public:
    virtual ~CatalogRepository() = default;

    virtual Id addGame(const Game& game) = 0;
    virtual std::vector<Game> listGames() = 0;
    virtual bool updateGame(const Game& game) = 0;
    virtual bool archiveGame(Id id) = 0;
};

class CatalogService {
public:
    explicit CatalogService(CatalogRepository& repository)
        : repository_(repository) {}

    Id addGame(const std::string& title, const std::string& description) {
        return repository_.addGame(Game(0, title, description));
    }

    std::vector<Game> listGames() {
        return repository_.listGames();
    }

    void editGame(Id id, const std::string& title, const std::string& description) {
        if (!repository_.updateGame(Game(id, title, description))) {
            throw std::runtime_error("Игра не найдена в каталоге.");
        }
    }

    void deleteGame(Id id) {
        if (!repository_.archiveGame(id)) {
            throw std::runtime_error("Игра не найдена в каталоге или ещё в прокате.");
        }
    }

private:
    CatalogRepository& repository_;
};

} // namespace rental