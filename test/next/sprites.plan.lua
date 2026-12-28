-- What the sprites show, for sprites.py: the bytes that went to the pattern port and
-- the attributes, beside the things that the rules ask for.
local k = ...
local level = tonumber(os.getenv("MOLE_LEVEL") or "0")
local patterns, attributes, slot, at, part = {}, {}, 0, 0, 0
for i = 0, 16383 do patterns[i] = 0 end
for i = 0, 511 do attributes[i] = 0 end
slot_tap = k.ports:install_write_tap(0x303B, 0x303B, "slot", function(a, v) at = (v & 63) * 256 + (v & 128); slot = (v & 127) * 4 end)
pattern_tap = k.ports:install_write_tap(0x0000, 0xffff, "patterns", function(a, v)
    local p = a & 0xff
    if p == 0x5b then patterns[at & 16383] = v; at = at + 1
    elseif p == 0x57 then attributes[slot & 511] = v; slot = slot + 1 end
end)
k.play(level)
local out, n = {}, 0
local sets = { "X", "XO", "XO0", "X0", "Z0", "0", "XO0" }
math.randomseed(level + 7)
for i = 1, 40 do
    k.st("energy", 18)
    if i % 8 == 0 then k.st("special", i // 8 % 4); k.st("special_time", 200); k.st("gun", 1 + i // 16) end
    k.keys(sets[math.random(#sets)]); k.wait(math.random(8, 25))
    -- the last frame of a pass: what shows is what the rules asked for
    local t = {}
    for j = 0, 7 do
        local o = j * k.layout["thing.size"] + k.layout["thing.shown"]
        t[#t + 1] = k.bytes("things", 2, o)
    end
    for j = 0, 127 do t[#t + 1] = string.char(attributes[j]) end
    local b = {}
    for j = 0, 16383 do b[#b + 1] = string.char(patterns[j]) end
    out[#out + 1] = table.concat(t) .. table.concat(b)
    n = n + 1
end
k.keys()
k.write("sprites.bin", table.concat(out))
k.say("level %d: %d moments", level, n)
