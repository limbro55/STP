#pragma once

#include "domain/models.hpp"

#include <stdexcept>

namespace rental {

class RentalRepository {
public:
    virtual ~RentalRepository() = default;

    virtual bool isGameAvailable(Id gameId) = 0;
    virtual Id issueGame(Id gameId, Id clientId) = 0;
    virtual bool returnGame(Id rentalId) = 0;
};

class RentalService {
public:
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