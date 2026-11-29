#include "app/calibration_ui.h"

#include <raylib.h>

#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>

#include "app/audio/audio_engine.h"
#include "app/raylib_input.h"
#include "app/render/game_feel.h"
#include "app/render/palette.h"
#include "app/render/ui_style.h"
#include "app/render/world_entities.h"
#include "core/collectible.h"
#include "core/ecosystem.h"
#include "core/machine.h"
#include "core/math_types.h"
#include "core/npc.h"
#include "core/player.h"
#include "core/story.h"

namespace eco::app {

namespace {

// =============================================================================
// MINIMAPPA ELEGANTE DELL'OVERWORLD ESPANSO (36x50, 6 distretti)
// =============================================================================
void DrawOverworldMinimap(const eco::WorldContext& world) {
    if (world.current_mode != eco::GameMode::Overworld || world.calibration_modal.is_open) {
        return;
    }

    const Rectangle panel{1064.0f, 158.0f, 200.0f, 146.0f};
    DrawPanelWithHeader(panel, 20, "MAPPA DI MERIDIA", pal::kUiBorderBronze);

    const Rectangle map_r{panel.x + 10.0f, panel.y + 28.0f, panel.width - 20.0f, 96.0f};
    DrawRectangleRec(map_r, Color{12, 18, 26, 240});

    const eco::Tilemap& tm = world.overworld.tilemap;
    const float world_w = std::max(1.0f, tm.WorldWidth());
    const float world_h = std::max(1.0f, tm.WorldHeight());
    const float poll = world.ecosystem.PollutionRatio();

    auto to_mini = [&](eco::Vec2 wp) -> Vector2 {
        return Vector2{
            map_r.x + (wp.x / world_w) * map_r.width,
            map_r.y + (wp.y / world_h) * map_r.height
        };
    };

    // 1. Sfondo del distretto attivo secondo la palette della Conca
    {
        const pal::DistrictPalette& dp = pal::GetDistrictPalette(world.current_zone);
        const Color col = pal::WorldColor(dp.ground_sick, dp.ground_healthy, poll);
        DrawRectangleRec(map_r, pal::WithAlpha(col, 205));
    }

    // 2. Canale orientale e stato del Ponte degli Archi (solo nel Quartiere dei Canali)
    if (world.current_zone == eco::ZoneId::CanalQuarter) {
        const float bridge_x = map_r.x + (32.5f / static_cast<float>(std::max(1, tm.Cols()))) * map_r.width;
        const Color water_c = pal::WorldColor(pal::kSickWater, pal::kHealthyWater, poll);
        DrawLineEx({bridge_x, map_r.y}, {bridge_x, map_r.y + map_r.height}, 3.6f, water_c);
        const float bridge_y = map_r.y + (12.5f / static_cast<float>(std::max(1, tm.Rows()))) * map_r.height;
        DrawRectangle(
            static_cast<int>(bridge_x - 4.0f),
            static_cast<int>(bridge_y - 3.0f),
            8,
            6,
            world.ecosystem.architect_recruited ? pal::kJadeGlow : pal::kAccentDirty);
    }

    // 3. Portali delle strutture interne nella zona attiva (losanghe azzurre/dorate)
    for (const eco::PortalLink& portal : world.overworld.portals) {
        if (portal.source_zone != world.current_zone) {
            continue;
        }
        const Vector2 mp = to_mini(portal.world_center);
        DrawPoly(mp, 4, 4.2f, 0.0f, Color{96, 212, 245, 245});
        DrawPolyLines(mp, 4, 4.5f, 0.0f, RAYWHITE);
    }

    // 4. Reliquie collezionabili della zona attiva (nascoste finche' non scoperte o in Fase 3)
    const bool geodesic_vision =
        (world.ecosystem.ui_phase == eco::UiPhase::Phase3_EngineOverlay);
    for (const eco::CollectibleItem& item : world.collectibles.Items()) {
        if (item.location != eco::LocationId::Overworld || item.zone != world.current_zone) {
            continue;
        }
        if (item.hidden && !item.collected && !geodesic_vision) {
            continue;
        }
        const Vector2 mp = to_mini(item.pos);
        if (item.collected) {
            DrawCircleV(mp, 2.3f, pal::kBronzeBright);
        } else {
            DrawCircleLines(static_cast<int>(mp.x), static_cast<int>(mp.y), 2.5f, pal::WithAlpha(EraAccentColor(item.era), 205));
        }
    }

    // 5. Monumenti fisici della zona attiva
    for (const eco::Machine& m : world.machines) {
        if (m.location != eco::LocationId::Overworld || m.zone != world.current_zone) {
            continue;
        }
        const Vector2 mp = to_mini(m.pos);
        const Color mc = (m.state == eco::MachineState::CleanActive)
                             ? pal::kAccentClean
                             : (m.state == eco::MachineState::BypassedDirty
                                    ? pal::kAccentDirty
                                    : pal::kAmberGlow);
        DrawCircleV(mp, 4.0f, Color{12, 18, 26, 235});
        DrawCircleV(mp, 2.9f, mc);
    }

    // 5b. Varchi monumentali della zona attiva (archi in bronzo) e contorno della zona
    for (const eco::ZoneGateway& gw : world.overworld.active_gateways) {
        const Vector2 gp = to_mini(gw.world_center);
        const bool locked = !world.IsZoneGatewayUnlocked(gw);
        const Color gc = locked ? pal::kAccentWarn : pal::kBronzeBright;
        if (gw.IsHorizontalWall()) {
            DrawRectangle(static_cast<int>(gp.x) - 5, static_cast<int>(gp.y) - 2, 10, 4, gc);
            DrawRectangle(static_cast<int>(gp.x) - 5, static_cast<int>(gp.y) - 4, 2, 8, pal::kBronzeDark);
            DrawRectangle(static_cast<int>(gp.x) + 3, static_cast<int>(gp.y) - 4, 2, 8, pal::kBronzeDark);
        } else {
            DrawRectangle(static_cast<int>(gp.x) - 2, static_cast<int>(gp.y) - 5, 4, 10, gc);
        }
    }
    DrawRectangleLinesEx(map_r, 1.6f, pal::WithAlpha(pal::kJadeGlow, 235));

    // 5c. Faro pulsante sull'obiettivo corrente (solo se la guida e' attiva)
    const eco::GuidanceDisplayState gd = world.ComputeGuidanceDisplay();
    const eco::ObjectiveTarget objective = world.CurrentObjectiveTarget();
    if ((gd.show_compass || gd.show_world_beacon) &&
        objective.valid && objective.location == eco::LocationId::Overworld) {
        const Vector2 op = to_mini(objective.world_pos);
        const float ph = std::fmod(world.sim_time * 0.9f, 1.0f);
        DrawCircleLines(static_cast<int>(op.x), static_cast<int>(op.y), 3.0f + ph * 9.0f,
                        pal::WithAlpha(pal::kJadeGlow, static_cast<unsigned char>(230.0f * (1.0f - ph))));
        DrawCircleV(op, 3.4f, pal::kJadeGlow);
        DrawCircleLines(static_cast<int>(op.x), static_cast<int>(op.y), 4.2f, pal::kBronzeBright);
    }

    // 6. Posizione di Elena Valli (cursore ciano pulsante)
    if (const eco::Player* p0 = world.players.GetPlayer(0); p0 != nullptr && p0->active) {
        const Vector2 pp = to_mini(p0->Center());
        const float pulse = 4.2f + 1.4f * std::sin(world.sim_time * 5.0f);
        DrawCircleLines(static_cast<int>(pp.x), static_cast<int>(pp.y), pulse, pal::WithAlpha(pal::PlayerAccentColor(0), 210));
        DrawCircleV(pp, 2.8f, RAYWHITE);
    }

    DrawRectangleLinesEx(map_r, 1.2f, pal::WithAlpha(pal::kBronze, 190));

    // Legenda compatta sul fondo della minimappa
    const int ly = static_cast<int>(map_r.y + map_r.height) + 6;
    DrawCircle(static_cast<int>(panel.x) + 14, ly + 5, 3.0f, pal::kAccentClean);
    DrawTextShadow("Mon.", static_cast<int>(panel.x) + 20, ly, 10, LIGHTGRAY);
    DrawPoly({panel.x + 62.0f, static_cast<float>(ly + 5)}, 4, 3.5f, 0.0f, Color{96, 212, 245, 245});
    DrawTextShadow("Portali", static_cast<int>(panel.x) + 69, ly, 10, LIGHTGRAY);
    DrawCircle(static_cast<int>(panel.x) + 122, ly + 5, 2.8f, pal::kBronzeBright);
    DrawTextShadow(
        TextFormat("Rel. %d/%d", world.collectibles.CollectedCount(), world.collectibles.TotalCount()),
        static_cast<int>(panel.x) + 128,
        ly,
        10,
        pal::kBronzeBright);
}

// =============================================================================
// BUSSOLA EMPIRICA & GUIDA PROGRESSIVA (usa WorldContext::ComputeGuidanceDisplay)
// Nelle fasi iniziali in modalita' Empirical: NESSUNA bussola fissa, NESSUN metro esatto,
// NESSUNA freccia a bordo schermo e NESSUN anello sopra il monumento.
// =============================================================================
void DrawObjectiveCompass(const eco::WorldContext& world) {
    if (world.calibration_modal.is_open) {
        return;
    }
    const eco::GuidanceDisplayState gd = world.ComputeGuidanceDisplay();
    if (!gd.show_compass && !gd.show_edge_arrow && !gd.show_world_beacon) {
        return;
    }

    const eco::ObjectiveTarget obj = world.CurrentObjectiveTarget();
    const eco::Player* p0 = world.players.GetPlayer(0);
    if (!obj.valid || p0 == nullptr || !p0->active) {
        return;
    }
    if (obj.location != world.ActiveLocation()) {
        return;
    }

    const eco::Vec2 pc = p0->Center();
    const float dx = obj.world_pos.x - pc.x;
    const float dy = obj.world_pos.y - pc.y;
    const float dist_px = std::hypot(dx, dy);
    const int meters = static_cast<int>(dist_px / (eco::kTileSize * 0.5f) + 0.5f);
    const float ang = std::atan2(dy, dx);
    const float pulse = 0.5f + 0.5f * std::sin(world.sim_time * 3.4f);

    const float fade = gd.is_scan_pulse_reveal
                           ? eco::Clamp(world.empirical_compass_timer / 1.8f, 0.18f, 1.0f)
                           : 1.0f;
    const auto sc = [fade](unsigned char a) noexcept -> unsigned char {
        return static_cast<unsigned char>(eco::Clamp(static_cast<float>(a) * fade, 0.0f, 255.0f));
    };

    const float sw = static_cast<float>(eco::kWindowWidth);
    const float sh = static_cast<float>(eco::kWindowHeight);
    const eco::Vec2 cam = world.ActiveCameraTarget();
    const float sx = obj.world_pos.x - cam.x + sw * 0.5f;
    const float sy = obj.world_pos.y - cam.y + sh * 0.5f;
    const bool on_screen = sx > 24.0f && sx < sw - 24.0f && sy > 76.0f && sy < sh - 24.0f;

    if (gd.show_compass) {
        const char* full = gd.show_distance_meters
                               ? TextFormat("-> %s (%d m)", obj.label, meters)
                               : TextFormat("-> %s (Direzione Rilevata)", obj.label);
        const int tw = MeasureUiText(full, 13);
        const int bw = std::max(tw + 58, gd.is_scan_pulse_reveal ? 290 : (tw + 58));
        const int bx = static_cast<int>(sw * 0.5f) - bw / 2;
        const int by = static_cast<int>(sh) - 158;

        if (gd.is_scan_pulse_reveal) {
            const char* emp_tag = TextFormat(
                "RILIEVO EMPIRICO ATTIVO [Q]  (%.1f s)",
                std::max(0.0f, world.empirical_compass_timer));
            const int etw = MeasureUiText(emp_tag, 11) + 20;
            const int etx = static_cast<int>(sw * 0.5f) - etw / 2;
            const int ety = by - 20;
            DrawRectangle(etx, ety, etw, 18, Color{12, 26, 36, sc(220)});
            DrawRectangleLines(etx, ety, etw, 18, pal::WithAlpha(pal::kJadeGlow, sc(215)));
            DrawTextShadow(emp_tag, etx + 10, ety + 3, 11, pal::WithAlpha(pal::kJadeGlow, sc(250)));
        }

        DrawRectangle(bx + 2, by + 2, bw, 30, Color{0, 0, 0, sc(110)});
        DrawRectangle(bx, by, bw, 30, Color{14, 22, 32, sc(226)});
        DrawRectangleLines(bx, by, bw, 30, pal::WithAlpha(pal::kBronze, sc(235)));
        DrawRectangleLines(
            bx + 2,
            by + 2,
            bw - 4,
            26,
            pal::WithAlpha(pal::kJade, sc(static_cast<unsigned char>(110 + 90 * pulse))));

        const Vector2 cc{static_cast<float>(bx) + 20.0f, static_cast<float>(by) + 15.0f};
        DrawCircleV(cc, 12.0f, Color{18, 30, 40, sc(255)});
        DrawCircleLines(static_cast<int>(cc.x), static_cast<int>(cc.y), 12.0f, pal::WithAlpha(pal::kBronzeBright, sc(255)));
        const Vector2 tip{cc.x + std::cos(ang) * 10.0f, cc.y + std::sin(ang) * 10.0f};
        const Vector2 l{cc.x + std::cos(ang + 2.5f) * 6.0f, cc.y + std::sin(ang + 2.5f) * 6.0f};
        const Vector2 r{cc.x + std::cos(ang - 2.5f) * 6.0f, cc.y + std::sin(ang - 2.5f) * 6.0f};
        DrawTriangle(tip, l, r, pal::WithAlpha(pal::kJadeGlow, sc(255)));
        DrawCircleV(cc, 2.0f, pal::WithAlpha(pal::kBronzeBright, sc(255)));
        DrawTextShadow(
            full,
            bx + 40,
            by + 8,
            13,
            pal::WithAlpha(obj.is_portal_step ? pal::kBronzeBright : pal::kJadeGlow, sc(255)));
    }

    // Freccia sul bordo dello schermo quando la meta e' fuori vista (solo se abilitata)
    if (gd.show_edge_arrow && !on_screen && dist_px > 1.0f) {
        const float mx = sw * 0.5f;
        const float my = (sh + 52.0f) * 0.5f;
        const float ux = std::cos(ang);
        const float uy = std::sin(ang);
        const float lim_x = sw * 0.5f - 56.0f;
        const float lim_y = (sh - 52.0f) * 0.5f - 56.0f;
        const float tx = (std::fabs(ux) > 0.0001f) ? lim_x / std::fabs(ux) : 1.0e9f;
        const float ty = (std::fabs(uy) > 0.0001f) ? lim_y / std::fabs(uy) : 1.0e9f;
        const float t = std::min(tx, ty);
        const Vector2 e{mx + ux * t, my + uy * t};
        const Vector2 a{e.x + ux * 16.0f, e.y + uy * 16.0f};
        const Vector2 b{e.x - ux * 8.0f - uy * 11.0f, e.y - uy * 8.0f + ux * 11.0f};
        const Vector2 c2{e.x - ux * 8.0f + uy * 11.0f, e.y - uy * 8.0f - ux * 11.0f};
        DrawCircleV(e, 18.0f + pulse * 3.0f, pal::WithAlpha(pal::kJade, sc(48)));
        DrawTriangle(a, c2, b, pal::WithAlpha(pal::kBronzeBright, sc(255)));
        DrawTriangleLines(a, c2, b, pal::WithAlpha(pal::kBronzeDark, sc(255)));
        DrawCircleV(e, 5.0f, pal::WithAlpha(pal::kJadeGlow, sc(255)));
        if (gd.show_distance_meters) {
            DrawTextShadow(
                TextFormat("%d m", meters),
                static_cast<int>(e.x) - 14,
                static_cast<int>(e.y) + 20,
                11,
                pal::WithAlpha(pal::kParchmentText, sc(255)));
        }
    } else if (gd.show_world_beacon && on_screen) {
        // Anello pulsante sopra la meta quando e' inquadrata (solo se abilitato)
        DrawCircleLines(
            static_cast<int>(sx),
            static_cast<int>(sy) - 60,
            14.0f + pulse * 4.0f,
            pal::WithAlpha(pal::kJadeGlow, sc(200)));
        DrawTriangle(
            {sx, sy - 40.0f},
            {sx + 8.0f, sy - 54.0f},
            {sx - 8.0f, sy - 54.0f},
            pal::WithAlpha(pal::kBronzeBright, sc(255)));
    }
}

// =============================================================================
// 6 DIAGRAMMI FISICI INTERATTIVI NEL MODAL DI CALIBRAZIONE
// Non mostra il valore target numerico gratis finche' non viene scoperto!
// =============================================================================
void DrawCalibrationDiagram(
    const eco::Machine& machine,
    const eco::WorldContext& world,
    Rectangle diag_r,
    bool target_revealed,
    bool hard_mode) {
    DrawRectangleRec(diag_r, Color{10, 18, 28, 245});
    DrawRectangleLinesEx(diag_r, 1.4f, pal::WithAlpha(hard_mode ? pal::kAmberGlow : pal::kBronze, 200));

    const bool effective_reveal = !hard_mode && target_revealed;
    const float val = world.calibration_modal.slider_value;
    const bool ok_clean = world.calibration_modal.can_confirm_clean;
    const bool ok_risky = world.calibration_modal.can_confirm_risky;
    const Color live_col = hard_mode
                               ? Color{128, 184, 212, 245}
                               : (ok_clean
                                      ? pal::kAccentClean
                                      : (ok_risky ? pal::kAmberGlow : Color{86, 202, 240, 255}));
    const Vector2 c{diag_r.x + diag_r.width * 0.5f, diag_r.y + diag_r.height * 0.42f};

    switch (machine.type) {
        case eco::MachineType::SolarArray: {
            DrawCircleV(c, 50.0f, Color{16, 26, 38, 255});
            DrawCircleLines(static_cast<int>(c.x), static_cast<int>(c.y), 50.0f, pal::WithAlpha(pal::kBronzeBright, 175));
            const float p_rad = eco::deg2rad(val);
            if (effective_reveal) {
                const float s_rad = eco::deg2rad(machine.target_param);
                DrawArrow2D(c, {c.x + std::cos(s_rad) * 42.0f, c.y + std::sin(s_rad) * 42.0f}, 2.4f, pal::kAmberGlow);
            }
            DrawArrow2D(c, {c.x + std::cos(p_rad) * 38.0f, c.y + std::sin(p_rad) * 38.0f}, 3.0f, live_col);
            DrawTextShadow(
                hard_mode
                    ? "Fisica Pura: misura ombra sul campo"
                    : (effective_reveal ? "Oro: Azimut Solare Rilevato" : "Oro: [Sperimenta per svelare]"),
                static_cast<int>(diag_r.x) + 12,
                static_cast<int>(diag_r.y + diag_r.height) - 36,
                11,
                pal::kAmberGlow);
            DrawTextShadow(
                TextFormat("Specchio: %.1f deg | Stab %.0f%%", val, world.calibration_modal.stabilizer_value * 100.0f),
                static_cast<int>(diag_r.x) + 12,
                static_cast<int>(diag_r.y + diag_r.height) - 19,
                11,
                live_col);
            break;
        }
        case eco::MachineType::HydroTurbine: {
            const Rectangle col_r{diag_r.x + 22.0f, diag_r.y + 14.0f, 42.0f, diag_r.height - 34.0f};
            DrawRectangleRec(col_r, Color{14, 24, 36, 255});
            const float fill = eco::Clamp(val / std::max(1.0f, machine.max_param), 0.03f, 1.0f);
            const float wh = col_r.height * fill;
            DrawRectangleGradientV(
                static_cast<int>(col_r.x + 2),
                static_cast<int>(col_r.y + col_r.height - wh),
                static_cast<int>(col_r.width - 4),
                static_cast<int>(wh),
                Color{72, 212, 248, 235},
                Color{24, 118, 178, 245});
            const bool show_hydro_target =
                !hard_mode && (effective_reveal || world.calibration_modal.piezometric_relic_active);
            if (show_hydro_target) {
                const float opt_y = col_r.y + col_r.height * (1.0f - eco::Clamp(machine.target_param / std::max(1.0f, machine.max_param), 0.0f, 1.0f));
                DrawLineEx({col_r.x - 6.0f, opt_y}, {col_r.x + col_r.width + 6.0f, opt_y}, 2.2f, pal::kAccentClean);
            }
            DrawRectangleLinesEx(col_r, 1.6f, pal::kBronzeBright);

            const float p_kpa = (eco::kWaterDensity * eco::kGravityWater * val) / 1000.0f;
            const float opt_kpa = (eco::kWaterDensity * eco::kGravityWater * machine.target_param) / 1000.0f;
            DrawTextShadow("STEVINO LIVE", static_cast<int>(diag_r.x) + 78, static_cast<int>(diag_r.y) + 18, 11, pal::kBronzeBright);
            DrawTextShadow(TextFormat("h = %.1f m", val), static_cast<int>(diag_r.x) + 78, static_cast<int>(diag_r.y) + 34, 13, pal::kParchmentText);
            DrawTextShadow(TextFormat("P = %.1f kPa", p_kpa), static_cast<int>(diag_r.x) + 78, static_cast<int>(diag_r.y) + 52, 15, live_col);
            if (show_hydro_target) {
                DrawTextShadow("BANDA ARMONICA", static_cast<int>(diag_r.x) + 78, static_cast<int>(diag_r.y) + 84, 11, pal::kAccentClean);
                DrawTextShadow(TextFormat("%.1f kPa", opt_kpa), static_cast<int>(diag_r.x) + 78, static_cast<int>(diag_r.y) + 100, 14, pal::kAccentClean);
            } else if (hard_mode) {
                DrawTextShadow("Fisica Pura:", static_cast<int>(diag_r.x) + 78, static_cast<int>(diag_r.y) + 88, 11, pal::kAmberGlow);
                DrawTextShadow("calcola h = P/(rho*g)", static_cast<int>(diag_r.x) + 78, static_cast<int>(diag_r.y) + 104, 11, pal::kAmberGlow);
            } else {
                DrawTextShadow("Usa [T] o Stele II.2", static_cast<int>(diag_r.x) + 78, static_cast<int>(diag_r.y) + 88, 11, pal::kAmberGlow);
                DrawTextShadow("per quota d'equilibrio", static_cast<int>(diag_r.x) + 78, static_cast<int>(diag_r.y) + 104, 11, pal::kAmberGlow);
            }
            break;
        }
        case eco::MachineType::PendulumRegulator: {
            const Vector2 pivot{diag_r.x + diag_r.width * 0.5f, diag_r.y + 18.0f};
            const float t_live = std::max(0.45f, eco::ComputePendulumPeriod(val));
            const float t_opt = std::max(0.45f, eco::ComputePendulumPeriod(machine.target_param));
            const float norm_l = eco::Clamp((val - machine.min_param) / std::max(0.1f, machine.max_param - machine.min_param), 0.0f, 1.0f);
            const float len_px = eco::Lerp(34.0f, 84.0f, norm_l);

            if (effective_reveal) {
                const float opt_ang = std::sin(world.sim_time * (2.0f * eco::kPi / t_opt)) * 0.48f;
                const float opt_len = eco::Lerp(34.0f, 84.0f, eco::Clamp((machine.target_param - machine.min_param) / std::max(0.1f, machine.max_param - machine.min_param), 0.0f, 1.0f));
                const Vector2 opt_bob{pivot.x + std::sin(opt_ang) * opt_len, pivot.y + std::cos(opt_ang) * opt_len};
                DrawLineEx(pivot, opt_bob, 1.6f, pal::WithAlpha(pal::kAmberGlow, 120));
                DrawCircleLines(static_cast<int>(opt_bob.x), static_cast<int>(opt_bob.y), 7.5f, pal::WithAlpha(pal::kAmberGlow, 170));
            }

            const float cur_ang = std::sin(world.sim_time * (2.0f * eco::kPi / t_live)) * 0.48f;
            const Vector2 cur_bob{pivot.x + std::sin(cur_ang) * len_px, pivot.y + std::cos(cur_ang) * len_px};
            DrawLineEx(pivot, cur_bob, 2.8f, live_col);
            DrawCircleV(pivot, 4.5f, pal::kBronzeBright);
            DrawCircleV(cur_bob, 9.0f, live_col);
            DrawCircleV(cur_bob, 3.6f, RAYWHITE);

            DrawTextShadow(TextFormat("T = %.2f s", t_live), static_cast<int>(diag_r.x) + 12, static_cast<int>(diag_r.y + diag_r.height) - 36, 12, live_col);
            DrawTextShadow(
                hard_mode
                    ? "Fisica Pura: calcola L = g*(T/2pi)^2"
                    : (effective_reveal ? TextFormat("T0 = %.2f s", t_opt) : "Premi [T] per misurare T0"),
                static_cast<int>(diag_r.x) + 12,
                static_cast<int>(diag_r.y + diag_r.height) - 19,
                11,
                pal::kAmberGlow);
            break;
        }
        case eco::MachineType::HarmonicResonator: {
            const float gx0 = diag_r.x + 16.0f;
            const float gx1 = diag_r.x + diag_r.width - 16.0f;
            const float gy_bot = diag_r.y + diag_r.height - 42.0f;
            const float gy_top = diag_r.y + 18.0f;
            const float gh = gy_bot - gy_top;

            if (hard_mode) {
                // In Fisica Pura: oscilloscopio neutro della sola frequenza impostata (senza curva target!)
                const float mid_y = (gy_top + gy_bot) * 0.5f;
                const float amp = gh * 0.36f;
                DrawLineEx({gx0, mid_y}, {gx1, mid_y}, 1.0f, pal::WithAlpha(pal::kBronzeBright, 120));
                const float norm_f = eco::Clamp((val - machine.min_param) / std::max(1.0f, machine.max_param - machine.min_param), 0.0f, 1.0f);
                const float cycles = eco::Lerp(1.5f, 7.5f, norm_f);
                constexpr int kWaveSamples = 56;
                Vector2 prev{};
                for (int i = 0; i <= kWaveSamples; ++i) {
                    const float u = static_cast<float>(i) / static_cast<float>(kWaveSamples);
                    const float x = eco::Lerp(gx0, gx1, u);
                    const float y = mid_y - std::sin(u * cycles * 2.0f * eco::kPi + world.sim_time * 4.2f) * amp;
                    if (i > 0) {
                        DrawLineEx(prev, {x, y}, 2.2f, live_col);
                    }
                    prev = {x, y};
                }
                DrawTextShadow(TextFormat("f = %.1f Hz", val), static_cast<int>(diag_r.x) + 12, static_cast<int>(diag_r.y + diag_r.height) - 34, 12, live_col);
                DrawTextShadow("Oscilloscopio neutro (Q=3) - Fisica Pura", static_cast<int>(diag_r.x) + 12, static_cast<int>(diag_r.y + diag_r.height) - 18, 11, pal::kAmberGlow);
            } else {
                DrawLineEx({gx0, gy_bot}, {gx1, gy_bot}, 1.4f, pal::WithAlpha(pal::kBronzeBright, 150));
                const float y_thresh = gy_bot - gh * machine.Threshold();
                DrawLineEx({gx0, y_thresh}, {gx1, y_thresh}, 1.1f, pal::WithAlpha(pal::kAccentClean, 110));

                constexpr int kSamples = 48;
                Vector2 prev{};
                for (int i = 0; i <= kSamples; ++i) {
                    const float u = static_cast<float>(i) / static_cast<float>(kSamples);
                    const float f = eco::Lerp(machine.min_param, machine.max_param, u);
                    const float r = machine.EvaluateEfficiency(f);
                    const Vector2 pt{eco::Lerp(gx0, gx1, u), gy_bot - r * gh};
                    if (i > 0) {
                        DrawLineEx(prev, pt, 2.2f, pal::kJade);
                    }
                    prev = pt;
                }
                const float cur_u = eco::Clamp((val - machine.min_param) / std::max(1.0f, machine.max_param - machine.min_param), 0.0f, 1.0f);
                const float cur_r = machine.EvaluateEfficiency(val);
                const Vector2 cur_pt{eco::Lerp(gx0, gx1, cur_u), gy_bot - cur_r * gh};
                DrawLineEx({cur_pt.x, gy_bot}, cur_pt, 1.5f, pal::WithAlpha(live_col, 165));
                DrawCircleV(cur_pt, 5.5f, live_col);
                DrawCircleV(cur_pt, 2.4f, RAYWHITE);

                DrawTextShadow(TextFormat("f = %.1f Hz", val), static_cast<int>(diag_r.x) + 12, static_cast<int>(diag_r.y + diag_r.height) - 34, 12, live_col);
                DrawTextShadow("Risonanza Q=3", static_cast<int>(diag_r.x) + 12, static_cast<int>(diag_r.y + diag_r.height) - 18, 11, pal::kBronzeBright);
            }
            break;
        }
        case eco::MachineType::ThermalExchanger: {
            const float eta_c = eco::ComputeCarnotEta(val, eco::kDefaultCarnotColdTempK) * 100.0f;
            const Rectangle hot_r{diag_r.x + 16.0f, diag_r.y + 14.0f, diag_r.width - 32.0f, 30.0f};
            const Rectangle cold_r{diag_r.x + 16.0f, diag_r.y + 88.0f, diag_r.width - 32.0f, 28.0f};
            DrawRectangleRec(hot_r, Color{156, 68, 34, 235});
            DrawRectangleLinesEx(hot_r, 1.6f, pal::kAmberGlow);
            DrawTextShadow(TextFormat("T_calda = %.0f K", val), static_cast<int>(hot_r.x) + 12, static_cast<int>(hot_r.y) + 7, 12, RAYWHITE);

            DrawRectangleRec(cold_r, Color{26, 86, 132, 235});
            DrawRectangleLinesEx(cold_r, 1.6f, Color{118, 218, 250, 240});
            DrawTextShadow("T_fredda = 300 K", static_cast<int>(cold_r.x) + 12, static_cast<int>(cold_r.y) + 6, 12, RAYWHITE);

            const float mid_x = diag_r.x + diag_r.width * 0.5f;
            DrawArrow2D({mid_x, hot_r.y + hot_r.height + 2.0f}, {mid_x, cold_r.y - 2.0f}, 2.4f, live_col);
            DrawCircleV({mid_x, diag_r.y + 66.0f}, 12.0f, Color{20, 32, 44, 245});
            DrawCircleLines(static_cast<int>(mid_x), static_cast<int>(diag_r.y + 66.0f), 12.0f, live_col);
            DrawTextShadow("W", static_cast<int>(mid_x) - 5, static_cast<int>(diag_r.y) + 60, 12, live_col);

            DrawTextShadow(TextFormat("Carnot eta = %.1f%%", eta_c), static_cast<int>(diag_r.x) + 12, static_cast<int>(diag_r.y + diag_r.height) - 34, 12, live_col);
            DrawTextShadow(
                hard_mode
                    ? "Fisica Pura: calcola T_calda da eta_C"
                    : (effective_reveal ? "Equilibrio armonico: 600 K" : "Sperimenta [T] per equilibrio"),
                static_cast<int>(diag_r.x) + 12,
                static_cast<int>(diag_r.y + diag_r.height) - 18,
                11,
                hard_mode ? pal::kAmberGlow : pal::kAccentClean);
            break;
        }
        case eco::MachineType::CentralAstrolabe:
        case eco::MachineType::Count: {
            const float gx0 = diag_r.x + 14.0f;
            const float gx1 = diag_r.x + diag_r.width - 14.0f;
            const float mid_y = diag_r.y + 66.0f;
            const float amp = 21.0f;

            DrawLineEx({gx0, mid_y}, {gx1, mid_y}, 1.0f, pal::WithAlpha(pal::kBronze, 120));
            constexpr int kSteps = 44;
            if (hard_mode) {
                // In Fisica Pura: solo l'onda della fase impostata (nessun riferimento target!)
                const float phi_rad = eco::deg2rad(val);
                Vector2 prev_cur{};
                for (int i = 0; i <= kSteps; ++i) {
                    const float u = static_cast<float>(i) / static_cast<float>(kSteps);
                    const float x = eco::Lerp(gx0, gx1, u);
                    const float theta = u * 4.0f * eco::kPi + world.sim_time * 3.0f;
                    const float y_cur = mid_y - std::sin(theta + phi_rad) * (amp * 0.9f);
                    if (i > 0) {
                        DrawLineEx(prev_cur, {x, y_cur}, 2.2f, live_col);
                    }
                    prev_cur = {x, y_cur};
                }
                DrawTextShadow(TextFormat("Fase impostata: %.1f deg", val), static_cast<int>(diag_r.x) + 12, static_cast<int>(diag_r.y + diag_r.height) - 34, 11, live_col);
                DrawTextShadow("Fisica Pura: verifica con [T]", static_cast<int>(diag_r.x) + 12, static_cast<int>(diag_r.y + diag_r.height) - 18, 11, pal::kAmberGlow);
            } else {
                const float dphi = eco::deg2rad(val - machine.target_param);
                Vector2 prev_ref{};
                Vector2 prev_cur{};
                Vector2 prev_sum{};
                for (int i = 0; i <= kSteps; ++i) {
                    const float u = static_cast<float>(i) / static_cast<float>(kSteps);
                    const float x = eco::Lerp(gx0, gx1, u);
                    const float theta = u * 4.0f * eco::kPi + world.sim_time * 3.0f;
                    const float y_ref = mid_y - std::sin(theta) * (amp * 0.65f);
                    const float y_cur = mid_y - std::sin(theta + dphi) * (amp * 0.65f);
                    const float y_sum = mid_y - (std::sin(theta) + std::sin(theta + dphi)) * (amp * 0.55f);
                    if (i > 0) {
                        DrawLineEx(prev_ref, {x, y_ref}, 1.5f, pal::WithAlpha(pal::kAmberGlow, 175));
                        DrawLineEx(prev_cur, {x, y_cur}, 1.5f, pal::WithAlpha(Color{92, 224, 248, 255}, 175));
                        DrawLineEx(prev_sum, {x, y_sum}, 2.4f, live_col);
                    }
                    prev_ref = {x, y_ref};
                    prev_cur = {x, y_cur};
                    prev_sum = {x, y_sum};
                }
                DrawTextShadow("Oro/Ciano: Onde di Fase", static_cast<int>(diag_r.x) + 12, static_cast<int>(diag_r.y + diag_r.height) - 34, 11, pal::kAmberGlow);
                DrawTextShadow("Giada: Interferenza", static_cast<int>(diag_r.x) + 12, static_cast<int>(diag_r.y + diag_r.height) - 18, 11, live_col);
            }
            break;
        }
    }
}

float g_hard_reject_timer = 0.0f;
bool g_cal_modal_prev_open = false;
int g_cal_focus_row = 1;  // 0: Ipotesi, 1: Slider 1, 2: Slider 2, 3: Sperimenta, 4: Schede Soluzione
int g_cal_focus_hyp = 0;  // 0..2
int g_cal_focus_card = 0; // 0: Pulita, 1: Critica, 2: Pece

void DrawModalFocusRing(Rectangle r, float sim_time) {
    const float pulse = 0.55f + 0.45f * std::sin(sim_time * 6.0f);
    const Rectangle outer{r.x - 3.0f, r.y - 3.0f, r.width + 6.0f, r.height + 6.0f};
    DrawRectangleLinesEx(
        outer,
        2.4f,
        pal::WithAlpha(pal::kPurePhysicsGold, static_cast<unsigned char>(170.0f + 85.0f * pulse)));
}

void DrawStatusPill(int right_x, int y, const char* label, Color accent, bool active) {
    if (label == nullptr || label[0] == '\0') {
        return;
    }
    const int tw = MeasureUiText(label, 13);
    const int pw = tw + 14;
    const Rectangle r{static_cast<float>(right_x - pw), static_cast<float>(y), static_cast<float>(pw), 20.0f};
    DrawRectangleRec(r, active ? pal::WithAlpha(accent, 48) : Color{20, 28, 38, 220});
    DrawRectangleLinesEx(r, 1.2f, active ? accent : pal::WithAlpha(accent, 145));
    DrawTextShadow(label, static_cast<int>(r.x) + 7, static_cast<int>(r.y) + 3, 13, active ? RAYWHITE : accent);
}

// Icone vettoriali leggere (zero allocazioni) per le 3 metriche delle schede soluzione
// kind: 0 = Energia (fulmine), 1 = Ecosistema (foglia), 2 = NPC (sagoma)
void DrawSolutionMetricIcon(int kind, Vector2 c, float r, Color col) {
    if (kind == 0) {
        // Fulmine energia
        DrawLineEx({c.x + r * 0.25f, c.y - r}, {c.x - r * 0.35f, c.y + r * 0.05f}, 2.2f, col);
        DrawLineEx({c.x - r * 0.35f, c.y + r * 0.05f}, {c.x + r * 0.25f, c.y + r * 0.05f}, 2.0f, col);
        DrawLineEx({c.x + r * 0.25f, c.y + r * 0.05f}, {c.x - r * 0.20f, c.y + r}, 2.2f, col);
    } else if (kind == 1) {
        // Foglia / germoglio ecosistema
        DrawPoly(c, 4, r * 0.92f, 45.0f, pal::WithAlpha(col, 155));
        DrawPolyLinesEx(c, 4, r * 0.92f, 45.0f, 1.5f, col);
        DrawLineEx({c.x - r * 0.55f, c.y + r * 0.55f}, {c.x + r * 0.45f, c.y - r * 0.45f}, 1.5f, RAYWHITE);
    } else {
        // Sagoma NPC / impatto sociale
        DrawCircleV({c.x, c.y - r * 0.42f}, r * 0.38f, col);
        DrawCircleSector({c.x, c.y + r * 0.85f}, r * 0.85f, 200.0f, 340.0f, 10, col);
    }
}

struct BlackboardModalLayout {
    int box_w = 1140;
    int box_h = 644;
    int bx = (eco::kWindowWidth - 1140) / 2;
    int by = (eco::kWindowHeight - 644) / 2;

