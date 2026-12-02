#pragma once

#include "domain/models.hpp"

#include <vector>

namespace rental {

class ClientRepository {
public:
    virtual ~ClientRepository() = default;

    virtual Id addClient(const Client& client) = 0;
    virtual std::vector<Client> listClients() = 0;
};

class ClientService {
public:
    explicit ClientService(ClientRepository& repository)
        : repository_(repository) {}

    Id registerClient(const std::string& name, const std::string& phone) {
        return repository_.addClient(Client(0, name, phone));
    }

    std::vector<Client> listClients() {
        return repository_.listClients();
    }

private:
    ClientRepository& repository_;
};

} // namespace rental