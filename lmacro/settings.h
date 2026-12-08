#pragma once

#include <string>

namespace Settings {

float Sensitivity();
float AdsSensitivity();
float Fov();

void Set(float sensitivity, float adsSensitivity, float fov);

const std::string& ComPort();
void SetComPort(const std::string& com);

bool Load();
void SaveCurrent();
void WriteDefaultConfigIfMissing();

} // namespace Settings
