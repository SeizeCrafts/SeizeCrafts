#pragma once

#include <vector>
#include <string>

struct VSPlayer {
std::string playerID;
std::string displayName;

bool isHost = false;
bool isReady = false;
bool isConnected = true;

int attemptsUsed = 0;
int bestPercent = 0;
};

enum class VSMatchPhase {
Lobby,
Playing,
Finished
};

struct VSMatch {
std::vector<VSPlayer> players;

VSMatchPhase phase = VSMatchPhase::Lobby;

int currentPlayerIndex = 0;

void addPlayer(VSPlayer player) {
  if (player.size() >= 8) {
    return;
  }
  for (const auto& existingPlayer : players) {
    if (existingPlayer.playerID == player.playerID) {
      return;
    }
  }
  player.push_back(player);
}

int getPlayerCount() const {
  return players.size();
}
};
