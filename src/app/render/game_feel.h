#pragma once

#include <raylib.h>

#include <array>
#include <cstdint>

#include "core/math_types.h"
#include "core/simulation.h"

namespace eco::app {

struct SquashScale {
    float x = 1.0f;
    float y = 1.0f;
};

struct DustParticle {
    bool active = false;
    eco::Vec2 pos{0.0f, 0.0f};
    eco::Vec2 vel{0.0f, 0.0f};
    float radius = 2.5f;
    float life = 0.0f;
    float max_life = 0.30f;
    Color color{215, 206, 188, 190};
};

class GameFeelSystem {
public:
    static constexpr std::size_t kMaxDustParticles = 48;

    void Reset() noexcept;
    void ClearWorldParticles() noexcept;

    void SetShakeStrength(float strength01) noexcept;
    [[nodiscard]] float ShakeStrength() const noexcept { return shake_strength_; }

    void AddTrauma(float amount) noexcept;
    void TriggerHitStop(float duration_sec) noexcept;
    void TriggerCalibrationError() noexcept;

    // Osserva gli eventi del mondo (salti, atterraggi, cambi di direzione, calibrazioni, sblocchi)
    // e aggiorna trauma, hit-stop, squash & stretch e pool di particelle polvere in tempo reale.
    void Update(
        const eco::WorldContext& world,
        float real_dt,
        bool in_gameplay,
        bool paused_or_overlay) noexcept;

    [[nodiscard]] bool IsHitStopActive() const noexcept { return hit_stop_timer_ > 0.0f; }
    [[nodiscard]] eco::Vec2 CameraShakeOffset() const noexcept { return shake_offset_; }
    [[nodiscard]] SquashScale PlayerSquash(int player_id) const noexcept;

    void DrawDustParticles() const noexcept;

private:
    struct PlayerTrack {
        bool initialized = false;
        bool prev_grounded = true;
        float prev_y_vel = 0.0f;
        eco::Vec2 prev_vel{0.0f, 0.0f};
        float dust_cooldown = 0.0f;
        float scale_x = 1.0f;
        float scale_y = 1.0f;
    };

    void SpawnDustBurst(
        eco::Vec2 foot_pos,
        int count,
        float spread_vx,
        float lift_vy,
        Color tint) noexcept;
    [[nodiscard]] Color DustColorForScene(const eco::WorldContext& world) const noexcept;
    [[nodiscard]] float NextRand01() noexcept;

    float shake_strength_ = 1.0f;
    float trauma_ = 0.0f;
    float shake_time_ = 0.0f;
    eco::Vec2 shake_offset_{0.0f, 0.0f};
    float hit_stop_timer_ = 0.0f;

    std::array<PlayerTrack, eco::kMaxPlayers> player_tracks_{};
    std::array<DustParticle, kMaxDustParticles> dust_pool_{};
    std::size_t dust_cursor_ = 0;
    std::uint32_t rng_state_ = 0x2468ACE1u;

    // Snapshot leggero per rilevare eventi discreti senza toccare core/
    bool has_prev_world_ = false;
    eco::GameMode prev_mode_ = eco::GameMode::Overworld;
    eco::ZoneId prev_zone_ = eco::ZoneId::DawnTerraces;
    eco::StructureId prev_structure_ = eco::StructureId::HypogeanCisterns;
    int prev_trials_run_ = 0;
    bool prev_architect_recruited_ = false;
    bool prev_solar_gate_open_ = false;
    bool prev_jade_bridge_unlocked_ = false;
    bool prev_laminar_ford_open_ = false;
    bool prev_sim_completed_ = false;
    std::array<eco::MachineState, static_cast<std::size_t>(eco::MachineType::Count)> prev_machine_states_{};
    std::array<eco::CalibrationApproach, static_cast<std::size_t>(eco::MachineType::Count)> prev_machine_approaches_{};
};

// Accesso globale opzionale (nullptr in --headless-e2e e eco_tests)
void SetGlobalGameFeel(GameFeelSystem* feel) noexcept;
[[nodiscard]] GameFeelSystem* GetGlobalGameFeel() noexcept;
void SetGlobalShakeStrength(float strength01) noexcept;
void NotifyCalibrationErrorFeedback() noexcept;

} // namespace eco::app
