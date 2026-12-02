#include "models.hpp"

#include <stdexcept>
#include <utility>

namespace rental {
namespace {

void requireText(const std::string& value, const char* message) {
    if (value.find_first_not_of(" \t\r\n\v\f") == std::string::npos) {
        throw std::invalid_argument(message);
    }
}

} // namespace

Game::Game(Id id, std::string title, std::string description)
    : id_(id) {
    edit(std::move(title), std::move(description));
}

void Game::edit(std::string title, std::string description) {
    requireText(title, "Введите название игры.");
    title_ = std::move(title);
    description_ = std::move(description);
}

Client::Client(Id id, std::string name, std::string phone)
    : id_(id), name_(std::move(name)), phone_(std::move(phone)) {
    requireText(name_, "Введите имя клиента.");
    requireText(phone_, "Введите телефон клиента.");
}

Rental::Rental(Id id, Id gameId, Id clientId, std::string issuedAt,
               std::optional<std::string> returnedAt)
    : id_(id), gameId_(gameId), clientId_(clientId),
      issuedAt_(std::move(issuedAt)) {
    requireText(issuedAt_, "Укажите время выдачи.");
    if (returnedAt) {
        close(std::move(*returnedAt));
    }
}

void Rental::close(std::string returnedAt) {
    if (!isActive()) {
        throw std::logic_error("Возврат уже оформлен.");
    }
    requireText(returnedAt, "Укажите время возврата.");
    returnedAt_ = std::move(returnedAt);
}

} // namespace rental