-- A probe that plays a scene. BATMAN_STAGE has steps, with semicolons between them. T is in seconds:
--   T down KEY    T up KEY     a key of the keyboard
--   T tap KEY                  0.2 seconds of it
--   T room LEVEL CELL X        the next pass starts in that room, at x
--   T poke NAME+OFFSET VALUE   a byte of a variable, by its name in the link map
--   T print NAME+OFFSET COUNT  bytes of a variable, to the log
--   T mem PAGE OFFSET COUNT    bytes of an 8K page, to the log
--   T pc                       where the program is, its stack and its pages
--   T log SECONDS              a line for each new picture: passes, pictures, room, place
--   T sixty                    60 Hz from now on. The game looks once, at its start
local m = manager.machine
local mem = m.devices[":maincpu"].spaces["program"]
local at, keys, steps = {}, {}, {}
for l in io.lines(os.getenv("BATMAN_MAP")) do
    local n, a = l:match("^_([%w_]+)%s+= %$(%x+) ;")
    if n then at[n] = tonumber(a, 16) end
end
for _, p in pairs(m.ioport.ports) do for n, f in pairs(p.fields) do keys[n] = f end end
local function key(k, v)
    for n, f in pairs(keys) do
        if n:lower() == k:lower() or n:lower():match("^" .. k:lower() .. "%s") then f:set_value(v) end
    end
end
for s in os.getenv("BATMAN_STAGE"):gmatch("[^;]+") do
    local w = {}
    for x in s:gmatch("%S+") do w[#w + 1] = x end
    if w[2] == "tap" then
        steps[#steps + 1] = { w[1], "down", w[3] }
        steps[#steps + 1] = { tostring(tonumber(w[1]) + 0.2), "up", w[3] }
    elseif w[1] then steps[#steps + 1] = w end
end
table.sort(steps, function(a, b) return tonumber(a[1]) < tonumber(b[1]) end)
local function where(x)
    local n, o = x:match("^([%w_]+)%+?(%d*)$")
    return at[n] + (tonumber(o) or 0)
end
local pinesy = ...
local logging, last = 0, -1
STAGE = emu.add_machine_frame_notifier(function()
    local t = m.time:as_double()
    while steps[1] and t >= tonumber(steps[1][1]) do
        local w = table.remove(steps, 1)
        local v = tonumber(w[3])
        if w[2] == "down" then key(w[3], 1)
        elseif w[2] == "up" then key(w[3], 0)
        elseif w[2] == "room" then
            mem:write_u8(at.test_level, v) mem:write_u8(at.test_cell, tonumber(w[4])) mem:write_u8(at.test_x, tonumber(w[5] or "64")) mem:write_u8(at.test_go, 1)
        elseif w[2] == "poke" then mem:write_u8(where(w[3]), tonumber(w[4]))
        elseif w[2] == "print" or w[2] == "mem" then
            local o, s = {}
            if w[2] == "mem" then s = pinesy.ram_read(0x40000 + v * 0x2000 + tonumber(w[4]), tonumber(w[5])) end
            for i = 0, tonumber(w[#w]) - 1 do o[#o + 1] = string.format("%02x", s and s:byte(i + 1) or mem:read_u8(where(w[3]) + i)) end
            print("harness: stage " .. w[1] .. " " .. w[3] .. " " .. table.concat(o, " "))
        elseif w[2] == "pc" then
            local c, o = m.devices[":maincpu"].state, {}
            for i = 0, 9 do o[#o + 1] = string.format("%04x", mem:read_u16((c["SP"].value + 2 * i) & 0xFFFF)) end
            local r = {}
            for i = 0, 7 do io_ = m.devices[":maincpu"].spaces["io"]; io_:write_u8(0x243B, 0x50 + i); r[#r + 1] = string.format("%02x", io_:read_u8(0x253B)) end
            print(string.format("harness: stage %s pc %04x sp %04x: %s mmu %s frames %02x", w[1], c["PC"].value, c["SP"].value, table.concat(o, " "), table.concat(r, " "), mem:read_u8(at.frames)))
        elseif w[2] == "log" then logging = t + v
        elseif w[2] == "sixty" then
            local io_space = m.devices[":maincpu"].spaces["io"]
            io_space:write_u8(0x243B, 5)
            io_space:write_u8(0x253B, io_space:read_u8(0x253B) | 4)
        end
    end
    if t < logging then
        print(string.format("harness: log %.3f passes %d pictures %d room %d/%02x st %d at %02x,%02x pose %02x", t, mem:read_u16(at.passes_made),
            mem:read_u16(at.pictures_made), mem:read_u8(at.level), mem:read_u8(at.cell), mem:read_u8(at.st), mem:read_u8(at.man_x), mem:read_u8(at.man_y), mem:read_u8(at.man_pose)))
    end
end)
