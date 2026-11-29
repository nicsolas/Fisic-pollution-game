#pragma once

#include <array>
#include <cstddef>

#include "app/game_state.h"
#include "app/pause_settings_menu.h"
#include "app/story_ui.h"
#include "core/simulation.h"

namespace eco::app {

enum class OverlayKind : int {
    None = 0,
    CalibrationModal = 1,
    WorkshopBlackboard = 2,
    WorkshopFastTravel = 3,
    Journal = 4,
    PauseMenu = 5,
    SettingsMenu = 6
};

// Stack unificato degli overlay attivi (zero allocazioni, priorita' deterministica).
// Garantisce che ESC / Cancel chiuda sempre e solo l'overlay in cima allo stack
// e impedisce sovrapposizioni incoerenti tra modal di mondo e Diario.
class OverlayStack {
public:
    static constexpr std::size_t kMaxDepth = 6;

    void SyncFromState(
        AppContext& ctx,
        const PauseSettingsMenu& pause_menu,
        JournalOverlay& journal) noexcept {
        // Impedisce sovrapposizioni incoerenti tra modal del mondo (Calibrazione / Lavagna / Tavolo)
        if (ctx.world.calibration_modal.is_open) {
            ctx.world.workshop_blackboard_open = false;
            ctx.world.workshop_fast_travel_open = false;
        } else if (ctx.world.workshop_blackboard_open && ctx.world.workshop_fast_travel_open) {
            ctx.world.workshop_blackboard_open = false;
        }

        // Il Diario non puo' restare aperto contemporaneamente a un modal del mondo
        const bool any_world_modal =
            ctx.world.calibration_modal.is_open ||
            ctx.world.workshop_blackboard_open ||
            ctx.world.workshop_fast_travel_open;
        if (any_world_modal && journal.IsOpen()) {
            journal.Close();
        }

        // Ricostruisce lo stack in ordine di priorita' (dal basso verso l'alto)
        depth_ = 0;
        if (ctx.world.calibration_modal.is_open) {
            PushUnique(OverlayKind::CalibrationModal);
        } else if (ctx.world.workshop_blackboard_open) {
            PushUnique(OverlayKind::WorkshopBlackboard);
        } else if (ctx.world.workshop_fast_travel_open) {
            PushUnique(OverlayKind::WorkshopFastTravel);
        } else if (journal.IsOpen()) {
            PushUnique(OverlayKind::Journal);
        }

        if (pause_menu.IsOpen()) {
            if (pause_menu.IsInSettingsSubmenu()) {
                PushUnique(OverlayKind::PauseMenu);
                PushUnique(OverlayKind::SettingsMenu);
            } else {
                PushUnique(OverlayKind::PauseMenu);
            }
        }
    }

    [[nodiscard]] bool Empty() const noexcept { return depth_ == 0; }
    [[nodiscard]] std::size_t Size() const noexcept { return depth_; }

    [[nodiscard]] OverlayKind Top() const noexcept {
        return (depth_ > 0) ? stack_[depth_ - 1] : OverlayKind::None;
    }

    [[nodiscard]] bool HasAny() const noexcept { return depth_ > 0; }

    [[nodiscard]] bool BlocksWorldSimulation() const noexcept {
        const OverlayKind top = Top();
        return top == OverlayKind::PauseMenu ||
               top == OverlayKind::SettingsMenu ||
               top == OverlayKind::Journal;
    }

    [[nodiscard]] bool HasWorldModal() const noexcept {
        const OverlayKind top = Top();
        return top == OverlayKind::CalibrationModal ||
               top == OverlayKind::WorkshopBlackboard ||
               top == OverlayKind::WorkshopFastTravel;
    }

    [[nodiscard]] bool CanOpenJournal(
        const AppContext& ctx,
        bool in_gameplay_state) const noexcept {
        return in_gameplay_state &&
               !ctx.world.interlude.active &&
               (Empty() || Top() == OverlayKind::Journal);
    }

    // Chiude ESCLUSIVAMENTE l'overlay in cima allo stack. Restituisce true se un overlay e' stato chiuso.
    bool PopTop(
        AppContext& ctx,
        PauseSettingsMenu& pause_menu,
        JournalOverlay& journal) noexcept {
        switch (Top()) {
            case OverlayKind::SettingsMenu:
                pause_menu.CloseTopLayer();
                return true;
            case OverlayKind::PauseMenu:
                pause_menu.Close();
                ctx.block_state_input_this_frame = true;
                return true;
            case OverlayKind::Journal:
                journal.Close();
                ctx.block_state_input_this_frame = true;
                return true;
            case OverlayKind::CalibrationModal:
                ctx.world.calibration_modal.Cancel();
                ctx.block_state_input_this_frame = true;
                return true;
            case OverlayKind::WorkshopBlackboard:
                ctx.world.workshop_blackboard_open = false;
                ctx.block_state_input_this_frame = true;
                return true;
            case OverlayKind::WorkshopFastTravel:
                ctx.world.workshop_fast_travel_open = false;
                ctx.block_state_input_this_frame = true;
                return true;
            case OverlayKind::None:
                break;
        }
        return false;
    }

private:
    void PushUnique(OverlayKind kind) noexcept {
        if (depth_ < kMaxDepth) {
            stack_[depth_++] = kind;
        }
    }

    std::array<OverlayKind, kMaxDepth> stack_{};
    std::size_t depth_ = 0;
};

} // namespace eco::app
