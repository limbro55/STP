#pragma once

#include "service/catalog_service.hpp"
#include "service/client_service.hpp"

#include <libpq-fe.h>

#include <initializer_list>
#include <memory>
#include <vector>

namespace rental {

class PostgresRepository final : public CatalogRepository, public ClientRepository {
public:
    PostgresRepository();

    Id addGame(const Game& game) override;
    std::vector<Game> listGames() override;
    bool updateGame(const Game& game) override;
    bool archiveGame(Id id) override;
    Id addClient(const Client& client) override;
    std::vector<Client> listClients() override;

private:
    using Result = std::unique_ptr<PGresult, decltype(&PQclear)>;

    Result query(const char* sql,
                 std::initializer_list<std::string> parameters = {});

    std::unique_ptr<PGconn, decltype(&PQfinish)> connection_;
};

} // namespace rental