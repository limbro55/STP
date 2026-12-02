#include "cli/console.hpp"
#include "repository/postgres_repository.hpp"
#include "service/catalog_service.hpp"
#include "service/rental_service.hpp"

#include <cstdlib>
#include <exception>
#include <iostream>

int main() {
    try {
        rental::PostgresRepository repository;
        rental::CatalogService catalog(repository);
        rental::ClientService clients(repository);
        rental::RentalService rentals(repository);
    rental::runConsole(catalog, clients, rentals, std::cin, std::cout);
        return EXIT_SUCCESS;
    } catch (const std::exception& error) {
        std::cerr << "Ошибка запуска: " << error.what() << '\n';
        return EXIT_FAILURE;
    }
}