#pragma once

namespace snake {

enum class SessionState { Ready, Running, Paused, GameOver, Won };
enum class PauseReason { None, User, WindowInactive, Confirmation };

} // namespace snake
