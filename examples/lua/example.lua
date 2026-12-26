--[[
    Sakura Lua example script
    ------------------------------------------------------------------
    Copy this file into:  <sakura dir>\scripts\example.lua
    (the scripts folder next to sakura.dll / sakura.exe)

    It demonstrates:
      * a settings window in the menu's Scripts tab (SAKURA_MENU_RENDER)
      * a player ESP drawn on the background overlay (SAKURA_BACKGROUND_RENDER)
      * a simple bunnyhop in CreateMove (SAKURA_CLIENT_MOVE)
      * reacting to death / new round / damage / sound init messages
      * persisting settings with the Settings namespace
    ------------------------------------------------------------------
]]

-- in_buttons.h: IN_ATTACK = 1, IN_JUMP = 2, IN_DUCK = 4, ...
local IN_JUMP = 2

-- Script settings. Every script runs in its own lua_State, and values
-- persisted through Settings.* live in scripts\settings\<script>.ini.
local cfg =
{
    esp =
    {
        enabled = true,
        names = true,
        max_distance = 3000, -- units (Player.GetActualDistance returns units)
        color = ImColor(255, 105, 180, 255),
    },
    bhop =
    {
        enabled = false,
    },
}

-- Persisted settings live in <sakura dir>\scripts\settings\<script>.ini
cfg.esp.enabled = Settings.LoadBool("esp_enabled", cfg.esp.enabled)
cfg.esp.names = Settings.LoadBool("esp_names", cfg.esp.names)
cfg.esp.max_distance = Settings.LoadInt("esp_max_distance", cfg.esp.max_distance)
cfg.bhop.enabled = Settings.LoadBool("bhop_enabled", cfg.bhop.enabled)

local killSound = nil
local roundDamage = 0

-- ==================================================================
-- Menu tab: rendered inside Scripts -> example.lua in the menu.
-- ==================================================================
local function on_menu_render()
    -- this callback is rendered inside the Scripts tab, so draw inline
    -- (ImGui.Window would create a second floating window)
    ImGui.Text("Example script settings")

    local previousEspEnabled = cfg.esp.enabled
    cfg.esp.enabled = ImGui.Checkbox("Player ESP", cfg.esp.enabled)

    if cfg.esp.enabled ~= previousEspEnabled then
        Settings.SaveBool("esp_enabled", cfg.esp.enabled)
    end

    if cfg.esp.enabled then
        ImGui.SameLine()

        local previousNames = cfg.esp.names
        cfg.esp.names = ImGui.Checkbox("Names", cfg.esp.names)

        if cfg.esp.names ~= previousNames then
            Settings.SaveBool("esp_names", cfg.esp.names)
        end

        local previousMaxDistance = cfg.esp.max_distance
        cfg.esp.max_distance = ImGui.Slider("Max distance", cfg.esp.max_distance, 0, 8000)

        if cfg.esp.max_distance ~= previousMaxDistance then
            Settings.SaveInt("esp_max_distance", cfg.esp.max_distance)
        end

        cfg.esp.color = ImGui.Color("Box color", cfg.esp.color)
    end

    local previousBhop = cfg.bhop.enabled
    cfg.bhop.enabled = ImGui.Checkbox("Bunnyhop", cfg.bhop.enabled)

    if cfg.bhop.enabled ~= previousBhop then
        Settings.SaveBool("bhop_enabled", cfg.bhop.enabled)
    end
end

-- ==================================================================
-- Background overlay: runs every frame while visuals are drawn.
-- ==================================================================
local function on_background_render()
    if not cfg.esp.enabled or not LocalPlayer.IsInGame() then
        return
    end

    local localIndex = LocalPlayer.GetIndex()
    local color = cfg.esp.color
    local white = ImColor(255, 255, 255, 255)

    -- indexes are 1-based; the API is valid for 1..31
    for i = 1, 31 do
        if i ~= localIndex and Player.IsAlive(i) then
            local distance = Player.GetActualDistance(i)

            if distance > 0 and distance <= cfg.esp.max_distance then
                local origin = Player.GetOrigin(i)

                -- player origin is the center of the hull (36 units to each end)
                local feet = Vector(origin.x, origin.y, origin.z - 36)
                local head = Vector(origin.x, origin.y, origin.z + 36)

                if Game.WorldToScreen(feet) then
                    local feetScreen = Game.GameGetLastConvertedToScreenVector()

                    if Game.WorldToScreen(head) then
                        local headScreen = Game.GameGetLastConvertedToScreenVector()

                        local height = math.abs(feetScreen.y - headScreen.y)

                        if height >= 2 then
                            local width = height * 0.45
                            local centerX = (feetScreen.x + headScreen.x) / 2

                            Render.AddRect(ImVec2(centerX - width / 2, headScreen.y),
                                ImVec2(centerX + width / 2, feetScreen.y), color, 0, 0, 1)

                            if cfg.esp.names then
                                Render.AddText(ImVec2(centerX + width / 2 + 4, headScreen.y),
                                    white, Player.GetName(i))
                            end
                        end
                    end
                end
            end
        end
    end
end

-- ==================================================================
-- CreateMove: runs before the command is sent to the server.
-- ==================================================================
local function on_client_move(frametime, cmd, active)
    if not cfg.bhop.enabled or not LocalPlayer.IsAlive() then
        return
    end

    -- require the jump key to be held
    if not LocalPlayer.CheckButton(cmd, IN_JUMP) then
        return
    end

    -- GoldSrc only jumps on a fresh press (it checks oldbuttons), so the
    -- button has to be released while in air and pressed again on ground.
    LocalPlayer.ReleaseButton(cmd, IN_JUMP)

    if LocalPlayer.CheckFlag(FL_ONGROUND) then
        LocalPlayer.PressButton(cmd, IN_JUMP)
    end
end

-- ==================================================================
-- Game messages
-- ==================================================================
local function on_death_message(killer, victim, headshot)
    if killer == LocalPlayer.GetIndex() and victim > 0 then
        Notify.Create("You killed " .. Player.GetName(victim), 3)

        if killSound then
            Game.PlaySound(killSound, 1.0)
        end
    end
end

local function on_new_round()
    roundDamage = 0
end

local function on_damage(damage)
    roundDamage = roundDamage + damage
end

local function on_init_sound()
    -- Optional: load a custom sound once BASS is initialized.
    -- The file is relative to the sakura directory and must exist.
    -- killSound = Game.LoadSound("assets/example_kill.wav")
end

-- ==================================================================
-- Register the callbacks
-- ==================================================================
Hooks.Register(SAKURA_MENU_RENDER, on_menu_render)
Hooks.Register(SAKURA_BACKGROUND_RENDER, on_background_render)
Hooks.Register(SAKURA_CLIENT_MOVE, on_client_move)
Hooks.Register(SAKURA_DEATH_MESSAGE, on_death_message)
Hooks.Register(SAKURA_NEWROUND_MESSAGE, on_new_round)
Hooks.Register(SAKURA_SELFDAMAGE_MESSAGE, on_damage)
Hooks.Register(SAKURA_SOUND_INIT, on_init_sound)

Log.Console("Example script loaded")