    [[nodiscard]] Rectangle BtnClose() const noexcept {
        return Rectangle{
            static_cast<float>(bx + box_w - 144),
            static_cast<float>(by + 6),
            128.0f,
            26.0f
        };
    }
};

struct FastTravelModalLayout {
    int box_w = 1120;
    int box_h = 632;
    int bx = (eco::kWindowWidth - 1120) / 2;
    int by = (eco::kWindowHeight - 632) / 2;

    [[nodiscard]] Rectangle BtnClose() const noexcept {
        return Rectangle{
            static_cast<float>(bx + box_w - 144),
            static_cast<float>(by + 6),
            128.0f,
            26.0f
        };
    }

    [[nodiscard]] Rectangle ZoneCardRect(int z) const noexcept {
        constexpr float card_w = 348.0f;
        constexpr float card_h = 216.0f;
        constexpr float gap_x = 18.0f;
        constexpr float gap_y = 16.0f;
        const int col = z % 3;
        const int row = z / 3;
        return Rectangle{
            static_cast<float>(bx + 20) + static_cast<float>(col) * (card_w + gap_x),
            static_cast<float>(by + 162) + static_cast<float>(row) * (card_h + gap_y),
            card_w,
            card_h
        };
    }
};

struct CalibrationModalLayout {
    int box_w = 1120;
    int box_h = 640;
    int bx = (eco::kWindowWidth - 1120) / 2;
    int by = (eco::kWindowHeight - 640) / 2;

