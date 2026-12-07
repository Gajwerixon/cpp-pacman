#include "pacman/Ghost.hpp"
#include "pacman/GhostStatus.hpp"

#include <SFML/System/Vector2.hpp>
#include <cmath>
#include <iostream>

// ========================================
// Constructor and Initialization
// ========================================

Ghost::Ghost(char type, sf::Color color, GhostStatus status,
             sf::Vector2i currentDirection, sf::Vector2i scatterTarget)
    : type(type), shape(12.f), currentDirection(currentDirection),
      tilePosition(0, 0), screenPosition(0.f, 0.f), speed(40.f),
      lastDecisionTile(0, 0), lastDirection(0, 0), status(status),
      scatterTarget(scatterTarget) {
  shape.setFillColor(color);
  shape.setOrigin(12.f, 12.f);
}

void Ghost::setStartPosition(sf::Vector2i tilePosition,
                             sf::Vector2f screenPosition) {

  this->tilePosition = tilePosition;
  this->screenPosition = screenPosition;

  shape.setPosition(screenPosition);
}

// ========================================
// Rendering
// ========================================

void Ghost::render(sf::RenderWindow &window) const { window.draw(shape); }

// ========================================
// Update and Movement
// ========================================

void Ghost::update(float deltaTime, const Maze &maze, GhostMode mode,
                   sf::Vector2i targetTile, bool reverseGhost) {
  switch (status) {
  case GhostStatus::Active:
    updateActive(deltaTime, maze, mode, targetTile, reverseGhost);
    break;
  case GhostStatus::InHouse:
    updateInHouse(deltaTime, maze);
    break;
  case GhostStatus::Eaten:
    updateEaten(deltaTime, maze, targetTile);
    break;
  case GhostStatus::LeavingHouse:
    updateLeavingHouse(deltaTime, maze);
    break;
  case GhostStatus::EntryHouse:
    updateEntryHouse(deltaTime, maze);
    break;
  }
}

void Ghost::updateActive(float deltaTime, const Maze &maze, GhostMode mode,
                         sf::Vector2i targetTile, bool reverseGhost) {
  // Move the Ghost on the screen
  move(deltaTime, maze);

  // After mode's change (in most cases) Ghost should reverse the
  // currentDirection
  if (handleReversal(maze, reverseGhost)) {
    return;
  }

  // Handle tunel
  if (handleTunnel(maze)) {
    return;
  }

  // Handle special zones
  if (handleSpecialZones(maze)) {
    return;
  }

  // Only choose a new direction at the tile center and once per tile
  if (!isAtTileCenter(maze.getTileCenter(tilePosition)) ||
      tilePosition == lastDecisionTile) {
    return;
  }

  lastDecisionTile = tilePosition;

  // If ghost change the direction by 90 => align the ghost to the tile center
  if (!(lastDirection.x && currentDirection.x ||
        lastDirection.y && currentDirection.y)) {
    alignToTileCenter(maze.getTileCenter(tilePosition));
  }

  // Update the ghost's direction based on its current mode and target tile
  switch (mode) {
  case GhostMode::Scatter:
    updateTargetDirection(maze.getAvailableDirections(tilePosition),
                          scatterTarget);
    break;
  case GhostMode::Chase:
    updateTargetDirection(maze.getAvailableDirections(tilePosition),
                          targetTile);
    break;
  case GhostMode::Frightened:
    updateFrightenedDirection(maze.getAvailableDirections(tilePosition));
    break;
  }
}

void Ghost::updateInHouse(float deltaTime, const Maze &maze) {

  int houseTop = maze.getHouseTop();
  int houseBottom = maze.getHouseBottom();

  move(deltaTime, maze);

  if (!isAtTileCenter(maze.getTileCenter(tilePosition)) ||
      tilePosition == lastDecisionTile) {
    return;
  }

  lastDecisionTile = tilePosition;

  if (tilePosition.y == houseTop || tilePosition.y == houseBottom) {
    screenPosition = maze.getTileCenter(tilePosition);
    shape.setPosition(screenPosition);

    lastDirection = currentDirection;
    currentDirection *= -1;
  }
}

