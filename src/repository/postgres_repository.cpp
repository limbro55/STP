#include "repository/postgres_repository.hpp"

#include <stdexcept>

namespace rental {

class PostgresRepository::Transaction {
public:
    explicit Transaction(PostgresRepository& repository)
        : repository_(repository) {
        repository_.query("BEGIN ISOLATION LEVEL READ COMMITTED");
    }

    Transaction(const Transaction&) = delete;
    Transaction& operator=(const Transaction&) = delete;

    ~Transaction() {
        if (!committed_) {
            Result rollback(PQexec(repository_.connection_.get(), "ROLLBACK"), PQclear);
        }
    }

    void commit() {
        repository_.query("COMMIT");
        committed_ = true;
    }

private:
    PostgresRepository& repository_;
    bool committed_ = false;
};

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

bool PostgresRepository::lockCatalogGame(Id gameId) {
    const auto result = query(
        "SELECT id FROM games WHERE id = $1 AND archived_at IS NULL FOR UPDATE",
        {std::to_string(gameId)});

    return PQntuples(result.get()) == 1;
}

bool PostgresRepository::archiveGame(Id id) {
    Transaction transaction(*this);
    if (!lockCatalogGame(id) || !isGameAvailable(id)) {
        return false;
    }

    const auto result = query(
        "UPDATE games SET archived_at = clock_timestamp() WHERE id = $1 RETURNING id",
        {std::to_string(id)});
    transaction.commit();
    return PQntuples(result.get()) == 1;
}

bool PostgresRepository::isGameAvailable(Id gameId) {
    const auto result = query(R"(
        SELECT g.id
        FROM games AS g
        WHERE g.id = $1 AND g.archived_at IS NULL
          AND NOT EXISTS (
              SELECT 1 FROM rentals AS r
              WHERE r.game_id = g.id AND r.returned_at IS NULL
          )
    )", {std::to_string(gameId)});

    return PQntuples(result.get()) == 1;
}

Id PostgresRepository::issueGame(Id gameId, Id clientId) {
    Transaction transaction(*this);

    if (!lockCatalogGame(gameId) || !isGameAvailable(gameId)) {
        throw std::runtime_error("Игра отсутствует в каталоге или уже выдана.");
    }

    const auto result = query(R"(
        INSERT INTO rentals (game_id, client_id)
        SELECT $1, id FROM clients WHERE id = $2
        RETURNING id
    )", {std::to_string(gameId), std::to_string(clientId)});

    if (PQntuples(result.get()) != 1) {
        throw std::runtime_error("Клиент с таким номером не найден.");
    }

    const auto id = std::stoll(PQgetvalue(result.get(), 0, 0));
    transaction.commit();
    return id;
}

bool PostgresRepository::returnGame(Id rentalId) {
    const auto result = query(R"(
        UPDATE rentals
        SET returned_at = GREATEST(clock_timestamp(), issued_at)
        WHERE id = $1 AND returned_at IS NULL
        RETURNING id
    )", {std::to_string(rentalId)});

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

std::vector<RentalHistoryEntry> PostgresRepository::listRentalHistory() {
    const auto result = query(R"(
        SELECT r.id, r.game_id, r.client_id,
               r.issued_at, r.returned_at, g.title, c.name
        FROM rentals AS r
        JOIN games AS g ON g.id = r.game_id
        JOIN clients AS c ON c.id = r.client_id
        ORDER BY r.issued_at DESC, r.id DESC
    )");

    std::vector<RentalHistoryEntry> history;
    for (int row = 0; row < PQntuples(result.get()); ++row) {
        std::optional<std::string> returnedAt;
        if (!PQgetisnull(result.get(), row, 4)) {
            returnedAt = PQgetvalue(result.get(), row, 4);
        }

        history.push_back({
            Rental(
                std::stoll(PQgetvalue(result.get(), row, 0)),
                std::stoll(PQgetvalue(result.get(), row, 1)),
                std::stoll(PQgetvalue(result.get(), row, 2)),
                PQgetvalue(result.get(), row, 3),
                returnedAt),
            PQgetvalue(result.get(), row, 5),
            PQgetvalue(result.get(), row, 6)
        });
    }

    return history;
}

} // namespace rental