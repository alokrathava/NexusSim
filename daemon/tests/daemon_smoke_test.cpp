#include <cassert>
#include <cstring>
#include <nexussim/version.hpp>

int main() {
  // Smoke test: verify version constants are defined
  assert(nexussim::VERSION != nullptr);
  assert(std::strlen(nexussim::VERSION) > 0);

  assert(nexussim::VERSION_MAJOR == 0);
  assert(nexussim::VERSION_MINOR == 1);
  assert(nexussim::VERSION_PATCH == 0);

  assert(nexussim::BUILD_DATE != nullptr);
  assert(nexussim::BUILD_TIME != nullptr);

  return 0;
}
