#pragma once

#include <iosfwd>

namespace rental {

class CatalogService;
class ClientService;

void runConsole(CatalogService& catalog, ClientService& clients,
                std::istream& input, std::ostream& output);

} // namespace rental