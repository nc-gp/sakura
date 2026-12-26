--[[
    Floating ImGui window example.

    Copy to: <sakura dir>\scripts\menu_window.lua
    Open the in-game menu, go to Misc -> Config -> Reload Lua, then look for
    the "Sakura Lua Window" window.
]]

local cfg =
{
    enabled = true,
    delay = 3,
    toggle_key = K_F8,
}

-- Loaded before the script chunk runs; missing keys use the defaults above.
cfg.enabled = Settings.LoadBool("enabled", cfg.enabled)
cfg.delay = Settings.LoadInt("delay", cfg.delay)
cfg.toggle_key = Settings.LoadFloat("toggle_key", cfg.toggle_key)

local function draw_window()
    ImGui.Window("Sakura Lua Window", ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoCollapse, function()
        ImGui.Text("Floating window example")

        local previousEnabled = cfg.enabled
        cfg.enabled = ImGui.Checkbox("Enabled", cfg.enabled)
        if cfg.enabled ~= previousEnabled then
            Settings.SaveBool("enabled", cfg.enabled)
        end

        local previousDelay = cfg.delay
        cfg.delay = ImGui.Slider("Delay (ticks)", cfg.delay, 0, 10)
        if cfg.delay ~= previousDelay then
            Settings.SaveInt("delay", cfg.delay)
        end

        local previousKey = cfg.toggle_key
        cfg.toggle_key = ImGui.KeyBind("Toggle key", cfg.toggle_key)
        if cfg.toggle_key ~= previousKey then
            Settings.SaveFloat("toggle_key", cfg.toggle_key)
        end

        if ImGui.Button("Notify") then
            Notify.Create("Lua window button pressed", 2)
        end

        ImGui.SameLine()
        ImGui.Text(cfg.enabled and "State: on" or "State: off")
    end)
end

Hooks.Register(SAKURA_WINDOW_RENDER, draw_window)