    [[nodiscard]] Rectangle BtnCancel() const noexcept {
        return Rectangle{
            static_cast<float>(bx + box_w - 142),
            static_cast<float>(by + 6),
            126.0f,
            26.0f
        };
    }

    [[nodiscard]] Rectangle HypothesisRect(int h) const noexcept {
        return Rectangle{
            static_cast<float>(bx + 216 + h * 296),
            static_cast<float>(by + 76),
            284.0f,
            26.0f
        };
    }

    [[nodiscard]] Rectangle SliderRect() const noexcept {
        return Rectangle{
            static_cast<float>(bx + 36),
            static_cast<float>(by + 156),
            660.0f,
            20.0f
        };
    }

    [[nodiscard]] Rectangle SliderHitRect() const noexcept {
        const Rectangle r = SliderRect();
        return Rectangle{r.x - 8.0f, r.y - 6.0f, r.width + 16.0f, r.height + 12.0f};
    }

    [[nodiscard]] Rectangle StabRect() const noexcept {
        return Rectangle{
            static_cast<float>(bx + 36),
            static_cast<float>(by + 204),
            660.0f,
            20.0f
        };
    }

    [[nodiscard]] Rectangle StabHitRect() const noexcept {
        const Rectangle r = StabRect();
        return Rectangle{r.x - 8.0f, r.y - 6.0f, r.width + 16.0f, r.height + 12.0f};
    }

    [[nodiscard]] Rectangle StabWheelZone() const noexcept {
        const Rectangle r = StabRect();
        return Rectangle{r.x - 10.0f, r.y - 22.0f, r.width + 20.0f, r.height + 28.0f};
    }

    [[nodiscard]] Rectangle BtnTrial() const noexcept {
        return Rectangle{
            static_cast<float>(bx + 36),
            static_cast<float>(by + 310),
            274.0f,
            52.0f
        };
    }

    [[nodiscard]] Rectangle CardClean() const noexcept {
        return Rectangle{static_cast<float>(bx + 24), static_cast<float>(by + 416), 346.0f, 210.0f};
    }

    [[nodiscard]] Rectangle CardRisky() const noexcept {
        return Rectangle{static_cast<float>(bx + 24) + 346.0f + 17.0f, static_cast<float>(by + 416), 346.0f, 210.0f};
    }

