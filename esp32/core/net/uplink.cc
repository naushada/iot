#include "uplink.h"

#include <string>
#include <vector>

namespace iot {

Link PickUplink(const std::vector<Link>& links) {
  Link best;
  for (const auto& link : links) {
    if (!link.up || link.address.empty()) continue;
    if (best.name.empty() || link.priority > best.priority) best = link;
  }
  return best;
}

}  // namespace iot
