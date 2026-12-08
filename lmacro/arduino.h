#pragma once

#include <string>
#include <vector>

namespace Arduino {

bool IsConnected();
bool Connect(const std::string& comPort);
void Disconnect();

std::vector<std::string> ListComPorts();

void SendMove(int dx, int dy);
void ClearBuffer();

// logitech Smoothing(AT,cx,cy) — Arduino'ya AT ms icinde dagitilir (RecoilArduino ile ayni)
bool Smoothing(int durationMs, int totalX, int totalY);

} // namespace Arduino
