--[[
    Sakura Lua example: name stealer
    Copy this file into:  <sakura dir>\scripts\name_stealer.lua

    Picks a random player name from the server and changes your name to it.
    Options are persisted in:
      <sakura dir>\scripts\settings\name_stealer.lua.ini
]]

local cfg = {
    enabled = false,
    interval_seconds = 5,
    ignore_spectators = false,
}

cfg.enabled = Settings.LoadBool("name_enabled", cfg.enabled)
cfg.interval_seconds = Settings.LoadInt("name_interval", cfg.interval_seconds)
cfg.ignore_spectators = Settings.LoadBool("name_ignore_specs", cfg.ignore_spectators)
if cfg.interval_seconds < 1 then
    cfg.interval_seconds = 1
end

local lastSteal = 0

local function on_menu_render()
    ImGui.Text("Name stealer")

    local previousEnabled = cfg.enabled
    cfg.enabled = ImGui.Checkbox("Enable", cfg.enabled)
    if cfg.enabled ~= previousEnabled then
        Settings.SaveBool("name_enabled", cfg.enabled)
    end

    local previousSpecs = cfg.ignore_spectators
    cfg.ignore_spectators = ImGui.Checkbox("Ignore spectators", cfg.ignore_spectators)
    if cfg.ignore_spectators ~= previousSpecs then
        Settings.SaveBool("name_ignore_specs", cfg.ignore_spectators)
    end

    local previousInterval = cfg.interval_seconds
    cfg.interval_seconds = ImGui.Slider("Time between steal (seconds)", cfg.interval_seconds, 1, 60)
    if cfg.interval_seconds ~= previousInterval then
        Settings.SaveInt("name_interval", cfg.interval_seconds)
    end
end

local function on_client_move(frametime, cmd, active)
    if not cfg.enabled then
        return
    end

    local now = Game.GetTime()
    if now - lastSteal < cfg.interval_seconds * 1000 then
        return
    end

    local localIndex = LocalPlayer.GetIndex()
    local names = {}

    for i = 1, 31 do
        if i ~= localIndex then
            local name = Player.GetName(i)
            local team = Player.GetTeam(i)
            local validTeam = (not cfg.ignore_spectators) or team == TEAM_TT or team == TEAM_CT

            if validTeam and name and #name > 1 and name ~= "Unknown" then
                names[#names + 1] = name
            end
        end
    end

    if #names == 0 then
        return
    end

    local stolen = names[math.random(#names)]
    lastSteal = now
    Game.ExecuteCommand('name "' .. stolen .. '"')
end

Hooks.Register(SAKURA_MENU_RENDER, on_menu_render)
Hooks.Register(SAKURA_CLIENT_MOVE, on_client_move)
Log.Console("Name stealer script loaded")
