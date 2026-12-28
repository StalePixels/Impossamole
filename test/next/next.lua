-- Runs in the Next, as a probe of pinesy-harness. It runs a plan: a Lua file that
-- presses keys and reads the program's variables, by the names in the link map.
--   MOLE_MAP   the link map of the NEX
--   MOLE_PLAN  the plan
--   MOLE_OUT   a folder for what the plan writes
-- A plan runs as a coroutine. What it can call is in `kit`.
local pinesy = ...
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem, ports = cpu.spaces["program"], cpu.spaces["io"]
local screen = m.screens[":screen"] or select(2, next(m.screens))
local ram = emu.item(m.devices[":ram"].items["0/m_pointer"])
local at, bank_of = {}, {}
for l in io.lines(os.getenv("MOLE_MAP")) do
    local n, a = l:match("^_(%w[%w_]*)%s+= %$(%x+)")
    if n then at[n] = tonumber(a, 16); bank_of[n] = tonumber(l:match(", BANK_(%d+),")) end
end
local held, sticks = {}, 0
local rows = { "cZXCV", "ASDFG", "QWERT", "12345", "09876", "POIUY", "eLKJH", "sSMNB" }
local kit
port_tap = ports:install_read_tap(0x00fe, 0xfffe, "keys", function(a, v)
    if a & 0xff ~= 0xfe then return end
    if kit.live then kit.keys(kit.live(m.time:as_double())) end
    local bits = 0
    for i = 0, 7 do
        if (a >> 8) & (1 << i) == 0 then bits = bits | (held[i] or 0) end
    end
    return (v | 0x1f) & ~bits
end)
stick_tap = ports:install_read_tap(0x001f, 0xff1f, "stick", function(a, v)
    if a & 0xff == 0x1f then return sticks end
end)
kit = {}
kit.live = false        -- a function of the time that gives the keys, at any point of a frame
function kit.keys(s)
    held = {}
    for c in (s or ""):gmatch(".") do
        for i, r in ipairs(rows) do
            local p = r:find(c, 1, true)
            if p then held[i - 1] = (held[i - 1] or 0) | (1 << (p - 1)) end
        end
    end
end
-- the bits of the joystick port: right 1, left 2, down 4, up 8, fire 16
function kit.stick(n) sticks = n end
-- a variable of a 16K bank is read from the RAM, so the bank need not be in place
local function place(n)
    local a = at[n] or error("no variable " .. n)
    if bank_of[n] then return bank_of[n] * 0x4000 + (a & 0x3fff), true end
    return a & 0xffff, false
end
function kit.bytes(n, len, o)
    local a, far = place(n)
    a = a + (o or 0)
    if far then return pinesy.ram_read(0x40000 + a, len) end
    local t = {}
    for i = 0, len - 1 do t[#t + 1] = string.char(mem:read_u8((a + i) & 0xffff)) end
    return table.concat(t)
end
function kit.get(n, o) return kit.bytes(n, 1, o):byte() end
function kit.word(n, o) local b = kit.bytes(n, 2, o); return b:byte(1) | b:byte(2) << 8 end
function kit.put(n, v, o)
    local a, far = place(n)
    if far then ram:write(0x40000 + a + (o or 0), v) return end
    mem:write_u8(a + (o or 0), v)
end
function kit.page(p, len, o) return pinesy.ram_read(0x40000 + p * 0x2000 + (o or 0), len) end
function kit.wait(n) for _ = 1, n or 1 do coroutine.yield() end end
function kit.till(f, n, what)
    for _ = 1, n or 3000 do if f() then return true end coroutine.yield() end
    print("harness: expect " .. (what or "a condition") .. " DIFFERENT never")
    error("stop")
end
function kit.tap(s, a, b) kit.keys(s); kit.wait(a or 6); kit.keys(); kit.wait(b or 6) end
function kit.snap(name) screen:snapshot(os.getenv("MOLE_OUT") .. "/" .. name .. ".png") end
function kit.write(name, s)
    local f = assert(io.open(os.getenv("MOLE_OUT") .. "/" .. name, "wb"))
    f:write(s); f:close()
end
function kit.say(...) print("harness: say " .. string.format(...)) end
function kit.check(what, ok, more) print("harness: expect " .. what .. (more and " " .. more or "") .. (ok and " MATCH" or " DIFFERENT")) end
-- a field of the state, or of thing n: kit.st("won", 1, 2) puts 1 in won[2]
local layout = {}
for f, a in os.getenv("MOLE_LAYOUT"):gmatch("(%S+)=(%d+)") do layout[f] = tonumber(a) end
function kit.st(f, v, i)
    local o = (layout["st." .. f] or error("no field " .. f)) + (i or 0)
    if v then kit.put("st", v, o) end
    return kit.get("st", o)
end
function kit.thing(n, f, v)
    local o = n * layout["thing.size"] + (layout["thing." .. f] or error("no field " .. f))
    if v then kit.put("things", v, o) end
    return kit.get("things", o)
end
kit.layout = layout
-- the level that the choice starts with
function kit.start_level(n) kit.st("level", n) end
-- from the start of the program to the first pass of a level
function kit.title() kit.till(function() return kit.get("sound_on") == 1 and kit.get("ay_playing") ~= 0 end, 3000, "the title"); kit.wait(20) end
function kit.play(n)
    kit.title(); kit.tap("0", 8); kit.wait(30)
    kit.start_level(n); kit.wait(2); kit.tap("0", 8)
    kit.till(function() return kit.get("loaded") == n and kit.get("things", 3) & 1 == 1 end, 3000, "the level")
    kit.wait(25)
end
kit.time = function() return m.time:as_double() end
kit.pc = function() return cpu.state["PC"].value end
kit.reg = function(n) return cpu.state[n].value end
kit.pinesy, kit.machine, kit.memory, kit.ports, kit.at, kit.bank_of = pinesy, m, mem, ports, at, bank_of
local plan = coroutine.create(function() assert(loadfile(os.getenv("MOLE_PLAN")))(kit) end)
frame_done = emu.add_machine_frame_notifier(function()
    if coroutine.status(plan) == "dead" then return end
    local ok, e = coroutine.resume(plan)
    if not ok then print("harness: expect plan DIFFERENT " .. tostring(e)) end
    if coroutine.status(plan) == "dead" then print("harness: say END"); m:exit() end
end)
