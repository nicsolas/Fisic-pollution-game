#pragma once

#include "core/simulation.h"

namespace eco::app {

struct CalibrationUiUpdateResult {
    bool fast_traveled_to_overworld = false;
};

CalibrationUiUpdateResult UpdateCalibrationAndWorkshopUiInput(
    eco::WorldContext& world,
    float dt,
    bool allow_input = true,
    bool modal_was_open_before_step = true);

void DrawHudAndCalibrationModalScreenSpace(
    const eco::WorldContext& world,
    bool allow_mouse_hover = true);

} // namespace eco::app
