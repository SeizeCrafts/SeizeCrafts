#include <Geode/Geode.hpp>
#include "VSMode.hpp"

using namespace geode::prelude;

$on_mod(Loaded) {
  log::info("SeizeCrafts loaded!");

VSMatch match;
log::info("Player count: {}", match.getPlayerCount());
  
log::info("VS Mode system initialized");
}
