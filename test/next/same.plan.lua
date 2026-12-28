-- Writes what the rules get and what they make of it, for same.py: in each pass the
-- controls and the random numbers, then the state and the things.
local k = ...
local level = tonumber(os.getenv("MOLE_LEVEL") or "0")
local out, passes = {}, 0
k.play(level)
local function bytes(a, n) local t = {}; for i = 0, n - 1 do t[#t + 1] = string.char(k.memory:read_u8(a + i)) end; return table.concat(t) end
local st, things = k.at.st, k.at.things
local L = k.layout
local first = bytes(st, L["st.size"]) .. bytes(things, 8 * L["thing.size"]) .. k.bytes("cells", 1408)
start_tap = k.memory:install_read_tap(k.at.rules_do, k.at.rules_do, "in", function()
    if k.pc() == k.at.rules_do then
        out[#out + 1] = string.char(k.get("controls"), k.get("smart_key"))
        passes = passes + 1
    end
end)
-- the state at the entry of the pass and at the first call of the view after it
seed_tap = k.memory:install_write_tap(k.at.sound_asks, k.at.sound_asks, "seed", function(a, v)
    if v == 0 and #out % 2 == 1 then
        local o = L["st.seed0"]; out[#out] = out[#out] .. bytes(st + o, 6)
    end
end)
end_tap = k.memory:install_read_tap(k.at.view_do, k.at.view_do, "out", function()
    if k.pc() == k.at.view_do and #out % 2 == 1 and #out[#out] == 8 then
        out[#out + 1] = bytes(st, L["st.size"]) .. bytes(things, 8 * L["thing.size"])
    end
end)
math.randomseed(level + 1)
local sets = { "X", "X", "XO", "XO0", "X0", "Z", "ZO", "K", "0", "" }
while passes < 260 do k.keys(sets[math.random(#sets)]); k.wait(math.random(5, 40)) end
k.keys()
if #out % 2 == 1 then out[#out] = nil end
k.write("same.bin", first .. table.concat(out))
k.say("level %d: %d passes written", level, #out // 2)
