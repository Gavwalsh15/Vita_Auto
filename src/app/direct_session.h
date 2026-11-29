#pragma once

#include "app/app_errors.h"
#include "app/settings.h"

namespace app {
namespace direct_session {

enum class Status { WaitingForPhone, Connecting };

// Main-thread controls for the single IO owner. Join before starting again.
bool start(const Settings& settings);
void requestStop();
Status status();
bool carplayActive();
bool finished();
void join();
bool canRestart();
AppError lastError();
int lastErrorDetail();
const char* lastErrorName();

} // namespace direct_session
} // namespace app
