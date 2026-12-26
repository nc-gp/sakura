--[[
    Key handling example.

    Copy to: <sakura dir>\scripts\keybind_handler.lua
    Press F8 to toggle the script state; F9 logs the local player's position.
]]

local cfg =
{
    enabled = false,
    toggle_key = K_F8,
    info_key = K_F9,
}

cfg.enabled = Settings.LoadBool("enabled", cfg.enabled)
cfg.toggle_key = Settings.LoadFloat("toggle_key", cfg.toggle_key)
cfg.info_key = Settings.LoadFloat("info_key", cfg.info_key)

local function on_key(down, keynum)
    if not down then
        return
    end

    if keynum == cfg.toggle_key then
        cfg.enabled = not cfg.enabled
        Settings.SaveBool("enabled", cfg.enabled)
        Notify.Create("Lua feature " .. (cfg.enabled and "enabled" or "disabled"), 2)
    elseif keynum == cfg.info_key then
        local origin = LocalPlayer.GetOrigin()
        Log.Console(string.format("Local position: %.1f %.1f %.1f", origin.x, origin.y, origin.z))
    end
end

Hooks.Register(SAKURA_CLIENT_BIND, on_key)
