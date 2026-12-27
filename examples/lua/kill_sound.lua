--[[
    Sakura Lua example: kill sound
    Copy this file into:  <sakura dir>\scripts\kill_sound.lua

    Put your sound file at:
      <sakura dir>\assets\sounds\kill.wav

    Then press Reload Lua in Sakura -> Lua.
    If you want a different filename, edit SOUND_FILE below.
    Sound files are loaded relative to the Sakura folder.
]]

local SOUND_FILE = "assets/sounds/kill.wav"
local killSound = nil

local function on_init_sound()
    killSound = Game.LoadSound(SOUND_FILE)
end

local function on_death_message(killer, victim, headshot)
    if killer ~= LocalPlayer.GetIndex() or victim <= 0 then
        return
    end

    if killSound and killSound ~= 0 then
        Game.PlaySound(killSound, 1.0)
    end
end

Hooks.Register(SAKURA_SOUND_INIT, on_init_sound)
Hooks.Register(SAKURA_DEATH_MESSAGE, on_death_message)
Log.Console("Kill sound script loaded")