void Ghost::updateLeavingHouse(float deltaTime, const Maze &maze) {

  std::cout << currentDirection.x << currentDirection.y << '\n';
  std::cout << lastDirection.x << lastDirection.y << '\n';
  std::cout << tilePosition.x << tilePosition.y << '\n';
  std::cout << "====\n";
  std::cout << canLeave;

  switch (status) {
  case GhostStatus::Active:
    std::cout << "Active\n";
    break;
  case GhostStatus::LeavingHouse:
    std::cout << "Leaving\n";
    break;
  default:
    std::cout << "Other\n";
    break;
  }

  int leavingHigth = maze.getHouseBottom();
  int leavingWidth = maze.getHouseCenter();
  int leaves = maze.getHouseTop() - 1;

  // Standard movement
  move(deltaTime, maze);

  if (!isAtTileCenter(maze.getTileCenter(tilePosition)) ||
      tilePosition == lastDecisionTile) {
    return;
  }

  lastDecisionTile = tilePosition;

  // If ghost is not at proper high
  if (tilePosition.y != leavingHigth && canLeave == false) {
    if (tilePosition.y == maze.getHouseTop() ||
        tilePosition.y == maze.getHouseBottom()) {
      lastDirection = currentDirection;
      currentDirection *= -1;
    }
  }

  // If ghost is not a proper width
  if (tilePosition.x != leavingWidth && tilePosition.y == leavingHigth &&
      canLeave == false) {
    if (tilePosition.x > leavingWidth) {
      lastDirection = currentDirection;
      currentDirection = sf::Vector2i(-1, 0);
    } else {
      lastDirection = currentDirection;
      currentDirection = sf::Vector2i(1, 0);
    }
    alignToTileCenter(maze.getTileCenter(tilePosition));
    return;
  }

  // On proper position
  if (tilePosition.x == leavingWidth && tilePosition.y == leavingHigth) {
    canLeave = true;
  }

  // Move ghost to the over the houseTop
  if (canLeave) {
    currentDirection = sf::Vector2i(0, -1);
  }

  // Turn the Ghost status to active
  if (canLeave && tilePosition.y == leaves) {
    status = GhostStatus::Active;
    alignToTileCenter(maze.getTileCenter(tilePosition));
  }
}

void Ghost::updateEaten(float deltaTime, const Maze &maze,
                        sf::Vector2i targetTile) {
  move(deltaTime, maze);

  if (!isAtTileCenter(maze.getTileCenter(tilePosition)) ||
      tilePosition == lastDecisionTile) {
    return;
  }

  lastDecisionTile = tilePosition;

  if (!(lastDirection.x && currentDirection.x ||
        lastDirection.y && currentDirection.y)) {
    alignToTileCenter(maze.getTileCenter(tilePosition));
  }

  if (status == GhostStatus::Eaten) {
    updateTargetDirection(maze.getAvailableDirections(tilePosition),
                          targetTile);
  }

  if (tilePosition == maze.getHouseEntry() && status == GhostStatus::Eaten) {
    currentDirection = sf::Vector2i(0, 1);
    status = GhostStatus::EntryHouse;
  }
}

void Ghost::updateEntryHouse(float deltaTime, const Maze &maze) {

  move(deltaTime, maze);

  if (!isAtTileCenter(maze.getTileCenter(tilePosition)) ||
      tilePosition == lastDecisionTile) {
    return;
  }

  lastDecisionTile = tilePosition;

  if (tilePosition.y == maze.getHouseBottom() - 1) {
    status = GhostStatus::LeavingHouse;
  }
}

void Ghost::move(float deltaTime, const Maze &maze) {
  screenPosition.x += currentDirection.x * speed * deltaTime;
  screenPosition.y += currentDirection.y * speed * deltaTime;

  shape.setPosition(screenPosition);

  tilePosition = maze.getTilePosition(screenPosition);
}

// ========================================
// Direction and Behavior
// ========================================

bool Ghost::handleReversal(const Maze &maze, bool reverseGhost) {
  if (reverseGhost) {
    shouldReverseDirection = true;
  }

  if (!shouldReverseDirection) {
    return false;
  }

  sf::Vector2f tileCenter = maze.getTileCenter(tilePosition);

  if (isAtTileCenter(tileCenter)) {

    currentDirection = currentDirection * -1;
    lastDirection = currentDirection;
    shouldReverseDirection = false;

    lastDecisionTile = tilePosition;
  }

  return true;
}

