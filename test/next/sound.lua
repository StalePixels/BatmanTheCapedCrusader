-- A probe like stage.lua, which it loads, that also writes each change of the AY to the log:
-- "harness: log ay T REGISTER VALUE".
local pinesy = ...
local m = manager.machine
local io_space = m.devices[":maincpu"].spaces["io"]
local reg, last = 0, {}
AY = io_space:install_write_tap(0x0000, 0xFFFF, "ay", function(offset, data)
    if offset == 0xFFFD then reg = data
    elseif offset == 0xBFFD and last[reg] ~= data then
        last[reg] = data
        local t = m.time:as_double()
        if t > 12 then print(string.format("harness: log ay %.3f %d %d", t, reg, data)) end
    end
end)
loadfile(os.getenv("BATMAN_STEPS"))(pinesy)
