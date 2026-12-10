#include <Geode/Geode.hpp>
#include "VSMode.hpp"

using namespace geode::prelude;

$on_mod(Loaded) {
  log::info("SeizeCrafts loaded!");

VSMatch match;
  VSPlayer testPlayer;

  testPlayer.playerID = "test-player-1";
  testPlayer.displayName = "Test Player";

  match.addPlayer(testPlayer);
  
log::info("Player count: {}", match.getPlayerCount());
  
log::info("VS Mode system initialized");
}
