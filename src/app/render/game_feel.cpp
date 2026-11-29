#include "app/render/game_feel.h"

#include <algorithm>
#include <cmath>

#include "app/render/palette.h"

namespace eco::app {

namespace {

GameFeelSystem* g_game_feel = nullptr;
float g_pending_shake_strength = 1.0f;

constexpr float kTraumaDecayPerSec = 1.75f;
constexpr float kMaxShakeOffsetX = 10.0f;
constexpr float kMaxShakeOffsetY = 7.0f;
constexpr float kMaxHitStopSec = 0.065f;
constexpr float kSquashReturnRate = 16.0f;

} // namespace

void GameFeelSystem::Reset() noexcept {
    trauma_ = 0.0f;
    shake_time_ = 0.0f;
    shake_offset_ = {0.0f, 0.0f};
    hit_stop_timer_ = 0.0f;
    has_prev_world_ = false;
    for (auto& tr : player_tracks_) {
        tr = PlayerTrack{};
    }
    ClearWorldParticles();
}

void GameFeelSystem::ClearWorldParticles() noexcept {
    for (auto& d : dust_pool_) {
        d.active = false;
    }
    dust_cursor_ = 0;
}

void GameFeelSystem::SetShakeStrength(float strength01) noexcept {
    shake_strength_ = std::clamp(strength01, 0.0f, 1.0f);
}

void GameFeelSystem::AddTrauma(float amount) noexcept {
    if (!std::isfinite(amount) || amount <= 0.0f) {
        return;
    }
    trauma_ = std::clamp(trauma_ + amount, 0.0f, 1.0f);
}

void GameFeelSystem::TriggerHitStop(float duration_sec) noexcept {
    if (!std::isfinite(duration_sec) || duration_sec <= 0.0f) {
        return;
    }
    const float clamped = std::clamp(duration_sec, 0.0f, kMaxHitStopSec);
    // Evita di ri-bloccare su micro-eventi sovrapposti: estende solo fino al massimo consentito.
    if (clamped > hit_stop_timer_) {
        hit_stop_timer_ = clamped;
    }
}

void GameFeelSystem::TriggerCalibrationError() noexcept {
    AddTrauma(0.32f);
}

float GameFeelSystem::NextRand01() noexcept {
    rng_state_ = rng_state_ * 1664525u + 1013904223u;
    return static_cast<float>((rng_state_ >> 8) & 0x00FFFFFFu) / 16777215.0f;
}

Color GameFeelSystem::DustColorForScene(const eco::WorldContext& world) const noexcept {
    if (world.current_mode == eco::GameMode::Structure) {
        if (world.active_structure == eco::StructureId::HypogeanCisterns) {
            return Color{178, 212, 224, 185};
        }
        if (world.active_structure == eco::StructureId::GeothermalChamber) {
            return Color{216, 184, 152, 185};
        }
        return Color{214, 206, 192, 185};
    }
    switch (world.current_zone) {
        case eco::ZoneId::CanalQuarter:
            return Color{186, 216, 224, 175};
        case eco::ZoneId::HangingGardens:
            return Color{202, 224, 190, 175};
        case eco::ZoneId::FumaroleCaldera:
            return Color{212, 178, 152, 185};
        case eco::ZoneId::WindPlateau:
            return Color{210, 214, 220, 180};
        case eco::ZoneId::DawnTerraces:
        case eco::ZoneId::HarmonySanctuary:
        case eco::ZoneId::Count:
            break;
    }
    return Color{226, 214, 190, 180};
}

void GameFeelSystem::SpawnDustBurst(
    eco::Vec2 foot_pos,
    int count,
    float spread_vx,
    float lift_vy,
    Color tint) noexcept {
    const int n = std::clamp(count, 1, 8);
    for (int i = 0; i < n; ++i) {
        DustParticle& p = dust_pool_[dust_cursor_];
        dust_cursor_ = (dust_cursor_ + 1) % kMaxDustParticles;

        const float u = (n > 1)
                            ? (static_cast<float>(i) / static_cast<float>(n - 1) * 2.0f - 1.0f)
                            : 0.0f;
        const float jitter_x = (NextRand01() * 2.0f - 1.0f) * 0.35f;
        const float jitter_y = NextRand01();

        p.active = true;
        p.pos = {foot_pos.x + u * 6.0f + jitter_x * 4.0f, foot_pos.y - 1.5f};
        p.vel = {
            (u + jitter_x) * spread_vx,
            -(lift_vy * (0.55f + 0.65f * jitter_y))
        };
        p.radius = 2.0f + NextRand01() * 2.1f;
        p.max_life = 0.22f + NextRand01() * 0.16f;
        p.life = p.max_life;
        p.color = tint;
    }
}

void GameFeelSystem::Update(
    const eco::WorldContext& world,
    float real_dt,
    bool in_gameplay,
    bool paused_or_overlay) noexcept {
    const float dt = (std::isfinite(real_dt) && real_dt > 0.0f) ? std::min(real_dt, 0.1f) : 0.0f;

    // 1. Hit-stop decade sempre in tempo reale (mai bloccato da time-scale)
    if (!paused_or_overlay && hit_stop_timer_ > 0.0f) {
        hit_stop_timer_ = std::max(0.0f, hit_stop_timer_ - dt);
    }

    // 2. Trauma-based Screen Shake (decade in tempo reale anche durante hit-stop)
    if (trauma_ > 0.0f && !paused_or_overlay) {
        trauma_ = std::max(0.0f, trauma_ - kTraumaDecayPerSec * dt);
        shake_time_ += dt * 36.0f;
        const float shake = trauma_ * trauma_ * shake_strength_;
        if (shake > 1e-4f) {
            shake_offset_ = {
                kMaxShakeOffsetX * shake * std::sin(shake_time_ * 1.7f),
                kMaxShakeOffsetY * shake * std::sin(shake_time_ * 2.3f)
            };
        } else {
            shake_offset_ = {0.0f, 0.0f};
        }
    } else if (trauma_ <= 0.0f) {
        shake_offset_ = {0.0f, 0.0f};
    }

    if (!in_gameplay) {
        has_prev_world_ = false;
        ClearWorldParticles();
        for (auto& tr : player_tracks_) {
            tr.initialized = false;
            tr.scale_x = 1.0f;
            tr.scale_y = 1.0f;
        }
        return;
    }

    // 3. Osservazione eventi discreti del mondo (calibrazioni, sblocchi, cambio scena)
    if (!has_prev_world_) {
        has_prev_world_ = true;
        prev_mode_ = world.current_mode;
        prev_zone_ = world.current_zone;
        prev_structure_ = world.active_structure;
        prev_trials_run_ = world.total_trials_run;
        prev_architect_recruited_ = world.ecosystem.architect_recruited;
        prev_solar_gate_open_ = world.zone_mechanics.solar_gate_open;
        prev_jade_bridge_unlocked_ = world.zone_mechanics.jade_bridge_unlocked;
        prev_laminar_ford_open_ = world.zone_mechanics.laminar_ford_open;
        prev_sim_completed_ = world.simulation_completed;
        for (std::size_t i = 0; i < world.machines.size(); ++i) {
            prev_machine_states_[i] = world.machines[i].state;
            prev_machine_approaches_[i] = world.machines[i].approach;
        }
    } else {
        const bool scene_changed =
            (world.current_mode != prev_mode_) ||
            (world.current_mode == eco::GameMode::Overworld && world.current_zone != prev_zone_) ||
            (world.current_mode == eco::GameMode::Structure && world.active_structure != prev_structure_);

        if (scene_changed) {
            ClearWorldParticles();
            for (auto& tr : player_tracks_) {
                tr.initialized = false;
                tr.scale_x = 1.0f;
                tr.scale_y = 1.0f;
            }
            if (world.current_mode != prev_mode_) {
                AddTrauma(0.18f);
            }
            prev_mode_ = world.current_mode;
            prev_zone_ = world.current_zone;
            prev_structure_ = world.active_structure;
        }

        // Impulso di prova / colpo d'ariete
        if (world.total_trials_run > prev_trials_run_) {
            AddTrauma(0.32f);
            prev_trials_run_ = world.total_trials_run;
        }

        // Calibrazione completata (Pulita / Critica / Bypass): trauma + micro hit-stop (45-55 ms)
        for (std::size_t i = 0; i < world.machines.size(); ++i) {
            const eco::MachineState st = world.machines[i].state;
            const eco::CalibrationApproach ap = world.machines[i].approach;
            if (st != prev_machine_states_[i] || ap != prev_machine_approaches_[i]) {
                if (ap == eco::CalibrationApproach::RiskyEfficient) {
                    AddTrauma(0.48f);
                    TriggerHitStop(0.055f);
                } else if (ap == eco::CalibrationApproach::DirtyImmediate ||
                           st == eco::MachineState::BypassedDirty) {
                    AddTrauma(0.44f);
                    TriggerHitStop(0.045f);
                } else if (st == eco::MachineState::CleanActive ||
                           ap == eco::CalibrationApproach::CleanSlow) {
                    AddTrauma(0.36f);
                    TriggerHitStop(0.050f);
                }
                prev_machine_states_[i] = st;
                prev_machine_approaches_[i] = ap;
            }
        }

        // Sblocchi strutturali / portali / ponti / epilogo: trauma + micro hit-stop (55 ms)
        const bool unlocked_major =
            (world.ecosystem.architect_recruited && !prev_architect_recruited_) ||
            (world.zone_mechanics.solar_gate_open && !prev_solar_gate_open_) ||
            (world.zone_mechanics.jade_bridge_unlocked && !prev_jade_bridge_unlocked_) ||
            (world.zone_mechanics.laminar_ford_open && !prev_laminar_ford_open_) ||
            (world.simulation_completed && !prev_sim_completed_);
        if (unlocked_major) {
            AddTrauma(0.46f);
            TriggerHitStop(0.055f);
        }
        prev_architect_recruited_ = world.ecosystem.architect_recruited;
        prev_solar_gate_open_ = world.zone_mechanics.solar_gate_open;
        prev_jade_bridge_unlocked_ = world.zone_mechanics.jade_bridge_unlocked;
        prev_laminar_ford_open_ = world.zone_mechanics.laminar_ford_open;
        prev_sim_completed_ = world.simulation_completed;
    }

    if (paused_or_overlay || world.interlude.active) {
        return;
    }

    // 4. Squash & Stretch e particelle di polvere ai piedi per ogni giocatore attivo
    const Color dust_tint = DustColorForScene(world);
    const float return_alpha = 1.0f - std::exp(-kSquashReturnRate * dt);
    const bool in_structure = (world.current_mode == eco::GameMode::Structure);

    for (int id = 0; id < eco::kMaxPlayers; ++id) {
        const eco::Player* p = world.players.GetPlayer(id);
        PlayerTrack& tr = player_tracks_[static_cast<std::size_t>(id)];
        if (p == nullptr || !p->active) {
            tr.initialized = false;
            tr.scale_x = 1.0f;
            tr.scale_y = 1.0f;
            continue;
        }

        if (tr.dust_cooldown > 0.0f) {
            tr.dust_cooldown = std::max(0.0f, tr.dust_cooldown - dt);
        }

        const eco::Vec2 foot_pos{p->pos.x + p->size.x * 0.5f, p->pos.y + p->size.y};

        if (!tr.initialized) {
            tr.initialized = true;
            tr.prev_grounded = p->isGrounded;
            tr.prev_y_vel = p->y_velocity;
            tr.prev_vel = p->vel;
            tr.scale_x = 1.0f;
            tr.scale_y = 1.0f;
            continue;
        }

        if (in_structure) {
            // Decollo salto: allungamento verticale + puff di polvere
            if (tr.prev_grounded && !p->isGrounded && p->y_velocity < -100.0f) {
                tr.scale_x = 0.80f;
                tr.scale_y = 1.24f;
                SpawnDustBurst(foot_pos, 4, 42.0f, 22.0f, dust_tint);
                tr.dust_cooldown = 0.14f;
            }
            // Atterraggio: schiacciamento orizzontale proporzionale alla velocita' di caduta
            else if (!tr.prev_grounded && p->isGrounded) {
                const float fall_speed = std::max(0.0f, tr.prev_y_vel);
                const float impact = std::clamp((fall_speed - 120.0f) / 680.0f, 0.22f, 1.0f);
                tr.scale_x = 1.0f + 0.28f * impact;
                tr.scale_y = 1.0f - 0.24f * impact;
                const int puff_count = (impact > 0.65f) ? 5 : 4;
                SpawnDustBurst(foot_pos, puff_count, 48.0f + 28.0f * impact, 18.0f + 14.0f * impact, dust_tint);
                if (fall_speed > 500.0f) {
                    AddTrauma(0.14f + 0.14f * impact);
                }
                tr.dust_cooldown = 0.14f;
            }
            // Cambio di direzione rapido a terra nelle strutture
            else if (p->isGrounded && tr.dust_cooldown <= 0.0f &&
                     std::fabs(tr.prev_vel.x) > 130.0f &&
                     (tr.prev_vel.x * p->vel.x < -2500.0f)) {
                tr.scale_x = 1.08f;
                tr.scale_y = 0.93f;
                SpawnDustBurst(foot_pos, 3, 34.0f, 16.0f, dust_tint);
                tr.dust_cooldown = 0.22f;
            }
        } else {
            // Overworld: scatti / cambi di direzione rapidi
            const float prev_spd_sq = tr.prev_vel.LengthSquared();
            const float cur_spd_sq = p->vel.LengthSquared();
            const bool sharp_turn =
                (prev_spd_sq > 120.0f * 120.0f) &&
                (cur_spd_sq > 90.0f * 90.0f) &&
                (tr.prev_vel.Dot(p->vel) < -6500.0f);
            const bool sprint_burst =
                (prev_spd_sq < 60.0f * 60.0f) &&
                (cur_spd_sq > (eco::kTopDownSpeed * 1.10f) * (eco::kTopDownSpeed * 1.10f));
            if (tr.dust_cooldown <= 0.0f && (sharp_turn || sprint_burst)) {
                tr.scale_x = 1.07f;
                tr.scale_y = 0.94f;
                SpawnDustBurst(foot_pos, 3, 32.0f, 14.0f, dust_tint);
                tr.dust_cooldown = 0.24f;
            }
        }

        // Ritorno fluido verso scala 1:1 con snap preciso a riposo
        tr.scale_x += (1.0f - tr.scale_x) * return_alpha;
        tr.scale_y += (1.0f - tr.scale_y) * return_alpha;
        if (std::fabs(tr.scale_x - 1.0f) < 0.002f) {
            tr.scale_x = 1.0f;
        }
        if (std::fabs(tr.scale_y - 1.0f) < 0.002f) {
            tr.scale_y = 1.0f;
        }

        tr.prev_grounded = p->isGrounded;
        tr.prev_y_vel = p->y_velocity;
        tr.prev_vel = p->vel;
    }

    // 5. Aggiornamento pool fisso particelle di polvere
    if (!IsHitStopActive()) {
        for (auto& d : dust_pool_) {
            if (!d.active) {
                continue;
            }
            d.life -= dt;
            if (d.life <= 0.0f) {
                d.active = false;
                continue;
            }
            d.pos += d.vel * dt;
            const float drag = std::exp(-6.5f * dt);
            d.vel.x *= drag;
            d.vel.y = d.vel.y * drag + 22.0f * dt;
        }
    }
}

SquashScale GameFeelSystem::PlayerSquash(int player_id) const noexcept {
    if (player_id < 0 || player_id >= eco::kMaxPlayers) {
        return {1.0f, 1.0f};
    }
    const PlayerTrack& tr = player_tracks_[static_cast<std::size_t>(player_id)];
    return {tr.scale_x, tr.scale_y};
}

void GameFeelSystem::DrawDustParticles() const noexcept {
    for (const auto& d : dust_pool_) {
        if (!d.active || d.max_life <= 0.0f) {
            continue;
        }
        const float u = std::clamp(d.life / d.max_life, 0.0f, 1.0f);
        const float r = d.radius * (0.45f + 0.55f * u);
        const Color col = pal::WithAlpha(
            d.color,
            static_cast<unsigned char>(static_cast<float>(d.color.a) * u * u));
        DrawCircleV({d.pos.x, d.pos.y}, r, col);
    }
}

void SetGlobalGameFeel(GameFeelSystem* feel) noexcept {
    g_game_feel = feel;
    if (g_game_feel != nullptr) {
        g_game_feel->SetShakeStrength(g_pending_shake_strength);
    }
}

GameFeelSystem* GetGlobalGameFeel() noexcept {
    return g_game_feel;
}

void SetGlobalShakeStrength(float strength01) noexcept {
    g_pending_shake_strength = std::clamp(strength01, 0.0f, 1.0f);
    if (g_game_feel != nullptr) {
        g_game_feel->SetShakeStrength(g_pending_shake_strength);
    }
}

void NotifyCalibrationErrorFeedback() noexcept {
    if (g_game_feel != nullptr) {
        g_game_feel->TriggerCalibrationError();
    }
}

} // namespace eco::app
