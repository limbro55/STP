#pragma once

#include <cstdint>
#include <optional>
#include <string>

namespace rental {

using Id = std::int64_t;

class Game {
public:
    Game(Id id, std::string title, std::string description = {});

    Id id() const { return id_; }
    const std::string& title() const { return title_; }
    const std::string& description() const { return description_; }

    void edit(std::string title, std::string description);

private:
    Id id_;
    std::string title_;
    std::string description_;
};

class Client {
public:
    Client(Id id, std::string name, std::string phone);

    Id id() const { return id_; }
    const std::string& name() const { return name_; }
    const std::string& phone() const { return phone_; }

private:
    Id id_;
    std::string name_;
    std::string phone_;
};

class Rental {
public:
    Rental(Id id, Id gameId, Id clientId, std::string issuedAt,
           std::optional<std::string> returnedAt = std::nullopt);

    Id id() const { return id_; }
    Id gameId() const { return gameId_; }
    Id clientId() const { return clientId_; }
    const std::string& issuedAt() const { return issuedAt_; }
    const std::optional<std::string>& returnedAt() const { return returnedAt_; }
    bool isActive() const { return !returnedAt_.has_value(); }

    void close(std::string returnedAt);

private:
    Id id_;
    Id gameId_;
    Id clientId_;
    std::string issuedAt_;
    std::optional<std::string> returnedAt_;
};

} // namespace rental