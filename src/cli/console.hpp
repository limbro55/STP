#pragma once

#include <iosfwd>

namespace rental {

class CatalogService;

void runConsole(CatalogService& catalog, std::istream& input, std::ostream& output);

} // namespace rental