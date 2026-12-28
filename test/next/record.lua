-- A probe: goes to the game in part BATMAN_PART, plays with keys by chance from BATMAN_SEED,
-- and writes the state after each pass to the log: "harness: log pass N WHERE STATE TABLES".
-- Every 40 passes the game goes to another room.
local m = manager.machine
local mem = m.devices[":maincpu"].spaces["program"]
local at, keys, names = {}, {}, {}
for l in io.lines(os.getenv("BATMAN_MAP")) do
    local n, a = l:match("^_([%w_]+)%s+= %$(%x+) ;")
    if n then at[n] = tonumber(a, 16) end
end
for l in io.lines(os.getenv("BATMAN_NAMES")) do
    local n, k = l:match("^(%S+) (%d+)$")
    names[#names + 1] = { at[n] or error("no " .. n), tonumber(k) }
end
for _, p in pairs(m.ioport.ports) do for n, f in pairs(p.fields) do keys[n] = f end end
local function key(k, v)
    for n, f in pairs(keys) do if n:lower() == k or n:lower():match("^" .. k .. "%s") then f:set_value(v) end end
end
local pinesy = ...
local part, seed = os.getenv("BATMAN_PART"), tonumber(os.getenv("BATMAN_SEED"))
local rooms = {}
for l, c in os.getenv("BATMAN_ROOMS"):gmatch("(%d+),(%d+)") do rooms[#rooms + 1] = { tonumber(l), tonumber(c) } end
math.randomseed(seed)
local start = { { 12.2, "a" }, { 13.2, part }, { 19, "a" }, { 20, "1" } }
local last, held, left = 0, {}, 0
local ways = { "p", "p", "o", "o", "q", "a", "qp", "qo", "ap", "ao", "mp", "mo", "map", "mao", "mqp", "mqo", "", "q", "a" }
REC = emu.add_machine_frame_notifier(function()
    local t = m.time:as_double()
    if t < 21 then
        local down = {}
        for _, s in ipairs(start) do down[s[2]] = down[s[2]] or t >= s[1] and t < s[1] + 0.2 end
        for k, d in pairs(down) do key(k, d and 1 or 0) end
        return
    end
    left = left - 1
    if left < 0 then
        for _, k in ipairs({ "q", "a", "o", "p", "m" }) do key(k, 0) end
        for k in ways[math.random(#ways)]:gmatch(".") do key(k, 1) end
        left = math.random(4, 40)
    end
    local n = mem:read_u16(at.passes_made)
    if n == last or mem:read_u8(at.playing) == 0 then return end
    last = n
    local o = {}
    for _, v in ipairs(names) do for i = 0, v[2] - 1 do o[#o + 1] = string.format("%02x", mem:read_u8(v[1] + i)) end end
    local s = pinesy.ram_read(0x40000 + 50 * 0x2000 + 0xE00, 0xD80)
    print("harness: log pass " .. n .. " " .. (mem:read_u8(at.test_go)) .. " " .. table.concat(o) .. " " .. s:gsub(".", function(c) return string.format("%02x", c:byte()) end))
    if n % 40 == 0 then
        local r = rooms[math.random(#rooms)]
        mem:write_u8(at.test_level, r[1]) mem:write_u8(at.test_cell, r[2]) mem:write_u8(at.test_x, 8 * math.random(2, 7)) mem:write_u8(at.test_go, 1)
        for i = 0, 3 do mem:write_u8(at.energy + i, 64) end
    end
end)
