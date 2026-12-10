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
void recordAttempt(int percent) {
  if (percent < 0 || percent > 100)
    return;

  if (attemptsUsed >= 3) {
    return;
  }

  attemptsUsed++;

  if (percent > bestPercent) {
    bestPercent = percent;
  }
}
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

void nextTurn() {
  if (players.empty()) {
    return;
  }
int getCurrentPlayerIndex() const {
  return currentPlayerIndex;
}
  VSPlayer* getCurrentPlayer() {
    if (players.empty()) {
      return nullptr;
    }

    if (currentPlayerIndex >= players.size()) {
      return nullptr;
    }

    return &players[currentPlayerIndex];
  }

  bool canStartMatch() const {
    return players.size() >= 2;
  }
  
  currentPlayerIndex++;

  if (currentPlayerIndex >= players.size()) {
    currentPlayerIndex = 0;
  }
}

void addPlayer(VSPlayer player) {
  if (players.size() >= 8) {
    return;
  }
  for (const auto& existingPlayer : players) {
    if (existingPlayer.playerID == player.playerID) {
      return;
    }
  }
  players.push_back(player);
}

int getPlayerCount() const {
  return players.size();
}
};