    [[nodiscard]] Rectangle CardDirty() const noexcept {
        return Rectangle{static_cast<float>(bx + 24) + (346.0f + 17.0f) * 2.0f, static_cast<float>(by + 416), 346.0f, 210.0f};
    }
};

// =============================================================================
// OVERLAY 1 DEL RIFUGIO DI ELENA: LAVAGNA DELLE SEI LEGGI FISICHE
// =============================================================================
void DrawWorkshopBlackboardModal(const eco::WorldContext& world, bool allow_mouse_hover) {
    if (!world.workshop_blackboard_open) {
        return;
    }

    const BlackboardModalLayout layout{};
    DrawRectangle(0, 0, eco::kWindowWidth, eco::kWindowHeight, Color{5, 10, 16, 218});
    const int box_w = layout.box_w;
    const int box_h = layout.box_h;
    const int bx = layout.bx;
    const int by = layout.by;

    const bool mastery = world.IsPurePhysicsMasteryEarned();
    const int hard_count = world.HardModeMonumentsCount();
    const char* title = TextFormat(
        "LAVAGNA DELLE SEI LEGGI FISICHE - LOGGIA DELL'ALBA  |  Monumenti: %d/6  |  Fisica Pura: %d/6%s",
        world.ActivatedMonumentsCount(),
        hard_count,
        mastery ? " [MAESTRO DELLA FISICA PURA]" : (world.hard_physics_mode ? " [MODALITA' FISICA PURA ATTIVA]" : ""));
    DrawPanelWithHeader(
        Rectangle{static_cast<float>(bx), static_cast<float>(by), static_cast<float>(box_w), static_cast<float>(box_h)},
        38,
        title,
        mastery ? pal::kPurePhysicsGold : pal::kChalkboardFrame);

    // Medaglione Fisica Pura nell'header
    DrawPurePhysicsBadge(
        {static_cast<float>(bx + box_w - 170), static_cast<float>(by + 20)},
        11.0f,
        mastery,
        world.sim_time);

    const Vector2 mouse = GetMousePosition();
    const ControllerPrompts prompts = GetActiveControllerPrompts();

    const Rectangle btn_close = layout.BtnClose();
    const bool hover_close = allow_mouse_hover && CheckCollisionPointRec(mouse, btn_close);
    DrawRectangleRec(btn_close, hover_close ? Color{62, 82, 104, 255} : Color{32, 44, 58, 245});
    DrawRectangleLinesEx(btn_close, 1.3f, hover_close ? pal::kAmberGlow : pal::kBronze);
    DrawModalFocusRing(btn_close, world.sim_time);
    DrawTextShadow(
        prompts.controller_active ? TextFormat("%s Chiudi", prompts.cancel) : "[ESC / E] Chiudi",
        static_cast<int>(btn_close.x) + 10,
        static_cast<int>(btn_close.y) + 5,
        13,
        pal::kParchmentText);

    // Fascia Costanti Fondamentali di Meridia
    const Rectangle const_bar{
        static_cast<float>(bx + 20),
        static_cast<float>(by + 46),
        static_cast<float>(box_w - 40),
        34.0f
    };
    DrawRectangleRec(const_bar, pal::kChalkboardSlate);
    DrawRectangleLinesEx(const_bar, 1.4f, pal::kChalkboardFrame);
    DrawTextShadow(
        "COSTANTI:   rho = 1000 kg/m^3   |   g = 9.81 m/s^2   |   Q = 3.0   |   T_C = 300 K   |   Stab. Armonico ~ 70%",
        bx + 34,
        by + 55,
        13,
        pal::kChalkAmber);

    // Griglia 3x2 dei 6 Quadranti delle Leggi Fisiche
    const float card_w = 356.0f;
    const float card_h = 264.0f;
    const float gap_x = 16.0f;
    const float gap_y = 14.0f;

    static constexpr const char* kMachineLocNames[6] = {
        "Terrazze dell'Alba",
        "Cisterne Ipogee",
        "Torre del Pendolo",
        "Giardini Sospesi",
        "Camera Geotermica",
        "Santuario dell'Armonia"
    };

    for (int i = 0; i < 6; ++i) {
        const auto mtype = static_cast<eco::MachineType>(i);
        const eco::Machine& m = world.GetMachine(mtype);
        const int col = i % 3;
        const int row = i / 3;
        const float cx = static_cast<float>(bx + 20) + static_cast<float>(col) * (card_w + gap_x);
        const float cy = static_cast<float>(by + 90) + static_cast<float>(row) * (card_h + gap_y);
        const Rectangle cr{cx, cy, card_w, card_h};

        Color accent = pal::kChalkCyan;
        const char* state_lbl = "INATTIVO";
        bool active_badge = false;
        if (m.state == eco::MachineState::CleanActive) {
            accent = pal::kChalkEmerald;
            state_lbl = "ARMONIA";
            active_badge = true;
        } else if (m.approach == eco::CalibrationApproach::RiskyEfficient) {
            accent = pal::kChalkAmber;
            state_lbl = "CRITICO";
            active_badge = true;
        } else if (m.state == eco::MachineState::BypassedDirty) {
            accent = pal::kAccentDirty;
            state_lbl = "PECE";
            active_badge = true;
        }

        DrawRectangleRec(cr, pal::kChalkboardSlate);
        DrawRectangleRec(Rectangle{cr.x, cr.y, cr.width, 32.0f}, pal::WithAlpha(accent, 42));
        DrawRectangleLinesEx(cr, 1.8f, m.calibrated_in_hard_mode ? pal::kPurePhysicsGold : accent);

        const int tx = static_cast<int>(cr.x) + 12;
        const int max_tw = static_cast<int>(cr.width) - 24;

        DrawTextShadow(
            FitModalTextFast(TextFormat("%d. %s", i + 1, eco::MachineName(mtype)), max_tw - 96, 15),
            tx,
            static_cast<int>(cr.y) + 7,
            15,
            accent);

        DrawStatusPill(
            static_cast<int>(cr.x + cr.width) - (m.calibrated_in_hard_mode ? 28 : 8),
            static_cast<int>(cr.y) + 6,
            state_lbl,
            accent,
            active_badge);
        if (m.calibrated_in_hard_mode) {
            DrawPurePhysicsBadge(
                {cr.x + cr.width - 15.0f, cr.y + 16.0f},
                7.5f,
                true,
                world.sim_time);
        }

        // Box Formula in Gesso
        const Rectangle form_r{cr.x + 10.0f, cr.y + 40.0f, cr.width - 20.0f, 52.0f};
        DrawRectangleRec(form_r, Color{14, 20, 26, 235});
        DrawRectangleLinesEx(form_r, 1.1f, pal::WithAlpha(pal::kChalkWhite, 120));
        DrawTextShadow(
            FitModalTextFast(
                TextFormat("%s  •  %s", eco::MachineLawName(mtype), kMachineLocNames[i]),
                max_tw - 12,
                13),
            tx + 6,
            static_cast<int>(form_r.y) + 6,
            13,
            pal::kChalkAmber);
        DrawTextShadow(
            FitModalTextFast(eco::MachineFormulaLabel(mtype), max_tw - 12, 15),
            tx + 6,
            static_cast<int>(form_r.y) + 27,
            15,
            pal::kChalkWhite);

        // Rilievi Empirici sul Campo (zero allocazioni heap per-frame)
        int total_nodes = 0;
        int inspected_cnt = 0;
        world.ForEachEmpiricalNodeForMachine(mtype, [&](const eco::ObservationNode& n) {
            ++total_nodes;
            if (n.inspected) {
                ++inspected_cnt;
            }
        });

        DrawTextShadow(
            TextFormat("Rilievi sul campo: %d/%d", inspected_cnt, total_nodes),
            tx,
            static_cast<int>(cr.y) + 102,
            13,
            inspected_cnt > 0 ? pal::kChalkEmerald : pal::kChalkAmber);

        const char* raw_summary = eco::WorldContext::MachineEmpiricalRawDataSummary(mtype);
        DrawTextShadow(
            FitModalTextFast(raw_summary, max_tw, 13),
            tx,
            static_cast<int>(cr.y) + 124,
            13,
            pal::kChalkWhite);

        DrawDivider(tx, static_cast<int>(cr.y) + 152, max_tw, pal::WithAlpha(pal::kChalkboardFrame, 165));

        DrawTextShadow("Calcolo manuale:", tx, static_cast<int>(cr.y) + 162, 13, pal::kChalkCyan);
        DrawTextShadow(
            FitModalTextFast(eco::WorldContext::MachineEmpiricalDerivationHint(mtype), max_tw, 13),
            tx,
            static_cast<int>(cr.y) + 183,
            13,
            pal::kChalkAmber);

        // Stato attuale del parametro sul monumento (nessuno spoiler del target se Broken!)
        const Rectangle stat_r{cr.x + 10.0f, cr.y + card_h - 44.0f, cr.width - 20.0f, 34.0f};
        DrawRectangleRec(stat_r, Color{12, 18, 24, 230});
        DrawRectangleLinesEx(stat_r, 1.0f, pal::WithAlpha(accent, 150));
        if (m.state != eco::MachineState::Broken) {
            DrawTextShadow(
                FitModalTextFast(
                    TextFormat(
                        "Attivo: %.2f %s  |  Stab %.0f%%  |  Rend %.0f%%",
                        m.current_param,
                        eco::MachineUnit(mtype),
                        m.stabilizer_value * 100.0f,
                        m.LiveEfficiency() * 100.0f),
                    max_tw - 12,
                    13),
                tx + 6,
                static_cast<int>(stat_r.y) + 9,
                13,
                m.calibrated_in_hard_mode ? pal::kPurePhysicsGold : accent);
        } else {
            DrawTextShadow(
                FitModalTextFast(
                    TextFormat("Banco attuale: %.2f %s  (da calibrare)", m.current_param, eco::MachineUnit(mtype)),
                    max_tw - 12,
                    13),
                tx + 6,
                static_cast<int>(stat_r.y) + 9,
                13,
                Color{188, 202, 216, 235});
        }
    }
}

// =============================================================================
// OVERLAY 2 DEL RIFUGIO DI ELENA: TAVOLO GEODETICO DEI VIAGGI RAPIDI
// =============================================================================
void DrawWorkshopFastTravelModal(const eco::WorldContext& world, bool allow_mouse_hover) {
    if (!world.workshop_fast_travel_open) {
        return;
    }

    const FastTravelModalLayout layout{};
    DrawRectangle(0, 0, eco::kWindowWidth, eco::kWindowHeight, Color{5, 10, 16, 218});
    const int box_w = layout.box_w;
    const int box_h = layout.box_h;
    const int bx = layout.bx;
    const int by = layout.by;

    const char* title = TextFormat(
        "TAVOLO GEODETICO - CONDOTTI DI SPEDIZIONE (VIAGGIO RAPIDO)  |  Distretti Rilevati: %d/6",
        world.VisitedZonesCount());
    DrawPanelWithHeader(
        Rectangle{static_cast<float>(bx), static_cast<float>(by), static_cast<float>(box_w), static_cast<float>(box_h)},
        38,
        title,
        pal::kGeodesicGridCyan);

    const Vector2 mouse = GetMousePosition();
    const ControllerPrompts prompts = GetActiveControllerPrompts();

    const Rectangle btn_close = layout.BtnClose();
    const bool hover_close = allow_mouse_hover && CheckCollisionPointRec(mouse, btn_close);
    DrawRectangleRec(btn_close, hover_close ? Color{62, 82, 104, 255} : Color{32, 44, 58, 245});
    DrawRectangleLinesEx(btn_close, 1.3f, hover_close ? pal::kAmberGlow : pal::kBronze);
    DrawTextShadow(
        prompts.controller_active ? TextFormat("%s Chiudi", prompts.cancel) : "[ESC / E] Chiudi",
        static_cast<int>(btn_close.x) + 10,
        static_cast<int>(btn_close.y) + 5,
        13,
        pal::kParchmentText);

    // Mappa Costellazione Geodetica Orizzontale in alto (by + 48 .. by + 150)
    const Rectangle map_bar{
        static_cast<float>(bx + 20),
        static_cast<float>(by + 48),
        static_cast<float>(box_w - 40),
        102.0f
    };
    DrawRectangleRec(map_bar, Color{10, 18, 28, 244});
    DrawRectangleLinesEx(map_bar, 1.4f, pal::WithAlpha(pal::kGeodesicGridCyan, 195));

    DrawTextShadow(
        "RETE GEODETICA  —  Scegli un distretto [Frecce / D-Pad / 1-6 / Click] e premi [INVIO] per viaggiare:",
        bx + 34,
        by + 56,
        13,
        pal::kGeodesicGridCyan);

    const float node_y = static_cast<float>(by + 108);
    const float node_x0 = static_cast<float>(bx + 104);
    const float node_step = 182.0f;
    for (int z = 0; z < 6; ++z) {
        const auto zid = static_cast<eco::ZoneId>(z);
        const float nx = node_x0 + static_cast<float>(z) * node_step;
        if (z < 5) {
            const bool next_ok = world.CanFastTravelTo(static_cast<eco::ZoneId>(z + 1));
            DrawLineEx(
                {nx + 16.0f, node_y},
                {nx + node_step - 16.0f, node_y},
                2.4f,
                next_ok ? pal::WithAlpha(pal::kGeodesicGridCyan, 205) : Color{56, 68, 82, 130});
        }
        const bool can_travel = world.CanFastTravelTo(zid);
        const bool is_sel = (world.workshop_selected_zone_index == z);
        const Color zcol = can_travel ? pal::ZoneAccentColor(zid) : Color{92, 104, 118, 175};
        if (is_sel) {
            const float pulse = 0.5f + 0.5f * std::sin(world.sim_time * 4.5f);
            DrawCircleLines(static_cast<int>(nx), static_cast<int>(node_y), 19.0f + pulse * 3.0f, pal::kPurePhysicsGold);
        }
        DrawCircleV({nx, node_y}, 13.0f, can_travel ? Color{16, 28, 42, 250} : Color{12, 18, 26, 230});
        DrawCircleLines(static_cast<int>(nx), static_cast<int>(node_y), 13.0f, zcol);
        DrawCircleV({nx, node_y}, can_travel ? 6.5f : 3.0f, zcol);
        const char* z_num = TextFormat("%d", z + 1);
        DrawTextShadow(z_num, static_cast<int>(nx) - 4, static_cast<int>(node_y) - 30, 13, is_sel ? pal::kPurePhysicsGold : zcol);
        const char* short_z = FitModalTextFast(eco::ZoneName(zid), 166, 13);
        const int zw = MeasureUiText(short_z, 13);
        DrawTextShadow(short_z, static_cast<int>(nx) - zw / 2, static_cast<int>(node_y) + 16, 13, can_travel ? pal::kParchmentText : Color{118, 128, 140, 200});
    }

    // Griglia 3x2 delle 6 Schede Distretto (by + 162 .. by + 616)
    static constexpr eco::MachineType kZoneMachine[6] = {
        eco::MachineType::SolarArray,
        eco::MachineType::HydroTurbine,
        eco::MachineType::PendulumRegulator,
        eco::MachineType::HarmonicResonator,
        eco::MachineType::ThermalExchanger,
        eco::MachineType::CentralAstrolabe
    };

    for (int z = 0; z < 6; ++z) {
        const auto zid = static_cast<eco::ZoneId>(z);
        const Rectangle cr = layout.ZoneCardRect(z);

        const bool visited = world.IsZoneVisited(zid);
        const bool can_travel = world.CanFastTravelTo(zid);
        const bool hovered = allow_mouse_hover && CheckCollisionPointRec(mouse, cr);
        const bool selected = (world.workshop_selected_zone_index == z);
        const Color z_accent = can_travel ? pal::ZoneAccentColor(zid) : Color{96, 108, 122, 175};

        const Color card_bg = !can_travel
                                  ? (selected ? Color{18, 24, 34, 238} : Color{10, 15, 22, 224})
                                  : (selected ? Color{22, 44, 60, 250}
                                              : (hovered ? Color{18, 36, 50, 244} : Color{14, 24, 36, 236}));
        DrawRectangleRec(cr, card_bg);
        DrawRectangleRec(
            Rectangle{cr.x, cr.y, cr.width, 34.0f},
            can_travel ? pal::WithAlpha(z_accent, selected ? 84 : 46) : Color{18, 24, 32, 235});
        DrawRectangleLinesEx(
            cr,
            selected ? 2.4f : (hovered ? 1.8f : 1.2f),
            selected ? pal::kPurePhysicsGold : z_accent);
        if (selected) {
            DrawModalFocusRing(cr, world.sim_time);
        }

        const int tx = static_cast<int>(cr.x) + 14;
        const int max_tw = static_cast<int>(cr.width) - 28;

        DrawTextShadow(
            FitModalTextFast(TextFormat("[%d] %s", z + 1, eco::ZoneName(zid)), max_tw - 96, 15),
            tx,
            static_cast<int>(cr.y) + 8,
            15,
            can_travel ? (selected ? RAYWHITE : z_accent) : Color{134, 144, 156, 220});

        const char* status_pill = visited ? "ATTIVO" : (can_travel ? "PRONTO" : "SIGILLATO");
        const Color pill_col = visited ? pal::kJadeGlow : (can_travel ? pal::kGeodesicGridCyan : Color{140, 150, 162, 210});
        DrawStatusPill(static_cast<int>(cr.x + cr.width) - 10, static_cast<int>(cr.y) + 7, status_pill, pill_col, can_travel);

        const eco::ZoneEcoStatus zeco = world.ComputeZoneEcoStatus(zid);
        const eco::Machine& zm = world.GetMachine(kZoneMachine[z]);
        const Color m_col = (zm.state == eco::MachineState::CleanActive)
                                ? pal::kAccentClean
                                : (zm.approach == eco::CalibrationApproach::RiskyEfficient
                                       ? pal::kAmberGlow
                                       : (zm.state == eco::MachineState::BypassedDirty ? pal::kAccentDirty : pal::kChalkCyan));

        DrawTextShadow(
            FitModalTextFast(
                TextFormat(
                    "Monumento: %s (%s)",
                    eco::MachineName(zm.type),
                    eco::CalibrationApproachName(zm.approach)),
                max_tw,
                13),
            tx,
            static_cast<int>(cr.y) + 48,
            13,
            can_travel ? m_col : Color{128, 138, 150, 200});

        DrawTextShadow(
            FitModalTextFast(
                TextFormat("Ecosistema: %.0f%%  —  %s", zeco.local_vitality * 100.0f, eco::EcoHealthBandName(zeco.band)),
                max_tw,
                13),
            tx,
            static_cast<int>(cr.y) + 76,
            13,
            can_travel ? pal::kParchmentText : Color{128, 138, 150, 195});

        DrawTextShadow(
            TextFormat(
                "Reliquie: %d/%d%s",
                world.collectibles.CollectedInZone(zid),
                world.collectibles.TotalInZone(zid),
                zm.calibrated_in_hard_mode ? "   |   Fisica Pura" : ""),
            tx,
            static_cast<int>(cr.y) + 104,
            13,
            zm.calibrated_in_hard_mode ? pal::kPurePhysicsGold : (can_travel ? pal::kBronzeBright : Color{120, 130, 142, 190}));

        if (!can_travel) {
            DrawTextShadow(
                "Completa la zona precedente per aprire il condotto.",
                tx,
                static_cast<int>(cr.y) + 132,
                13,
                Color{154, 146, 132, 210});
        }

        const Rectangle btn_go{cr.x + 12.0f, cr.y + cr.height - 46.0f, cr.width - 24.0f, 34.0f};
        DrawRectangleRec(
            btn_go,
            can_travel
                ? ((selected || hovered) ? pal::WithAlpha(z_accent, 105) : pal::WithAlpha(z_accent, 52))
                : Color{18, 24, 32, 220});
        DrawRectangleLinesEx(btn_go, can_travel ? 1.8f : 1.0f, can_travel ? z_accent : Color{84, 94, 106, 170});

        const char* act_lbl = can_travel
                                  ? (selected ? "[INVIO / Click] VIAGGIA ORA" : "Viaggia in questo Distretto")
                                  : "CONDOTTO SIGILLATO";
        const int aw = MeasureUiText(act_lbl, 13);
        DrawTextShadow(
            act_lbl,
            static_cast<int>(btn_go.x + (btn_go.width - static_cast<float>(aw)) * 0.5f),
            static_cast<int>(btn_go.y) + 9,
            13,
            can_travel ? RAYWHITE : Color{126, 136, 148, 210});
    }
}

} // namespace

// =============================================================================
// INPUT & COMANDI DI STATO PER BANCO DI CALIBRAZIONE E OVERLAY DEL RIFUGIO
// =============================================================================
CalibrationUiUpdateResult UpdateCalibrationAndWorkshopUiInput(
    eco::WorldContext& world,
    float dt,
    bool allow_input,
    bool modal_was_open_before_step) {
    CalibrationUiUpdateResult result{};
    const float safe_dt = (std::isfinite(dt) && dt > 0.0f) ? std::min(dt, 0.25f) : 0.0f;

    if (!world.calibration_modal.is_open) {
        g_hard_reject_timer = 0.0f;
        g_cal_modal_prev_open = false;
    } else {
        if (!g_cal_modal_prev_open) {
            g_cal_modal_prev_open = true;
            g_cal_focus_row = 1; // Focus iniziale: Slider Parametro Principale
            g_cal_focus_hyp = static_cast<int>(world.calibration_modal.selected_hypothesis);
            g_cal_focus_card = 0;
        }
        if (allow_input && g_hard_reject_timer > 0.0f) {
            g_hard_reject_timer = std::max(0.0f, g_hard_reject_timer - safe_dt);
        }
    }

    if (!allow_input) {
        return result;
    }

    const Vector2 mouse = GetMousePosition();
    const bool mouse_clicked = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    const bool mouse_down = IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    const bool any_modal_open =
        world.calibration_modal.is_open ||
        world.workshop_blackboard_open ||
        world.workshop_fast_travel_open;
    const MenuInputState menu_in = any_modal_open ? PollMenuInput(safe_dt) : MenuInputState{};

    // 1. Banco di Calibrazione Multi-Soluzione
    if (world.calibration_modal.is_open) {
        const CalibrationModalLayout layout{};
        const eco::Machine& machine = world.ModalTargetMachine();
        const bool hard_mode = world.hard_physics_mode || world.calibration_modal.hard_physics_mode;

        static constexpr eco::HypothesisKind kHypKinds[3] = {
            eco::HypothesisKind::HarmonicEquilibrium,
            eco::HypothesisKind::CriticalOverdrive,
            eco::HypothesisKind::EmergencyBypass
        };

        // Navigazione a focus verticale (D-Pad / Stick / Frecce Su-Giu / W-S)
        if (menu_in.up_pressed) {
            g_cal_focus_row = (g_cal_focus_row + 4) % 5;
            PlayUiSfx(SfxId::UiClick, 0.28f, 1.06f);
        } else if (menu_in.down_pressed) {
            g_cal_focus_row = (g_cal_focus_row + 1) % 5;
            PlayUiSfx(SfxId::UiClick, 0.28f, 0.96f);
        }

        // Azioni orizzontali sul controllo attualmente a focus
        const bool fine_mod =
            IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT) ||
            world.calibration_modal.precision_relic_active;
        const bool coarse_mod =
            IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);

