#pragma once

namespace Weapons {

void InitAll();

void CycleWeaponMenu(int wheelDelta);
void CycleScopeMenu(int wheelDelta);
void ToggleHoloIron();

void RunSpray();

const char* ActiveWeaponName();

} // namespace Weapons
