#include "edge_switch_controller.h"
#include <chrono>

namespace anyclick {

EdgeSwitchController::EdgeSwitchController(QObject* parent) : QObject(parent) {}

void EdgeSwitchController::resetCooldown() {
  lastSwitchMs = 0;
}

void EdgeSwitchController::onPointerMoved(int x, int y, int width, int height,
                                          const QString& activeDeviceId,
                                          const QString& leftNeighbor,
                                          const QString& rightNeighbor) {
  if (!isEnabled) return;
  if (width <= 0 || height <= 0) return;

  auto nowMs = std::chrono::duration_cast<std::chrono::milliseconds>(
                   std::chrono::steady_clock::now().time_since_epoch())
                   .count();
  if (lastSwitchMs && (nowMs - lastSwitchMs) < cooldown) return;

  bool atLeft = x <= threshold;
  bool atRight = (width - x) <= threshold;
  if (!atLeft && !atRight) return;

  QString target = atLeft ? leftNeighbor : rightNeighbor;
  if (target.isEmpty() || target == activeDeviceId) return;

  lastSwitchMs = nowMs + delayMs; // delay gate
  // For MVP, emit immediately; a real impl would add a timer honoring delayMs
  emit shouldSwitchTo(target);
}

}  // namespace anyclick