        if (g_cal_focus_row == 0) {
            // Riga Ipotesi: SX/DX seleziona ipotesi
            if (menu_in.left_pressed) {
                g_cal_focus_hyp = (g_cal_focus_hyp + 2) % 3;
                world.calibration_modal.SelectHypothesis(kHypKinds[g_cal_focus_hyp]);
                world.AdvanceInquiryStageForArea(
                    world.ActiveLocation(), world.current_zone, eco::InquiryStage::Hypothesize);
                PlayUiSfx(SfxId::UiClick, 0.30f, 1.04f);
            } else if (menu_in.right_pressed) {
                g_cal_focus_hyp = (g_cal_focus_hyp + 1) % 3;
                world.calibration_modal.SelectHypothesis(kHypKinds[g_cal_focus_hyp]);
                world.AdvanceInquiryStageForArea(
                    world.ActiveLocation(), world.current_zone, eco::InquiryStage::Hypothesize);
                PlayUiSfx(SfxId::UiClick, 0.30f, 1.08f);
            }
        } else if (g_cal_focus_row == 1) {
            // Riga Slider 1: Parametro Principale
            const float dir_x = (menu_in.right_held ? 1.0f : 0.0f) - (menu_in.left_held ? 1.0f : 0.0f);
            if (std::fabs(dir_x) > 0.01f) {
                const float mult = fine_mod ? 0.28f : (coarse_mod ? 2.4f : 1.0f);
                const float rate = machine.step_param * 45.0f * mult;
                world.calibration_modal.AdjustParameter(dir_x * rate * safe_dt, machine);
                g_hard_reject_timer = 0.0f;
            }
        } else if (g_cal_focus_row == 2) {
            // Riga Slider 2: Stabilizzatore Armonico
            const float dir_x = (menu_in.right_held ? 1.0f : 0.0f) - (menu_in.left_held ? 1.0f : 0.0f);
            if (std::fabs(dir_x) > 0.01f) {
                const float mult = fine_mod ? 0.32f : (coarse_mod ? 2.0f : 1.0f);
                world.calibration_modal.AdjustStabilizer(dir_x * 0.60f * mult * safe_dt, machine);
                g_hard_reject_timer = 0.0f;
            }
        } else if (g_cal_focus_row == 4) {
            // Riga 3 Schede Soluzione: SX/DX seleziona la scheda attiva
            const int card_count = machine.allow_bypass ? 3 : 2;
            g_cal_focus_card = std::clamp(g_cal_focus_card, 0, card_count - 1);
            if (menu_in.left_pressed) {
                g_cal_focus_card = (g_cal_focus_card + card_count - 1) % card_count;
                PlayUiSfx(SfxId::UiClick, 0.28f, 1.0f);
            } else if (menu_in.right_pressed) {
                g_cal_focus_card = (g_cal_focus_card + 1) % card_count;
                PlayUiSfx(SfxId::UiClick, 0.28f, 1.05f);
            }
        }

        // Conferma da tastiera (INVIO) o gamepad (Confirm) sul controllo a focus
        // (esclude KEY_SPACE perche' SPAZIO e' la scorciatoia dedicata a SPERIMENTA)
        const bool focus_confirm =
            modal_was_open_before_step &&
            menu_in.confirm_pressed &&
            !IsKeyPressed(KEY_SPACE);
        if (focus_confirm) {
            if (g_cal_focus_row == 0) {
                world.calibration_modal.SelectHypothesis(kHypKinds[std::clamp(g_cal_focus_hyp, 0, 2)]);
                world.AdvanceInquiryStageForArea(
                    world.ActiveLocation(), world.current_zone, eco::InquiryStage::Hypothesize);
            } else if (g_cal_focus_row == 3) {
                (void)world.ExecuteModalTrial();
                g_hard_reject_timer = 0.0f;
            } else if (g_cal_focus_row == 4) {
                if (g_cal_focus_card == 0) {
                    if (!world.ExecuteModalConfirmClean() && hard_mode) {
                        g_hard_reject_timer = 2.6f;
                        NotifyCalibrationErrorFeedback();
                    }
                } else if (g_cal_focus_card == 1) {
                    if (!world.ExecuteModalConfirmRisky() && hard_mode) {
                        g_hard_reject_timer = 2.6f;
                        NotifyCalibrationErrorFeedback();
                    }
                } else if (g_cal_focus_card == 2 && machine.allow_bypass) {
                    (void)world.ExecuteModalBypass();
                }
            } else {
                // Su Slider 1 / Slider 2, INVIO / Confirm conferma direttamente Armonia Pulita
                if (!world.ExecuteModalConfirmClean() && hard_mode) {
                    g_hard_reject_timer = 2.6f;
                    NotifyCalibrationErrorFeedback();
                }
            }
        }

        // Scorciatoie tastiera dirette Ipotesi [1-3] (sempre attive)
        if (IsKeyPressed(KEY_ONE)) {
            g_cal_focus_hyp = 0;
            world.calibration_modal.SelectHypothesis(eco::HypothesisKind::HarmonicEquilibrium);
            world.AdvanceInquiryStageForArea(
                world.ActiveLocation(), world.current_zone, eco::InquiryStage::Hypothesize);
        } else if (IsKeyPressed(KEY_TWO)) {
            g_cal_focus_hyp = 1;
            world.calibration_modal.SelectHypothesis(eco::HypothesisKind::CriticalOverdrive);
            world.AdvanceInquiryStageForArea(
                world.ActiveLocation(), world.current_zone, eco::InquiryStage::Hypothesize);
        } else if (IsKeyPressed(KEY_THREE)) {
            g_cal_focus_hyp = 2;
            world.calibration_modal.SelectHypothesis(eco::HypothesisKind::EmergencyBypass);
            world.AdvanceInquiryStageForArea(
                world.ActiveLocation(), world.current_zone, eco::InquiryStage::Hypothesize);
        }

        // Selezione Ipotesi via click mouse
        if (mouse_clicked) {
            for (int h = 0; h < 3; ++h) {
                if (CheckCollisionPointRec(mouse, layout.HypothesisRect(h))) {
                    g_cal_focus_row = 0;
                    g_cal_focus_hyp = h;
                    world.calibration_modal.SelectHypothesis(kHypKinds[h]);
                    world.AdvanceInquiryStageForArea(
                        world.ActiveLocation(), world.current_zone, eco::InquiryStage::Hypothesize);
                    break;
                }
            }
        }

        // Controllo fine tramite rotellina del mouse (Standard e Fisica Pura)
        const float wheel = GetMouseWheelMove();
        if (std::fabs(wheel) > 0.01f) {
            if (CheckCollisionPointRec(mouse, layout.StabWheelZone())) {
                g_cal_focus_row = 2;
                const float stab_step = fine_mod ? 0.005f : (coarse_mod ? 0.05f : 0.01f);
                world.calibration_modal.AdjustStabilizer(wheel * stab_step, machine);
            } else {
                g_cal_focus_row = 1;
                const float step_mult = fine_mod ? 0.25f : (coarse_mod ? 5.0f : 1.0f);
                world.calibration_modal.AdjustParameter(wheel * machine.step_param * step_mult, machine);
            }
            g_hard_reject_timer = 0.0f;
        }

        // Drag slider principale e slider stabilizzatore
        const Rectangle slider_rect = layout.SliderRect();
        if (mouse_down && CheckCollisionPointRec(mouse, layout.SliderHitRect())) {
            g_cal_focus_row = 1;
            const float t = eco::Clamp((mouse.x - slider_rect.x) / slider_rect.width, 0.0f, 1.0f);
            world.calibration_modal.SetParameter(eco::Lerp(machine.min_param, machine.max_param, t), machine);
            g_hard_reject_timer = 0.0f;
        }
        const Rectangle stab_rect = layout.StabRect();
        if (mouse_down && CheckCollisionPointRec(mouse, layout.StabHitRect())) {
            g_cal_focus_row = 2;
            const float t = eco::Clamp((mouse.x - stab_rect.x) / stab_rect.width, 0.0f, 1.0f);
            world.calibration_modal.SetStabilizer(t, machine);
            g_hard_reject_timer = 0.0f;
        }

        // Gestione click mouse su Chiudi, Sperimenta e 3 Soluzioni
        if (mouse_clicked) {
            if (CheckCollisionPointRec(mouse, layout.BtnCancel())) {
                world.calibration_modal.Cancel();
            } else if (CheckCollisionPointRec(mouse, layout.BtnTrial())) {
                g_cal_focus_row = 3;
                (void)world.ExecuteModalTrial();
                g_hard_reject_timer = 0.0f;
            } else if (CheckCollisionPointRec(mouse, layout.CardClean())) {
                g_cal_focus_row = 4;
                g_cal_focus_card = 0;
                if (!world.ExecuteModalConfirmClean() && hard_mode) {
                    g_hard_reject_timer = 2.6f;
                    NotifyCalibrationErrorFeedback();
                }
            } else if (CheckCollisionPointRec(mouse, layout.CardRisky())) {
                g_cal_focus_row = 4;
                g_cal_focus_card = 1;
                if (!world.ExecuteModalConfirmRisky() && hard_mode) {
                    g_hard_reject_timer = 2.6f;
                    NotifyCalibrationErrorFeedback();
                }
            } else if (machine.allow_bypass && CheckCollisionPointRec(mouse, layout.CardDirty())) {
                g_cal_focus_row = 4;
                g_cal_focus_card = 2;
                (void)world.ExecuteModalBypass();
            }
        }

        // Feedback visivo anche su scorciatoia [R] fuori banda in Fisica Pura
        if (modal_was_open_before_step && hard_mode && world.calibration_modal.is_open &&
            IsKeyPressed(KEY_R)) {
            g_hard_reject_timer = 2.6f;
            NotifyCalibrationErrorFeedback();
        }
    }

    // 2. Lavagna delle Sei Leggi Fisiche (Rifugio di Elena)
    if (world.workshop_blackboard_open) {
        const BlackboardModalLayout layout{};
        if ((mouse_clicked && CheckCollisionPointRec(mouse, layout.BtnClose())) ||
            menu_in.confirm_pressed || menu_in.cancel_pressed) {
            world.workshop_blackboard_open = false;
            PlayUiSfx(SfxId::UiClick, 0.40f, 0.96f);
        }
    }

    // 3. Tavolo Geodetico dei Viaggi Rapidi (Rifugio di Elena)
    if (world.workshop_fast_travel_open) {
        const FastTravelModalLayout layout{};
        const int n = static_cast<int>(eco::ZoneId::Count);
        int sel = std::clamp(world.workshop_selected_zone_index, 0, n - 1);

        // Navigazione a focus 2D sulla griglia 3x2 (D-Pad / Stick / Frecce / WASD)
        if (menu_in.left_pressed) {
            sel = (sel + n - 1) % n;
            world.workshop_selected_zone_index = sel;
            PlayUiSfx(SfxId::UiClick, 0.28f, 1.0f);
        } else if (menu_in.right_pressed) {
            sel = (sel + 1) % n;
            world.workshop_selected_zone_index = sel;
            PlayUiSfx(SfxId::UiClick, 0.28f, 1.05f);
        } else if (menu_in.up_pressed || menu_in.down_pressed) {
            sel = (sel + 3) % n;
            world.workshop_selected_zone_index = sel;
            PlayUiSfx(SfxId::UiClick, 0.28f, 1.02f);
        }

        if (menu_in.confirm_pressed) {
            const auto zid = static_cast<eco::ZoneId>(sel);
            if (world.CanFastTravelTo(zid) && world.ExecuteWorkshopFastTravel(zid)) {
                result.fast_traveled_to_overworld = true;
                return result;
            }
        }

        static constexpr int kNumKeys[6] = {KEY_ONE, KEY_TWO, KEY_THREE, KEY_FOUR, KEY_FIVE, KEY_SIX};
        for (int z = 0; z < 6; ++z) {
            if (IsKeyPressed(kNumKeys[z])) {
                world.workshop_selected_zone_index = z;
                const auto zid = static_cast<eco::ZoneId>(z);
                if (world.CanFastTravelTo(zid) && world.ExecuteWorkshopFastTravel(zid)) {
                    result.fast_traveled_to_overworld = true;
                    return result;
                }
            }
        }

        for (int z = 0; z < 6; ++z) {
            const Rectangle cr = layout.ZoneCardRect(z);
            if (!CheckCollisionPointRec(mouse, cr)) {
                continue;
            }
            if (mouse_down) {
                world.workshop_selected_zone_index = z;
            }
            if (mouse_clicked) {
                world.workshop_selected_zone_index = z;
                const auto zid = static_cast<eco::ZoneId>(z);
                if (world.CanFastTravelTo(zid) && world.ExecuteWorkshopFastTravel(zid)) {
                    result.fast_traveled_to_overworld = true;
                    return result;
                }
            }
            break;
        }

        if ((mouse_clicked && CheckCollisionPointRec(mouse, layout.BtnClose())) ||
            menu_in.cancel_pressed) {
            world.workshop_fast_travel_open = false;
            PlayUiSfx(SfxId::UiClick, 0.40f, 0.96f);
        }
    }

    return result;
}


