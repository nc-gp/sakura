--[[
    Sakura Lua example: chat spammer
    Copy this file into:  <sakura dir>\scripts\chat_spammer.lua

    The interval and enabled state are persisted in:
      <sakura dir>\scripts\settings\chat_spammer.lua.ini

    Edit the message below to change what gets sent.
]]

local MESSAGE = "Sakura on top!"

local cfg = {
    enabled = false,
    interval_seconds = 5,
}

cfg.enabled = Settings.LoadBool("chat_enabled", cfg.enabled)
cfg.interval_seconds = Settings.LoadInt("chat_interval", cfg.interval_seconds)
if cfg.interval_seconds < 1 then
    cfg.interval_seconds = 1
end

local lastSent = 0

local function on_menu_render()
    ImGui.Text("Chat spammer")

    local previousEnabled = cfg.enabled
    cfg.enabled = ImGui.Checkbox("Enable", cfg.enabled)
    if cfg.enabled ~= previousEnabled then
        Settings.SaveBool("chat_enabled", cfg.enabled)
    end

    local previousInterval = cfg.interval_seconds
    cfg.interval_seconds = ImGui.Slider("Interval (seconds)", cfg.interval_seconds, 1, 60)
    if cfg.interval_seconds ~= previousInterval then
        Settings.SaveInt("chat_interval", cfg.interval_seconds)
    end

    ImGui.Text("Message: " .. MESSAGE)
end

local function on_client_move(frametime, cmd, active)
    if not cfg.enabled then
        return
    end

    local now = Game.GetTime()
    if now - lastSent < cfg.interval_seconds * 1000 then
        return
    end

    lastSent = now
    Game.ExecuteCommand('say "' .. MESSAGE .. '"')
end

Hooks.Register(SAKURA_MENU_RENDER, on_menu_render)
Hooks.Register(SAKURA_CLIENT_MOVE, on_client_move)
Log.Console("Chat spammer script loaded")
