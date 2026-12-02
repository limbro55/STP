#include "cli/console.hpp"
#include "service/catalog_service.hpp"
#include "service/client_service.hpp"

#include <charconv>
#include <istream>
#include <ostream>
#include <stdexcept>
#include <string>
#include <system_error>
#include <vector>

namespace rental {
namespace {

struct EndOfInput {};

std::string readLine(std::istream& input, std::ostream& output, const char* prompt) {
    output << prompt << std::flush;
    std::string line;
    if (!std::getline(input, line)) {
        throw EndOfInput{};
    }
    return line;
}

Id readGameId(std::istream& input, std::ostream& output) {
    const auto text = readLine(input, output, "Номер игры: ");
    const auto* end = text.data() + text.size();

    Id id{};
    const auto [position, error] = std::from_chars(text.data(), end, id);
    if (error != std::errc{} || position != end || id <= 0) {
        throw std::invalid_argument("Введите положительный номер игры.");
    }
    return id;
}

void printGames(std::ostream& output, const std::vector<Game>& games) {
    if (games.empty()) {
        output << "Каталог пуст.\n";
    }

    for (const auto& game : games) {
        output << '#' << game.id() << " | " << game.title();
        if (!game.description().empty()) {
            output << " | " << game.description();
        }
        output << '\n';
    }
}

} // namespace

void runConsole(CatalogService& catalog, ClientService& clients,
                std::istream& input, std::ostream& output) {
    output << "Прокат настольных игр\n";

    for (;;) {
        output << "\n1. Показать каталог\n"
                  "2. Добавить игру\n"
                  "3. Редактировать игру\n"
                  "4. Удалить игру\n"
                  "5. Зарегистрировать клиента\n"
                  "6. Показать клиентов\n"
                  "0. Выйти\n";

        try {
            const auto choice = readLine(input, output, "Выберите действие: ");

            if (choice == "0") {
                return;
            }

            if (choice == "1") {
                printGames(output, catalog.listGames());
            } else if (choice == "2") {
                const auto title = readLine(input, output, "Название: ");
                const auto description = readLine(input, output, "Описание: ");
                const auto id = catalog.addGame(title, description);
                output << "Игра добавлена. Номер #" << id << '\n';
            } else if (choice == "3") {
                const auto id = readGameId(input, output);
                const auto title = readLine(input, output, "Новое название: ");
                const auto description = readLine(input, output, "Новое описание: ");
                catalog.editGame(id, title, description);
                output << "Игра обновлена.\n";
            } else if (choice == "4") {
                const auto id = readGameId(input, output);
                catalog.deleteGame(id);
                output << "Игра удалена из каталога.\n";
            } else if (choice == "5") {
                const auto name = readLine(input, output, "Имя клиента: ");
                const auto phone = readLine(input, output, "Телефон: ");
                const auto id = clients.registerClient(name, phone);
                output << "Клиент зарегистрирован. Номер #" << id << '\n';
            } else if (choice == "6") {
                const auto registered = clients.listClients();
                if (registered.empty()) {
                    output << "Клиенты пока не зарегистрированы.\n";
                }

                for (const auto& client : registered) {
                    output << '#' << client.id() << " | " << client.name()
                           << " | " << client.phone() << '\n';
                }
            } else {
                output << "Выберите пункт от 0 до 6.\n";
            }
        } catch (const EndOfInput&) {
            output << '\n';
            return;
        } catch (const std::exception& error) {
            output << "Ошибка: " << error.what() << '\n';
        }
    }
}

} // namespace rental