void Ghost::updateTargetDirection(
    const std::vector<sf::Vector2i> &allowDirections, sf::Vector2i targetTile) {

  std::cout << currentDirection.x << currentDirection.y << '\n';
  std::cout << lastDirection.x << lastDirection.y << '\n';
  std::cout << tilePosition.x << tilePosition.y << '\n';
  std::cout << "====\n";
  std::cout << canLeave;

  switch (status) {
  case GhostStatus::Active:
    std::cout << "Active\n";
    break;
  case GhostStatus::LeavingHouse:
    std::cout << "Leaving\n";
    break;
  default:
    std::cout << "Other\n";
    break;
  }

  // The Ghost cannot turn back => removing backward direction
  std::vector<sf::Vector2i> validDirections;

  for (auto direction : allowDirections) {

    if (direction != -currentDirection) {
      validDirections.push_back(direction);
    }
  }

  std::vector<int> distances;

  // Calculate distance from new potential tile to targetTile
  for (auto direction : validDirections) {

    sf::Vector2i distance;

    distance.x = tilePosition.x + direction.x;
    distance.y = tilePosition.y + direction.y;

    int dx = distance.x - targetTile.x;
    int dy = distance.y - targetTile.y;

    // Calcualte euclidean distance and add it into vector
    distances.push_back(dx * dx + dy * dy);
  }

  // Find minimal distance
  int minDistance = distances[0];

  for (int distance : distances) {
    if (distance < minDistance) {
      minDistance = distance;
    }
  }

  // Find add minimal values (there could be 1 or two minimal values to target
  // tile)
  std::vector<sf::Vector2i> bestDirections;

  for (std::size_t i = 0; i < distances.size(); i++) {
    if (distances[i] == minDistance) {
      bestDirections.push_back(validDirections[i]);
    }
  }

  for (auto priorityDirection : directionOrder) {
    for (auto bestDirection : bestDirections) {
      if (priorityDirection == bestDirection) {
        lastDirection = currentDirection;
        currentDirection = priorityDirection;
        return;
      }
    }
  }
}

void Ghost::updateFrightenedDirection(
    const std::vector<sf::Vector2i> &allowDirections) {
  // The Ghost cannot turn back => removing backward direction
  std::vector<sf::Vector2i> validDirections;

  for (auto direction : allowDirections) {

    if (direction != -currentDirection) {
      validDirections.push_back(direction);
    }
  }

  std::uniform_int_distribution<int> distribution(
      0, static_cast<int>(validDirections.size()) - 1);

  lastDirection = currentDirection;
  currentDirection = validDirections[distribution(randomGenerator)];
}

// ========================================
// Maze Interactions
// ========================================

bool Ghost::handleTunnel(const Maze &maze) {
  if (!maze.isTunnel(tilePosition)) {
    return false;
  }

  if (tilePosition.x == 0 && currentDirection != sf::Vector2i(1, 0)) {

    sf::Vector2i targetTile(maze.getWidth() - 1, tilePosition.y);

    tilePosition = targetTile;
    screenPosition = maze.getTileCenter(targetTile);
  }

  if (tilePosition.x == maze.getWidth() - 1 &&
      currentDirection != sf::Vector2i(-1, 0)) {

    sf::Vector2i targetTile(1, tilePosition.y);

    tilePosition = targetTile;
    screenPosition = maze.getTileCenter(targetTile);
  }

  return true;
}

bool Ghost::handleSpecialZones(const Maze &maze) {
  if (maze.isSpecialZone(tilePosition) && currentDirection.x != 0) {
    return true;
  }
  return false;
}

// ========================================
// Position Helpers
// ========================================

bool Ghost::isAtTileCenter(sf::Vector2f tileCenter) const {

  float tolerance = 0.5;

  float positionX = std::abs(screenPosition.x - tileCenter.x);
  float positionY = std::abs(screenPosition.y - tileCenter.y);

  return positionX < tolerance && positionY < tolerance;
}

void Ghost::alignToTileCenter(sf::Vector2f tileCenter) {

  if (lastDirection.x != 0) {
    screenPosition.x = tileCenter.x;
  }

  if (lastDirection.y != 0) {
    screenPosition.y = tileCenter.y;
  }

  shape.setPosition(screenPosition);
}

// ========================================
// Getters
// ========================================

char Ghost::getType() const { return type; }

sf::Vector2i Ghost::getTilePosition() const { return tilePosition; }

GhostStatus Ghost::getStatus() const { return status; }