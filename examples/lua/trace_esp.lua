--[[
    Sakura Lua example: trace + prediction overlay
    Copy this file into:  <sakura dir>\scripts\trace_esp.lua

    Draws player boxes at a linearly predicted position and optionally hides
    players that are blocked by walls/entities according to Trace.Line.
    Demonstrates:
      * Trace.Line and trace_result fields
      * Player.PredictOrigin
      * LocalPlayer.GetEyePosition / LocalPlayer.GetVelocity
      * Settings persistence
]]

local cfg = {
    enabled = true,
    visible_only = false,
    predict_ms = 0,
    max_distance = 2500,
}

cfg.enabled = Settings.LoadBool("trace_enabled", cfg.enabled)
cfg.visible_only = Settings.LoadBool("trace_visible_only", cfg.visible_only)
cfg.predict_ms = Settings.LoadInt("trace_predict_ms", cfg.predict_ms)
cfg.max_distance = Settings.LoadInt("trace_max_distance", cfg.max_distance)

if cfg.predict_ms < 0 then cfg.predict_ms = 0 end
if cfg.predict_ms > 500 then cfg.predict_ms = 500 end
if cfg.max_distance < 100 then cfg.max_distance = 100 end
if cfg.max_distance > 8000 then cfg.max_distance = 8000 end

local function on_menu_render()
    ImGui.Text("Trace + prediction overlay")

    local previousEnabled = cfg.enabled
    cfg.enabled = ImGui.Checkbox("Enable", cfg.enabled)
    if cfg.enabled ~= previousEnabled then
        Settings.SaveBool("trace_enabled", cfg.enabled)
    end

    local previousVisible = cfg.visible_only
    cfg.visible_only = ImGui.Checkbox("Visible only", cfg.visible_only)
    if cfg.visible_only ~= previousVisible then
        Settings.SaveBool("trace_visible_only", cfg.visible_only)
    end

    local previousPredict = cfg.predict_ms
    cfg.predict_ms = ImGui.Slider("Prediction (ms)", cfg.predict_ms, 0, 500)
    if cfg.predict_ms ~= previousPredict then
        Settings.SaveInt("trace_predict_ms", cfg.predict_ms)
    end

    local previousDistance = cfg.max_distance
    cfg.max_distance = ImGui.Slider("Max distance", cfg.max_distance, 100, 8000)
    if cfg.max_distance ~= previousDistance then
        Settings.SaveInt("trace_max_distance", cfg.max_distance)
    end

    local localVelocity = LocalPlayer.GetVelocity()
    ImGui.Text(string.format("Local speed: %.0f u/s", localVelocity.Length()))
end

local function on_background_render()
    if not cfg.enabled or not LocalPlayer.IsAlive() or not LocalPlayer.IsInGame() then
        return
    end

    local localIndex = LocalPlayer.GetIndex()
    local eye = LocalPlayer.GetEyePosition()
    local seconds = cfg.predict_ms / 1000.0
    local white = ImColor(255, 255, 255, 255)
    local visibleColor = ImColor(120, 255, 140, 255)
    local occludedColor = ImColor(255, 105, 180, 255)

    for i = 1, 31 do
        if i ~= localIndex and Player.IsAlive(i) and not Player.IsSpectator(i) then
            local distance = Player.GetActualDistance(i)

            if distance > 0 and distance <= cfg.max_distance then
                local origin = Player.PredictOrigin(i, seconds)
                local feet = Vector(origin.x, origin.y, origin.z - 36)
                local head = Vector(origin.x, origin.y, origin.z + 36)

                -- Trace to the enemy head while ignoring the target itself;
                -- a wall or another player blocks the line when fraction < 1.
                local trace = Trace.Line(eye, head, i, PM_GLASS_IGNORE)
                local visible = trace.fraction >= 0.999 and not trace.startsolid

                if not cfg.visible_only or visible then
                    if Game.WorldToScreen(feet) then
                        local feetScreen = Game.GameGetLastConvertedToScreenVector()

                        if Game.WorldToScreen(head) then
                            local headScreen = Game.GameGetLastConvertedToScreenVector()
                            local height = math.abs(feetScreen.y - headScreen.y)

                            if height >= 2 then
                                local width = height * 0.45
                                local centerX = (feetScreen.x + headScreen.x) / 2
                                local color = visible and visibleColor or occludedColor

                                Render.AddRect(
                                    ImVec2(centerX - width / 2, headScreen.y),
                                    ImVec2(centerX + width / 2, feetScreen.y),
                                    color, 0, 0, 1)

                                Render.AddText(
                                    ImVec2(centerX + width / 2 + 4, headScreen.y),
                                    white,
                                    string.format("%s  %.0f", Player.GetName(i), distance))
                            end
                        end
                    end
                end
            end
        end
    end
end

Hooks.Register(SAKURA_MENU_RENDER, on_menu_render)
Hooks.Register(SAKURA_BACKGROUND_RENDER, on_background_render)
Log.Console("Trace prediction script loaded")
