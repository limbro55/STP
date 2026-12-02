#include "repository/postgres_repository.hpp"

#include <stdexcept>

namespace rental {

PostgresRepository::PostgresRepository()
    : connection_(PQconnectdb("connect_timeout=5"), PQfinish) {
    if (!connection_) {
        throw std::runtime_error("Не удалось создать подключение к PostgreSQL.");
    }
    if (PQstatus(connection_.get()) != CONNECTION_OK) {
        throw std::runtime_error(
            std::string("Не удалось подключиться к PostgreSQL: ") +
            PQerrorMessage(connection_.get()));
    }
    if (PQsetClientEncoding(connection_.get(), "UTF8") != 0) {
        throw std::runtime_error("Не удалось установить кодировку UTF-8.");
    }
}

PostgresRepository::Result PostgresRepository::query(
    const char* sql, std::initializer_list<std::string> parameters) {
    std::vector<const char*> values;
    values.reserve(parameters.size());

    for (const auto& parameter : parameters) {
        values.push_back(parameter.c_str());
    }

    Result result(
        PQexecParams(connection_.get(), sql, static_cast<int>(values.size()),
                     nullptr, values.data(), nullptr, nullptr, 0),
        PQclear);

    if (!result) {
        throw std::runtime_error(PQerrorMessage(connection_.get()));
    }

    const auto status = PQresultStatus(result.get());
    if (status != PGRES_COMMAND_OK && status != PGRES_TUPLES_OK) {
        throw std::runtime_error(
            std::string("Ошибка запроса PostgreSQL: ") +
            PQresultErrorMessage(result.get()));
    }

    return result;
}

Id PostgresRepository::addGame(const Game& game) {
    const auto result = query(
        "INSERT INTO games (title, description) VALUES ($1, $2) RETURNING id",
        {game.title(), game.description()});

    if (PQntuples(result.get()) != 1) {
        throw std::runtime_error("PostgreSQL не вернул номер новой игры.");
    }

    return std::stoll(PQgetvalue(result.get(), 0, 0));
}

std::vector<Game> PostgresRepository::listGames() {
    const auto result = query(
        "SELECT id, title, description FROM games "
        "WHERE archived_at IS NULL ORDER BY id");

    std::vector<Game> games;
    for (int row = 0; row < PQntuples(result.get()); ++row) {
        games.emplace_back(std::stoll(PQgetvalue(result.get(), row, 0)),
                           PQgetvalue(result.get(), row, 1),
                           PQgetvalue(result.get(), row, 2));
    }

    return games;
}

bool PostgresRepository::updateGame(const Game& game) {
    const auto result = query(
        "UPDATE games SET title = $1, description = $2 "
        "WHERE id = $3 AND archived_at IS NULL RETURNING id",
        {game.title(), game.description(), std::to_string(game.id())});

    return PQntuples(result.get()) == 1;
}

bool PostgresRepository::archiveGame(Id id) {
    const auto result = query(R"(
        UPDATE games AS g
        SET archived_at = clock_timestamp()
        WHERE g.id = $1 AND g.archived_at IS NULL
          AND NOT EXISTS (
              SELECT 1 FROM rentals AS r
              WHERE r.game_id = g.id AND r.returned_at IS NULL
          )
        RETURNING g.id
    )", {std::to_string(id)});

    return PQntuples(result.get()) == 1;
}

Id PostgresRepository::addClient(const Client& client) {
    const auto result = query(
        "INSERT INTO clients (name, phone) VALUES ($1, $2) RETURNING id",
        {client.name(), client.phone()});

    if (PQntuples(result.get()) != 1) {
        throw std::runtime_error("PostgreSQL не вернул номер клиента.");
    }

    return std::stoll(PQgetvalue(result.get(), 0, 0));
}

std::vector<Client> PostgresRepository::listClients() {
    const auto result = query(
        "SELECT id, name, phone FROM clients ORDER BY id");

    std::vector<Client> clients;
    for (int row = 0; row < PQntuples(result.get()); ++row) {
        clients.emplace_back(std::stoll(PQgetvalue(result.get(), row, 0)),
                             PQgetvalue(result.get(), row, 1),
                             PQgetvalue(result.get(), row, 2));
    }

    return clients;
}

} // namespace rental