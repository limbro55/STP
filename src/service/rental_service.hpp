#pragma once

#include "domain/models.hpp"

#include <stdexcept>
#include <vector>

namespace rental {

struct RentalHistoryEntry{
    Rental rental;
    std::string gameTitle;
    std::string clientName;
};

class RentalRepository {
public:
    virtual std::vector<RentalHistoryEntry> listRentalHistory() = 0;
    virtual ~RentalRepository() = default;

    virtual bool isGameAvailable(Id gameId) = 0;
    virtual Id issueGame(Id gameId, Id clientId) = 0;
    virtual bool returnGame(Id rentalId) = 0;
};

class RentalService {
public:
    std::vector<RentalHistoryEntry> history() {
    return repository_.listRentalHistory();
}
    explicit RentalService(RentalRepository& repository)
        : repository_(repository) {}

    Id issueGame(Id gameId, Id clientId) {
        if (!repository_.isGameAvailable(gameId)) {
            throw std::runtime_error("Игра отсутствует в каталоге или уже выдана.");
        }
        return repository_.issueGame(gameId, clientId);
    }

    void returnGame(Id rentalId) {
        if (!repository_.returnGame(rentalId)) {
            throw std::runtime_error("Активная выдача с таким номером не найдена.");
        }
    }

private:
    RentalRepository& repository_;
};

} // namespace rental