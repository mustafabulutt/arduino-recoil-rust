#pragma once

namespace Input {

bool StartMouseHook();
void StopMouseHook();
void PumpMessages();
void ProcessPending();
void PrintActiveStatus();

} // namespace Input
