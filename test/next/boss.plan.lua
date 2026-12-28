-- Pictures of the last monster of a level, and its end by the player's laser.
local k = ...
local level = tonumber(os.getenv("MOLE_LEVEL") or "0")
local ways = { [0] = 22, 29, 17, 20, 28 }
k.play(level)
local function word(f, v) k.st(f, v & 255); k.st(f, v >> 8, 1) end
-- he goes through the last way out: the rules bring him to the monster's place
local r = k.page(50, 8, 0xB282 - 0xAC00 + ways[level] * 8)
local column = (r:byte(2) | r:byte(3) << 8) * 4
local pos = math.max(0, column - 12)
local x = (column - pos) * 8 + 0x16 + 8
word("pos", pos); word("limit", pos)
k.thing(0, "x", x & 255); k.put("things", x >> 8, k.layout["thing.x"] + 1); k.thing(0, "y", r:byte(1) == 1 and 0xE1 or 2)
k.wait(20); k.say("level %d: he is at column %d", level, k.word("st"))
local seen, n = false, 0
for i = 1, 60 do
    k.st("energy", 18); k.keys(i % 5 == 0 and "XO" or "X"); k.wait(12)
    if k.st("boss") > 0 then seen = true; break end
end
k.keys(); k.check("the monster comes", seen)
for i = 1, 3 do k.wait(60); k.st("energy", 18); k.snap("boss" .. i) end
-- the best laser, always ready
for i = 1, level == 0 and 900 or 260 do
    k.st("energy", 18); k.st("special", 3); k.st("special_time", 200); k.st("gun", 3)
    local px, bx = k.thing(0, "x"), k.thing(2, "x")
    k.keys((px < bx and "X" or "Z") .. (i % 3 == 0 and "O" or "") .. "0"); k.wait(8)
    if i == 40 then k.snap("fight") end
    if k.st("boss_dead") ~= 0 then n = i; break end
end
k.keys()
k.say("strength left %d, dead %d after %d", k.st("boss_hp"), k.st("boss_dead"), n)
k.wait(6); k.snap("end")
k.check("the level is won", k.st("boss_dead") ~= 0 and k.st("won", nil, level) == 1)
