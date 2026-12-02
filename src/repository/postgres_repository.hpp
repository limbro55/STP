#pragma once

#include "service/catalog_service.hpp"
#include "service/client_service.hpp"
#include "service/rental_service.hpp"

#include <libpq-fe.h>

#include <initializer_list>
#include <memory>
#include <vector>

namespace rental {

class PostgresRepository final : public CatalogRepository, public ClientRepository, public RentalRepository {
public:
    std::vector<RentalHistoryEntry> listRentalHistory() override;
    PostgresRepository();

    Id addGame(const Game& game) override;
    std::vector<Game> listGames() override;
    bool updateGame(const Game& game) override;
    bool archiveGame(Id id) override;
    Id addClient(const Client& client) override;
    std::vector<Client> listClients() override;
    bool isGameAvailable(Id gameId) override;
    Id issueGame(Id gameId, Id clientId) override;
    bool returnGame(Id rentalId) override;

private:
    class Transaction;
    bool lockCatalogGame(Id gameId);
    using Result = std::unique_ptr<PGresult, decltype(&PQclear)>;

    Result query(const char* sql,
                 std::initializer_list<std::string> parameters = {});

    std::unique_ptr<PGconn, decltype(&PQfinish)> connection_;
};

} // namespace rental