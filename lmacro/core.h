#pragma once

namespace Core {

void Init();
void Shutdown();

void PreciseWaitMs(double ms);

int Round(float v);
float ScreenMultiplier();

// Sadece tus okuma (enjeksiyon yok) — tetik icin
bool IsMouseDown(int button);
bool IsCrouch();
bool IsFireDown();
bool IsAdsDown();

// Fare hareketi yalnizca Arduino seri portu uzerinden
bool Smoothing(int steps, int totalX, int totalY);

} // namespace Core
