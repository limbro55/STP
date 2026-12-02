#pragma once

#include <iosfwd>

namespace rental {

class CatalogService;
class ClientService;
class RentalService;

void runConsole(CatalogService& catalog, ClientService& clients,
                RentalService& rentals, std::istream& input, std::ostream& output);

} // namespace rental