// =============================================================================
// HUD SUPERIORE, LENTE EMPIRICA, MINIMAPPA & MODAL DI CALIBRAZIONE
// =============================================================================
void DrawHudAndCalibrationModalScreenSpace(const eco::WorldContext& world, bool allow_mouse_hover) {
    const eco::OverlayVisibility ov = eco::ComputeOverlayVisibility(world.ecosystem);
    const eco::Machine& machine = world.ModalTargetMachine();

    // 1. Barra Superiore (y = 0..52) - stile Conca di Meridia
    DrawRectangleGradientV(0, 0, eco::kWindowWidth, 52, Color{16, 24, 34, 245}, Color{10, 17, 26, 242});
    DrawLine(0, 52, eco::kWindowWidth, 52, pal::kUiBorderBronze);

    Color phase_col = pal::kAmberGlow;
    if (ov.phase == eco::UiPhase::Phase2_Telemetry) {
        phase_col = Color{98, 214, 246, 255};
    } else if (ov.phase == eco::UiPhase::Phase3_EngineOverlay) {
        phase_col = pal::kJadeGlow;
    }

    DrawTextShadow(world.ActiveLocationName(), 16, 7, 15, pal::kParchmentText);
    DrawTextShadow(
        TextFormat(
            "Fase %d: %s%s",
            static_cast<int>(ov.phase),
            eco::UiPhaseName(ov.phase),
            world.hard_physics_mode ? " [FISICA PURA]" : ""),
        16,
        29,
        12,
        world.hard_physics_mode ? pal::kAmberGlow : phase_col);

    // Indicatori Foschia (Pece) & Energia Armonica
    const int smog_x = 304;
    const Color smog_col = world.ecosystem.pollution_level > 35.0f ? pal::kAccentDirty : pal::kAccentClean;
    DrawTextShadow(TextFormat("FOSCHIA: %.0f%%", world.ecosystem.pollution_level), smog_x, 8, 12, smog_col);
    DrawProgressBar(
        Rectangle{static_cast<float>(smog_x), 26.0f, 138.0f, 14.0f},
        world.ecosystem.PollutionRatio(),
        smog_col,
        pal::WithAlpha(pal::kBronze, 200));

    const int en_x = 458;
    DrawTextShadow(TextFormat("ENERGIA: %.0f MW", world.ecosystem.clean_energy), en_x, 8, 12, pal::kAccentClean);
    DrawProgressBar(
        Rectangle{static_cast<float>(en_x), 26.0f, 138.0f, 14.0f},
        eco::Clamp(world.ecosystem.clean_energy / 100.0f, 0.0f, 1.0f),
        pal::kAccentClean,
        pal::WithAlpha(pal::kBronze, 200));

    // Contatore Reliquie, Monumenti & Badge Fisica Pura
    const int rel_x = 612;
    if (world.hard_physics_mode || world.IsPurePhysicsMasteryEarned() || world.HardModeMonumentsCount() > 0) {
        DrawPurePhysicsBadge(
            {static_cast<float>(rel_x + 11), 26.0f},
            10.5f,
            world.IsPurePhysicsMasteryEarned(),
            world.sim_time);
    } else {
        DrawRelicGlyph(1, {static_cast<float>(rel_x + 11), 26.0f}, 9.5f, pal::kBronzeBright, true, world.sim_time);
    }
    DrawTextShadow(
        TextFormat("RELIQUIE %d/%d", world.collectibles.CollectedCount(), world.collectibles.TotalCount()),
        rel_x + 26,
        8,
        12,
        pal::kBronzeBright);
    DrawTextShadow(
        world.hard_physics_mode || world.IsPurePhysicsMasteryEarned()
            ? TextFormat("FISICA PURA %d/6", world.HardModeMonumentsCount())
            : TextFormat("MONUMENTI %d/5", ActivatedCoreMonumentsCount(world)),
        rel_x + 26,
        27,
        11,
        world.IsPurePhysicsMasteryEarned()
            ? pal::kPurePhysicsGold
            : (world.hard_physics_mode ? pal::kAmberGlow : pal::kJadeGlow));

    // Badge comandi compatti a destra (nessuna sovrapposizione; icone controller se attivo)
    int bx_hint = 768;
    auto draw_hint = [&](GamepadAction act, const char* key, const char* lbl, Color col) {
        DrawActionPromptBadge(static_cast<int>(act), key, bx_hint, 17, col);
        bx_hint += MeasureActionPromptBadge(static_cast<int>(act), key) + 5;
        DrawTextShadow(lbl, bx_hint, 19, 12, pal::kParchmentText);
        bx_hint += MeasureUiText(lbl, 12) + 12;
    };
    draw_hint(GamepadAction::Scan, "Q", "Lente", pal::kJadeGlow);
    draw_hint(GamepadAction::Interact, "E", "Azione", pal::kAmberGlow);
    draw_hint(GamepadAction::Journal, "H", "Diario", pal::kUiBorderCyan);
    draw_hint(GamepadAction::Sprint, "SHIFT", "Corri", pal::kBronzeBright);
    draw_hint(GamepadAction::HudPhase, "V", "Vista", pal::kJade);
    draw_hint(GamepadAction::Pause, "ESC", "Menu", LIGHTGRAY);

    // 2. Pannello Lente Empirica & Rilievo Metrico (alto-destra x=846, y=62, w=418)
    if (ov.show_raw_numbers || world.last_scan.active) {
        const float px = static_cast<float>(eco::kWindowWidth - 434);
        const float py = 62.0f;
        const float pw = 418.0f;
        const float ph = ov.show_raw_numbers ? 84.0f : 56.0f;
        DrawPanel(Rectangle{px, py, pw, ph}, pal::kUiBorderCyan);

        const ControllerPrompts hud_prompts = GetActiveControllerPrompts();
        const char* scan_lbl = hud_prompts.controller_active ? hud_prompts.scan : "[Q]";
        const char* vista_lbl =
            hud_prompts.controller_active
                ? ControllerButtonLabel(hud_prompts.type, GetActionIconInfo(GamepadAction::HudPhase).button)
                : "[V]";

        const bool has_gnomon =
            world.collectibles.IsCollected(eco::CollectibleId::Dawn_BrassGnomon);
        if (world.last_scan.active) {
            if (world.last_scan.has_target) {
                const eco::Machine& scanned_m = world.GetMachine(world.last_scan.target_type);
                const bool show_exact =
                    !world.hard_physics_mode &&
                    (has_gnomon || ov.show_raw_numbers || scanned_m.trials_count > 0 ||
                     scanned_m.state != eco::MachineState::Broken);
                const char* scan_line =
                    show_exact
                        ? TextFormat(
                              "LENTE %s: %s = %.2f %s (d=%.0f)",
                              scan_lbl,
                              eco::MachineName(world.last_scan.target_type),
                              world.last_scan.measured_target_value,
                              eco::MachineUnit(world.last_scan.target_type),
                              world.last_scan.measured_distance)
                        : TextFormat(
                              "LENTE %s: %s rilevato (d=%.0f) -> Indaga con [E]",
                              scan_lbl,
                              eco::MachineName(world.last_scan.target_type),
                              world.last_scan.measured_distance);
                DrawTextShadow(scan_line, static_cast<int>(px) + 12, static_cast<int>(py) + 10, 12, pal::kAmberGlow);
            } else {
                DrawTextShadow(
                    TextFormat("LENTE %s: Rilievo ambientale attivo (osserva indizi e correnti)", scan_lbl),
                    static_cast<int>(px) + 12,
                    static_cast<int>(py) + 10,
                    12,
                    pal::kJadeGlow);
            }
        } else {
            DrawTextShadow(
                TextFormat("LENTE %s: Usa sul campo per rilievo empirico o Prisma remoto", scan_lbl),
                static_cast<int>(px) + 12,
                static_cast<int>(py) + 10,
                12,
                pal::kParchmentText);
        }

        if (ov.show_raw_numbers) {
            const eco::Player* p0 = world.players.GetPlayer(0);
            const float vx = p0 ? p0->vel.x : 0.0f;
            const float vy = p0 ? ((world.current_mode == eco::GameMode::Structure) ? p0->y_velocity : p0->vel.y) : 0.0f;
            const eco::ZoneEcoStatus zeco = world.ActiveSceneEcoStatus();
            DrawTextShadow(
                TextFormat(
                    "RILIEVO: v=(%.0f,%.0f) | Rend.=%.0f%% | Fauna=%d | %s",
                    vx,
                    vy,
                    world.ActiveMachine().LiveEfficiency() * 100.0f,
                    zeco.fauna_count,
                    eco::EcoHealthBandName(zeco.band)),
                static_cast<int>(px) + 12,
                static_cast<int>(py) + 32,
                12,
                Color{112, 220, 248, 255});
            DrawTextShadow(
                TextFormat(
                    "GUIDA: %s | Prove: %d | Ponte Archi: %s",
                    world.hard_physics_mode ? "Fisica Pura (Hard)" : eco::GuidanceAssistModeName(world.guidance_mode),
                    world.total_trials_run,
                    world.ecosystem.architect_recruited ? "APERTO" : "CHIUSO"),
                static_cast<int>(px) + 12,
                static_cast<int>(py) + 54,
                12,
                world.hard_physics_mode ? pal::kAmberGlow : pal::kJadeGlow);
        } else {
            DrawTextShadow(
                TextFormat("Osserva il mondo o calibra senza pece per il Rilievo %s", vista_lbl),
                static_cast<int>(px) + 12,
                static_cast<int>(py) + 32,
                12,
                pal::kAmberGlow);
        }
    }

    // 3. Minimappa Overworld sotto il pannello scanner (x=1064, y=158, w=200, h=146)
    DrawOverworldMinimap(world);

    // 3b. Bussola Empirica / Guida dell'obiettivo (controllata da ComputeGuidanceDisplay)
    DrawObjectiveCompass(world);

    // 4. Banco di Indagine Scientifica & Calibrazione Multi-Soluzione (1280x720)
    if (world.calibration_modal.is_open) {
        const CalibrationModalLayout layout{};
        const bool hard_mode = world.hard_physics_mode || world.calibration_modal.hard_physics_mode;
        constexpr Color kHardNeutralCol{128, 184, 212, 240};

        DrawRectangle(0, 0, eco::kWindowWidth, eco::kWindowHeight, Color{5, 10, 16, 212});
        const int box_w = layout.box_w;
        const int box_h = layout.box_h;
        const int bx = layout.bx;
        const int by = layout.by;

        const char* modal_title = TextFormat(
            "%sBANCO D'INDAGINE: %s  |  %s  (%s)  |  Stato: %s",
            hard_mode ? "[FISICA PURA] " : "",
            eco::MachineName(machine.type),
            eco::MachineLawName(machine.type),
            eco::MachineFormulaLabel(machine.type),
            eco::CalibrationApproachName(machine.approach));
        DrawPanelWithHeader(
            Rectangle{static_cast<float>(bx), static_cast<float>(by), static_cast<float>(box_w), static_cast<float>(box_h)},
            38,
            modal_title,
            hard_mode ? pal::kAmberGlow : pal::kBronzeBright);

        const Vector2 mouse = GetMousePosition();
        const ControllerPrompts prompts = GetActiveControllerPrompts();

        // Pulsante Chiudi in alto a destra nell'header
        const Rectangle btn_cancel = layout.BtnCancel();
        const bool hover_cancel = allow_mouse_hover && CheckCollisionPointRec(mouse, btn_cancel);
        DrawRectangleRec(btn_cancel, hover_cancel ? Color{62, 82, 104, 255} : Color{32, 44, 58, 245});
        DrawRectangleLinesEx(btn_cancel, 1.3f, hover_cancel ? pal::kAmberGlow : pal::kBronze);
        DrawTextShadow(
            prompts.controller_active ? TextFormat("%s Chiudi", prompts.cancel) : "[ESC / X] Chiudi",
            static_cast<int>(btn_cancel.x) + 12,
            static_cast<int>(btn_cancel.y) + 6,
            12,
            pal::kParchmentText);

        // ---------------------------------------------------------------------
        // RIGA 1 (by + 44): Barra visuale a 5 passi del ciclo scientifico
        // 1.OSSERVA -> 2.IPOTESI -> 3.SPERIMENTA -> 4.CONSEGUENZA -> 5.SOLUZIONE
        // ---------------------------------------------------------------------
        const eco::InquiryStage area_stage = world.CurrentAreaInquiryStage();
        int active_step = std::max(
            static_cast<int>(world.calibration_modal.modal_stage),
            static_cast<int>(area_stage));
        if (world.calibration_modal.trials_run > 0) {
            active_step = std::max(active_step, static_cast<int>(eco::InquiryStage::ConsequenceSeen));
        }
        if (machine.state != eco::MachineState::Broken) {
            active_step = static_cast<int>(eco::InquiryStage::Resolved);
        }

        static constexpr const char* kStepLabels[5] = {
            "1. OSSERVA",
            "2. IPOTESI",
            "3. SPERIMENTA",
            "4. CONSEGUENZA",
            "5. SOLUZIONE"
        };
        const float step_y = static_cast<float>(by + 44);
        const float step_w = 202.0f;
        const float step_gap = 15.5f;
        for (int s = 0; s < 5; ++s) {
            const float sx = static_cast<float>(bx + 24) + static_cast<float>(s) * (step_w + step_gap);
            const Rectangle sr{sx, step_y, step_w, 26.0f};
            const bool done_or_cur = (s <= active_step);
            const bool is_cur = (s == active_step);
            const Color scol = is_cur
                                   ? pal::kAmberGlow
                                   : (done_or_cur ? pal::kJadeGlow : Color{92, 112, 128, 185});
            DrawRectangleRec(
                sr,
                is_cur ? Color{36, 48, 34, 240}
                       : (done_or_cur ? Color{18, 38, 44, 235} : Color{14, 22, 32, 210}));
            DrawRectangleLinesEx(sr, is_cur ? 2.0f : 1.2f, scol);
            const int tw = MeasureUiText(kStepLabels[s], 12);
            DrawTextShadow(
                kStepLabels[s],
                static_cast<int>(sr.x + (sr.width - static_cast<float>(tw)) * 0.5f),
                static_cast<int>(sr.y) + 7,
                12,
                scol);
            if (s < 4) {
                DrawTextShadow(
                    "->",
                    static_cast<int>(sr.x + sr.width + 2.0f),
                    static_cast<int>(sr.y) + 7,
                    12,
                    done_or_cur ? pal::kJadeGlow : Color{92, 112, 128, 170});
            }
        }

        // ---------------------------------------------------------------------
        // RIGA 2 (by + 76): Selezione dell'Ipotesi (Tastiera [1-3 / I], Pad [LT], Mouse)
        // ---------------------------------------------------------------------
        DrawTextShadow(
            prompts.controller_active
                ? TextFormat("Ipotesi %s:", prompts.hypothesis)
                : "Ipotesi [1-3 / I / Click]:",
            bx + 24,
            by + 83,
            13,
            pal::kParchmentText);

        static constexpr eco::HypothesisKind kHypKinds[3] = {
            eco::HypothesisKind::HarmonicEquilibrium,
            eco::HypothesisKind::CriticalOverdrive,
            eco::HypothesisKind::EmergencyBypass
        };
        static constexpr const char* kHypLabels[3] = {
            "[1] Armonia (Pulita)",
            "[2] Supercritica (Rischiosa)",
            "[3] Fornace a Pece (Sporca)"
        };
        const Color hyp_cols[3] = {pal::kAccentClean, pal::kAmberGlow, pal::kAccentDirty};

        for (int h = 0; h < 3; ++h) {
            const Rectangle hr = layout.HypothesisRect(h);
            const bool sel = (world.calibration_modal.selected_hypothesis == kHypKinds[h]);
            const bool hov = allow_mouse_hover && CheckCollisionPointRec(mouse, hr);
            DrawRectangleRec(
                hr,
                sel ? Color{24, 48, 56, 245} : (hov ? Color{22, 34, 46, 235} : Color{14, 22, 32, 220}));
            DrawRectangleLinesEx(hr, sel ? 2.2f : 1.2f, sel ? hyp_cols[h] : pal::WithAlpha(hyp_cols[h], 145));
            const int htw = MeasureUiText(kHypLabels[h], 13);
            DrawTextShadow(
                kHypLabels[h],
                static_cast<int>(hr.x + (hr.width - static_cast<float>(htw)) * 0.5f),
                static_cast<int>(hr.y) + 6,
                13,
                sel ? hyp_cols[h] : pal::kParchmentText);
            if (g_cal_focus_row == 0 && g_cal_focus_hyp == h) {
                DrawModalFocusRing(hr, world.sim_time);
            }
        }

        // ---------------------------------------------------------------------
        // SEZIONE CENTRALE (by + 110 .. by + 292):
        // Sinistra: Cursore Principale + Cursore Stabilizzatore + Strumenti Reliquia
        // Destra: Diagramma Fisico Interattivo (NON rivela Target gratis!)
        // ---------------------------------------------------------------------
        const bool has_gnomon_for_target =
            world.collectibles.IsCollected(eco::CollectibleId::Dawn_BrassGnomon) &&
            world.last_scan.has_target &&
            world.last_scan.target_type == machine.type;
        const bool target_revealed =
            !hard_mode &&
            (world.calibration_modal.harmonic_band_revealed ||
             world.calibration_modal.trials_run > 0 ||
             ov.show_raw_numbers ||
             has_gnomon_for_target);

        const Rectangle left_bench{
            static_cast<float>(bx + 24),
            static_cast<float>(by + 110),
            684.0f,
            182.0f
        };
        DrawRectangleRec(left_bench, Color{12, 20, 30, 236});
        DrawRectangleLinesEx(left_bench, 1.3f, pal::WithAlpha(hard_mode ? pal::kAmberGlow : pal::kUiBorderBronze, 195));

        int emp_total_count = 0;
        int emp_inspected_count = 0;
        const char* emp_first_note = nullptr;
        world.ForEachEmpiricalNodeForMachine(machine.type, [&](const eco::ObservationNode& en) {
            ++emp_total_count;
            if (en.inspected) {
                ++emp_inspected_count;
                if (emp_first_note == nullptr && en.reading_text != nullptr && en.reading_text[0] != '\0') {
                    emp_first_note = en.reading_text;
                }
            }
        });

        if (hard_mode) {
            DrawPurePhysicsBadge(
                {static_cast<float>(bx + 44), static_cast<float>(by + 124)},
                8.5f,
                machine.calibrated_in_hard_mode || world.IsPurePhysicsMasteryEarned(),
                world.sim_time);
            const char* hard_banner = FitModalTextFast(
                TextFormat(
                    "FISICA PURA (%d/%d rilievi): %s",
                    emp_inspected_count,
                    emp_total_count,
                    eco::WorldContext::MachineEmpiricalRawDataSummary(machine.type)),
                638,
                13);
            DrawTextShadow(hard_banner, bx + 58, by + 116, 13, pal::kPurePhysicsGold);
        } else if (target_revealed) {
            const float half_w =
                machine.clean_stabilizer_half_window *
                (world.calibration_modal.precision_relic_active ? 1.30f : 1.0f);
            const char* rev_txt = FitModalTextFast(
                TextFormat(
                    "Banda Armonica ~= %.1f %s  |  Stab. %.0f%%..%.0f%%%s",
                    machine.target_param,
                    eco::MachineUnit(machine.type),
                    std::max(0.0f, (machine.clean_stabilizer_target - half_w) * 100.0f),
                    std::min(100.0f, (machine.clean_stabilizer_target + half_w) * 100.0f),
                    world.calibration_modal.precision_relic_active ? " [Nonio +30%]" : ""),
                660,
                13);
            DrawTextShadow(rev_txt, bx + 36, by + 116, 13, pal::kAccentClean);
        } else {
            DrawTextShadow(
                "Target nascosto: osserva gli indizi o premi [T] SPERIMENTA per misurare!",
                bx + 36,
                by + 116,
                13,
                pal::kAmberGlow);
        }

        // Slider 1: Parametro Principale [A/D, Frecce SX/DX, Mouse, Rotellina]
        const float min_param = machine.min_param;
        const float max_param = machine.max_param;
        const float span_param = std::max(0.001f, max_param - min_param);
        const Rectangle slider_rect = layout.SliderRect();
        const Rectangle stab_rect = layout.StabRect();

        DrawTextShadow(
            TextFormat(
                "1. Parametro Principale [A/D, Rotellina, Shift=Fine]: %.2f %s  (%.0f..%.0f)%s",
                world.calibration_modal.slider_value,
                eco::MachineUnit(machine.type),
                min_param,
                max_param,
                world.calibration_modal.precision_relic_active ? " [Nonio]" : ""),
            bx + 36,
            by + 138,
            13,
            pal::kParchmentText);

        const float norm_slider =
            eco::Clamp((world.calibration_modal.slider_value - min_param) / span_param, 0.0f, 1.0f);
        const Color slider_fill_col =
            hard_mode
                ? kHardNeutralCol
                : (world.calibration_modal.can_confirm_clean
                       ? pal::kAccentClean
                       : (world.calibration_modal.can_confirm_risky ? pal::kAmberGlow : Color{68, 168, 232, 235}));
        DrawProgressBar(slider_rect, norm_slider, slider_fill_col, pal::kBronzeBright);
        if (g_cal_focus_row == 1) {
            DrawModalFocusRing(slider_rect, world.sim_time);
        }

        // Finestra supercritica e tacca target sul cursore principale (nascoste in Fisica Pura)
        if (!hard_mode) {
            const float r0 = eco::Clamp((machine.risky_param_min - min_param) / span_param, 0.0f, 1.0f);
            const float r1 = eco::Clamp((machine.risky_param_max - min_param) / span_param, 0.0f, 1.0f);
            if (r1 > r0) {
                const float rx = slider_rect.x + slider_rect.width * r0;
                const float rw = slider_rect.width * (r1 - r0);
                DrawRectangleRec(Rectangle{rx, slider_rect.y + 2.0f, rw, slider_rect.height - 4.0f}, Color{248, 178, 64, 72});
                DrawRectangleLinesEx(Rectangle{rx, slider_rect.y, rw, slider_rect.height}, 1.2f, pal::kAmberGlow);
            }
            if (target_revealed) {
                const float norm_target = eco::Clamp((machine.target_param - min_param) / span_param, 0.0f, 1.0f);
                const int target_px = static_cast<int>(slider_rect.x + slider_rect.width * norm_target);
                DrawLine(target_px, static_cast<int>(slider_rect.y - 4), target_px, static_cast<int>(slider_rect.y + slider_rect.height + 4), pal::kAccentClean);
            }
        }

        // Slider 2: Stabilizzatore Armonico / Apertura Secondaria [W/S, Frecce SU/GIU, Mouse, Rotellina]
        const bool in_harm_stab = machine.IsInHarmonicStabilizerBand(
            world.calibration_modal.stabilizer_value,
            world.calibration_modal.precision_relic_active);
        const bool in_crit_stab =
            (world.calibration_modal.stabilizer_value <= machine.risky_max_stabilizer);

        DrawTextShadow(
            hard_mode
                ? TextFormat(
                      "2. Stabilizzatore / Valvola [W/S, Rotellina]: %.0f%%   (Calibrazione Manuale)",
                      world.calibration_modal.stabilizer_value * 100.0f)
                : TextFormat(
                      "2. Stabilizzatore / Valvola [W/S o SU/GIU]: %.0f%%   (%s)",
                      world.calibration_modal.stabilizer_value * 100.0f,
                      in_harm_stab
                          ? "In Banda Armonica Pulita"
                          : (in_crit_stab ? "Apertura Supercritica (<40%)" : "Fuori Banda")),
            bx + 36,
            by + 186,
            13,
            hard_mode
                ? pal::kParchmentText
                : (in_harm_stab ? pal::kAccentClean : (in_crit_stab ? pal::kAmberGlow : pal::kParchmentText)));

        DrawProgressBar(
            stab_rect,
            eco::Clamp(world.calibration_modal.stabilizer_value, 0.0f, 1.0f),
            hard_mode
                ? kHardNeutralCol
                : (in_harm_stab ? pal::kAccentClean : (in_crit_stab ? pal::kAmberGlow : Color{92, 178, 224, 235})),
            pal::kBronze);

        // Bande visive sullo Stabilizzatore (nascoste in Fisica Pura)
        if (!hard_mode) {
            const float cw = stab_rect.width * eco::Clamp(machine.risky_max_stabilizer, 0.0f, 1.0f);
            DrawRectangleLinesEx(Rectangle{stab_rect.x, stab_rect.y, cw, stab_rect.height}, 1.1f, pal::WithAlpha(pal::kAmberGlow, 175));

            const float hw =
                machine.clean_stabilizer_half_window *
                (world.calibration_modal.precision_relic_active ? 1.30f : 1.0f);
            const float h0 = eco::Clamp(machine.clean_stabilizer_target - hw, 0.0f, 1.0f);
            const float h1 = eco::Clamp(machine.clean_stabilizer_target + hw, 0.0f, 1.0f);
            const float hx = stab_rect.x + stab_rect.width * h0;
            const float hwidth = stab_rect.width * std::max(0.02f, h1 - h0);
            DrawRectangleRec(Rectangle{hx, stab_rect.y + 2.0f, hwidth, stab_rect.height - 4.0f}, Color{64, 232, 184, 70});
            DrawRectangleLinesEx(Rectangle{hx, stab_rect.y, hwidth, stab_rect.height}, 1.3f, pal::kAccentClean);
        }
        if (g_cal_focus_row == 2) {
            DrawModalFocusRing(stab_rect, world.sim_time);
        }

        // Indicatori Rendimento, Resa Critica, Stress (nascosti pre-prova in Fisica Pura)
        if (hard_mode) {
            if (g_hard_reject_timer > 0.0f) {
                DrawTextShadow(
                    "FUORI BANDA: calibrazione rifiutata! Ricalcola il parametro o esegui [T] SPERIMENTA.",
                    bx + 36,
                    by + 234,
                    13,
                    pal::kAccentDirty);
            } else {
                DrawTextShadow(
                    "Anteprima live disattivata (Fisica Pura) - Verifica il tuo calcolo con [T] SPERIMENTA o conferma.",
                    bx + 36,
                    by + 234,
                    13,
                    pal::kAmberGlow);
            }
        } else {
            const float eff_pct = world.calibration_modal.preview_efficiency * 100.0f;
            const float thresh_pct = machine.Threshold() * 100.0f;
            const float risky_pct = world.calibration_modal.preview_risky_output * 100.0f;
            const float stress_pct = world.calibration_modal.preview_stress * 100.0f;
            DrawTextShadow(
                TextFormat(
                    "Rendimento Armonico: %.1f%% (Soglia >= %.0f%%)  |  Resa Critica: %.0f%%  |  Stress: %.0f%%",
                    eff_pct,
                    thresh_pct,
                    risky_pct,
                    stress_pct),
                bx + 36,
                by + 234,
                13,
                world.calibration_modal.can_confirm_clean
                    ? pal::kAccentClean
                    : (world.calibration_modal.can_confirm_risky ? pal::kAmberGlow : pal::kParchmentText));
        }

        if (hard_mode) {
            const char* deriv_line = FitModalTextFast(
                TextFormat("Formula & Calcolo: %s", eco::WorldContext::MachineEmpiricalDerivationHint(machine.type)),
                660,
                13);
            DrawTextShadow(deriv_line, bx + 36, by + 258, 13, pal::kJadeGlow);
        } else {
            char tools_buf[256];
            std::size_t pos = 0;
            auto append_tool = [&](const char* part) {
                if (part == nullptr || pos + 1 >= sizeof(tools_buf)) {
                    return;
                }
                const int written = std::snprintf(tools_buf + pos, sizeof(tools_buf) - pos, "%s", part);
                if (written > 0) {
                    pos = std::min(pos + static_cast<std::size_t>(written), sizeof(tools_buf) - 1);
                }
            };
            if (world.calibration_modal.precision_relic_active) {
                append_tool("[Stele I.2: Nonio +30%] ");
            }
            if (world.calibration_modal.piezometric_relic_active) {
                const float p_kpa = (eco::kWaterDensity * eco::kGravityWater * world.calibration_modal.slider_value) / 1000.0f;
                append_tool(TextFormat("[Stele II.2: %.1f kPa] ", p_kpa));
            }
            if (world.calibration_modal.olive_seed_bonus_active) {
                append_tool("[Seme I.4: -22% Foschia]");
            }
            const char* tools_src =
                (pos > 0)
                    ? tools_buf
                    : "Strumenti Reliquia: esplora la zona per trovare Stele o Semi d'Ulivo.";
            DrawTextShadow(
                FitModalTextFast(tools_src, 660, 13),
                bx + 36,
                by + 258,
                13,
                (pos > 0) ? pal::kJadeGlow : Color{168, 198, 212, 225});
        }

        // Diagramma fisico interattivo a destra
        const Rectangle diag_rect{
            static_cast<float>(bx + 720),
            static_cast<float>(by + 110),
            376.0f,
            182.0f
        };
        DrawCalibrationDiagram(machine, world, diag_rect, target_revealed, hard_mode);

        // ---------------------------------------------------------------------
        // RIGA 3 (by + 298 .. by + 408): 3. SPERIMENTA (Impulso di Prova) & 4. CONSEGUENZA
        // ---------------------------------------------------------------------
        const Rectangle trial_panel{
            static_cast<float>(bx + 24),
            static_cast<float>(by + 298),
            1072.0f,
            110.0f
        };
        DrawRectangleRec(trial_panel, Color{14, 24, 36, 240});
        DrawRectangleLinesEx(trial_panel, 1.4f, pal::WithAlpha(pal::kUiBorderCyan, 215));

        const Rectangle btn_trial = layout.BtnTrial();
        const bool hover_trial = allow_mouse_hover && CheckCollisionPointRec(mouse, btn_trial);
        DrawRectangleRec(btn_trial, hover_trial ? Color{32, 96, 128, 255} : Color{22, 68, 94, 250});
        DrawRectangleLinesEx(btn_trial, hover_trial ? 2.4f : 1.8f, pal::kJadeGlow);
        if (g_cal_focus_row == 3) {
            DrawModalFocusRing(btn_trial, world.sim_time);
        }
        DrawTextShadow(
            prompts.controller_active
                ? TextFormat("%s SPERIMENTA", prompts.trial)
                : "[T / SPAZIO] SPERIMENTA",
            static_cast<int>(btn_trial.x) + 16,
            static_cast<int>(btn_trial.y) + 8,
            15,
            pal::kJadeGlow);
        DrawTextShadow(
            "Invia impulso di prova",
            static_cast<int>(btn_trial.x) + 16,
            static_cast<int>(btn_trial.y) + 29,
            13,
            pal::kParchmentText);
        DrawTextShadow(
            TextFormat("Prove eseguite: %d", world.calibration_modal.trials_run),
            bx + 42,
            by + 372,
            13,
            pal::kAmberGlow);

        const int rep_x = bx + 326;
        const int rep_max_w = 754;
        const eco::TrialExperimentReport& tr = world.calibration_modal.last_trial;
        if (tr.executed) {
            const char* dir_str =
                (tr.error_direction < 0)
                    ? "BASSO (Aumenta)"
                    : ((tr.error_direction > 0) ? "ALTO (Riduci)" : "OTTIMALE");
            const Color rep_col = tr.harmonic_band_hit
                                      ? pal::kAccentClean
                                      : (tr.critical_band_hit ? pal::kAmberGlow : Color{118, 224, 248, 255});
            const char* line1 = FitModalTextFast(
                TextFormat(
                    "PROVA #%d  |  Rend. %.1f%%  |  Stress %.0f%%  |  Parametro: %s",
                    world.calibration_modal.trials_run,
                    tr.measured_efficiency * 100.0f,
                    tr.thermal_or_hydraulic_stress * 100.0f,
                    dir_str),
                rep_max_w,
                14);
            DrawTextShadow(line1, rep_x, by + 308, 14, rep_col);

            const char* line2 = FitModalTextFast(
                TextFormat(
                    "Misura: %s",
                    (tr.empirical_reading != nullptr && tr.empirical_reading[0] != '\0')
                        ? tr.empirical_reading
                        : "Rilievo strumentale completato."),
                rep_max_w,
                13);
            DrawTextShadow(line2, rep_x, by + 334, 13, pal::kParchmentText);

            const char* line3 = FitModalTextFast(
                TextFormat(
                    "Effetto: %s",
                    (tr.world_consequence != nullptr && tr.world_consequence[0] != '\0')
                        ? tr.world_consequence
                        : "Risposta fisica propagata nella zona."),
                rep_max_w,
                13);
            DrawTextShadow(line3, rep_x, by + 358, 13, pal::kAmberGlow);

            const char* status_hint =
                tr.harmonic_band_hit
                    ? "Banda Armonica centrata: conferma [INVIO] Armonia Pulita."
                    : (tr.critical_band_hit
                           ? "Finestra Supercritica attiva: scegli [R] Critica o affina per l'Armonia."
                           : "Regola i cursori seguendo l'indicazione e riprova [T].");
            DrawTextShadow(status_hint, rep_x, by + 382, 13, pal::kJadeGlow);
        } else if (hard_mode) {
            DrawTextShadow(
                TextFormat(
                    "FISICA PURA  —  Rilievi sul campo: %d/%d",
                    emp_inspected_count,
                    emp_total_count),
                rep_x,
                by + 308,
                14,
                pal::kPurePhysicsGold);
            const char* raw_line = FitModalTextFast(
                TextFormat("Dati: %s", eco::WorldContext::MachineEmpiricalRawDataSummary(machine.type)),
                rep_max_w,
                13);
            DrawTextShadow(raw_line, rep_x, by + 334, 13, pal::kParchmentText);
            const char* note_line = FitModalTextFast(
                emp_first_note != nullptr
                    ? TextFormat("Rilievo: %s", emp_first_note)
                    : TextFormat("Formula: %s", eco::WorldContext::MachineEmpiricalDerivationHint(machine.type)),
                rep_max_w,
                13);
            DrawTextShadow(note_line, rep_x, by + 358, 13, pal::kJadeGlow);
            DrawTextShadow(
                "Calcola il parametro, regola con Rotellina/Slider (Shift = Fine) e premi [T] o conferma.",
                rep_x,
                by + 382,
                13,
                pal::kAmberGlow);
        } else {
            DrawTextShadow(
                "NESSUNA PROVA ESEGUITA SU QUESTO MONUMENTO",
                rep_x,
                by + 310,
                14,
                pal::kAmberGlow);
            DrawTextShadow(
                "Premi [T] o clicca SPERIMENTA per inviare un impulso reale nel mondo:",
                rep_x,
                by + 336,
                13,
                pal::kParchmentText);
            DrawTextShadow(
                "misurerai rendimento, stress e direzione d'errore per centrare la banda armonica.",
                rep_x,
                by + 358,
                13,
                pal::kParchmentText);
            DrawTextShadow(
                "Suggerimento: usa Frecce / D-Pad o Mouse per navigare tra slider e soluzioni.",
                rep_x,
                by + 382,
                13,
                pal::kJadeGlow);
        }

        // ---------------------------------------------------------------------
        // RIGA 4 (by + 416 .. by + 626): 5. TRE SCHEDE SOLUZIONE FIANCO A FIANCO
        // Struttura sintetica: Header + Pill Stato + 3 Metriche con Icone + Nota breve + CTA
        // ---------------------------------------------------------------------
        const Rectangle card_clean = layout.CardClean();
        const Rectangle card_risky = layout.CardRisky();
        const Rectangle card_dirty = layout.CardDirty();

        const bool hover_clean = allow_mouse_hover && CheckCollisionPointRec(mouse, card_clean);
        const bool hover_risky = allow_mouse_hover && CheckCollisionPointRec(mouse, card_risky);
        const bool hover_dirty = allow_mouse_hover && machine.allow_bypass && CheckCollisionPointRec(mouse, card_dirty);

        auto draw_solution_card = [&](Rectangle cr,
                                      const char* header_title,
                                      const char* status_pill,
                                      const char* energy_val,
                                      const char* eco_val,
                                      Color eco_col,
                                      const char* npc_val,
                                      Color npc_col,
                                      const char* short_note,
                                      const char* action_prompt,
                                      Color accent,
                                      bool ready,
                                      bool hovered) {
            DrawRectangleRec(
                cr,
                ready
                    ? (hovered ? Color{22, 48, 56, 250} : Color{14, 32, 42, 246})
                    : Color{13, 19, 27, 232});
            DrawRectangleRec(
                Rectangle{cr.x, cr.y, cr.width, 32.0f},
                ready ? pal::WithAlpha(accent, 60) : Color{20, 28, 38, 235});
            DrawRectangleLinesEx(
                cr,
                hovered ? 2.4f : (ready ? 1.9f : 1.1f),
                ready ? accent : pal::WithAlpha(accent, 115));

            const int cx_txt = static_cast<int>(cr.x) + 12;
            const int max_cw = static_cast<int>(cr.width) - 24;

            DrawTextShadow(
                FitModalTextFast(header_title, max_cw - 92, 14),
                cx_txt,
                static_cast<int>(cr.y) + 8,
                14,
                ready ? RAYWHITE : pal::WithAlpha(accent, 220));

            DrawStatusPill(
                static_cast<int>(cr.x + cr.width) - 8,
                static_cast<int>(cr.y) + 6,
                status_pill,
                accent,
                ready);

            // 3 indicatori visivi sintetici con icone vettoriali (Energia, Ecosistema, NPC)
            const float row_y0 = cr.y + 44.0f;
            const float row_step = 28.0f;
            const float icon_x = cr.x + 22.0f;
            const int val_x = static_cast<int>(cr.x) + 38;
            const int val_max_w = max_cw - 28;

            DrawSolutionMetricIcon(0, {icon_x, row_y0 + 7.0f}, 6.5f, pal::kBronzeBright);
            DrawTextShadow(FitModalTextFast(energy_val, val_max_w, 14), val_x, static_cast<int>(row_y0), 14, pal::kBronzeBright);

            DrawSolutionMetricIcon(1, {icon_x, row_y0 + row_step + 7.0f}, 6.5f, eco_col);
            DrawTextShadow(FitModalTextFast(eco_val, val_max_w, 13), val_x, static_cast<int>(row_y0 + row_step), 13, eco_col);

            DrawSolutionMetricIcon(2, {icon_x, row_y0 + row_step * 2.0f + 7.0f}, 6.5f, npc_col);
            DrawTextShadow(FitModalTextFast(npc_val, val_max_w, 13), val_x, static_cast<int>(row_y0 + row_step * 2.0f), 13, npc_col);

            DrawDivider(cx_txt, static_cast<int>(cr.y) + 128, max_cw, pal::WithAlpha(accent, 120));
            DrawTextShadow(
                FitModalTextFast(short_note, max_cw, 13),
                cx_txt,
                static_cast<int>(cr.y) + 137,
                13,
                Color{196, 212, 224, 235});

            const Rectangle btn_r{cr.x + 10.0f, cr.y + cr.height - 44.0f, cr.width - 20.0f, 34.0f};
            DrawRectangleRec(
                btn_r,
                ready
                    ? (hovered ? pal::WithAlpha(accent, 102) : pal::WithAlpha(accent, 54))
                    : Color{22, 30, 40, 225});
            DrawRectangleLinesEx(btn_r, ready ? 1.8f : 1.0f, ready ? accent : Color{96, 108, 122, 180});
            const char* act_fit = FitModalTextFast(action_prompt, static_cast<int>(btn_r.width) - 14, 13);
            const int atw = MeasureUiText(act_fit, 13);
            DrawTextShadow(
                act_fit,
                static_cast<int>(btn_r.x + (btn_r.width - static_cast<float>(atw)) * 0.5f),
                static_cast<int>(btn_r.y) + 9,
                13,
                ready ? RAYWHITE : Color{154, 168, 182, 215});
        };

        // 1. Scheda Pulita Lenta (Armonia)
        const bool trial_matches_current =
            tr.executed &&
            std::fabs(tr.tested_param - world.calibration_modal.slider_value) < 1e-3f &&
            std::fabs(tr.tested_stabilizer - world.calibration_modal.stabilizer_value) < 1e-3f;
        const bool show_clean_ready =
            hard_mode ? (trial_matches_current && tr.harmonic_band_hit) : world.calibration_modal.can_confirm_clean;
        const bool show_risky_ready =
            hard_mode ? (trial_matches_current && tr.critical_band_hit) : world.calibration_modal.can_confirm_risky;

        const float clean_poll_drop =
            world.calibration_modal.olive_seed_bonus_active ? 22.0f : machine.clean_pollution_reduction;
        draw_solution_card(
            card_clean,
            "1. ARMONIA PULITA",
            show_clean_ready ? "PRONTA" : (hard_mode ? "VERIFICA" : "DA CENTRARE"),
            TextFormat("+%.0f MW  (Energia pulita)", machine.clean_energy_reward),
            TextFormat("-%.0f%% Foschia  •  Rifioritura & fauna", clean_poll_drop),
            pal::kAccentClean,
            "Clara & Lorenzo: Fiducia piena",
            pal::kJadeGlow,
            "Purifica i rovi e apre i sentieri verdi.",
            prompts.controller_active
                ? TextFormat("%s CONFERMA ARMONIA", prompts.confirm)
                : "[INVIO / Click] CONFERMA ARMONIA",
            pal::kAccentClean,
            show_clean_ready,
            hover_clean);

        // 2. Scheda Rischiosa ma Efficiente (Regime Critico)
        const char* risky_note =
            (machine.type == eco::MachineType::SolarArray)
                ? "Vetrifica i rovi: apre la Cresta Arsa."
                : ((machine.type == eco::MachineType::HydroTurbine)
                       ? "Alta pressione: apre lo Sfioratore Alto."
                       : "Sovraccarico: apre varchi ad alta pressione.");
        draw_solution_card(
            card_risky,
            "2. REGIME CRITICO",
            show_risky_ready ? "PRONTA" : (hard_mode ? "VERIFICA" : "STAB <= 40%"),
            TextFormat("+%.0f MW  (Resa massima)", machine.risky_energy_reward),
            TextFormat("+%.0f%% Stress  •  Sovraccarico locale", machine.risky_pollution_increase),
            pal::kAmberGlow,
            "Clara & Lorenzo: Allerta tecnica",
            Color{238, 206, 134, 240},
            risky_note,
            prompts.controller_active
                ? TextFormat("%s REGIME CRITICO", prompts.risky)
                : "[R / Click] REGIME CRITICO",
            pal::kAmberGlow,
            show_risky_ready,
            hover_risky);

        // 3. Scheda Sporca Immediata (Bypass a Pece)
        draw_solution_card(
            card_dirty,
            "3. FORNACE A PECE",
            machine.allow_bypass ? "IMMEDIATA" : "BLOCCATA",
            TextFormat("+%.0f MW  (Zero mira)", machine.dirty_energy_reward),
            TextFormat("+%.0f%% Pece  •  Fauna azzerata", machine.dirty_pollution_increase),
            pal::kAccentDirty,
            "Clara & Lorenzo: Riparo dai fumi",
            Color{228, 168, 146, 235},
            machine.allow_bypass
                ? "Rovi di pece bloccano i sentieri bassi."
                : "L'Astrolabio richiede pura risonanza.",
            machine.allow_bypass
                ? (prompts.controller_active
                       ? TextFormat("%s BYPASS A PECE", prompts.bypass)
                       : "[B / Click] BYPASS A PECE")
                : "NON DISPONIBILE",
            pal::kAccentDirty,
            machine.allow_bypass,
            hover_dirty);

        if (g_cal_focus_row == 4) {
            const Rectangle focused_card =
                (g_cal_focus_card == 0)
                    ? card_clean
                    : ((g_cal_focus_card == 1) ? card_risky : card_dirty);
            DrawModalFocusRing(focused_card, world.sim_time);
        }
    }

    // 5. Overlay del Rifugio / Laboratorio di Elena (Lavagna delle Sei Leggi & Tavolo Geodetico)
    DrawWorkshopBlackboardModal(world, allow_mouse_hover);
    DrawWorkshopFastTravelModal(world, allow_mouse_hover);
}

} // namespace eco::app
