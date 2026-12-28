-- The way through the whole program: pause, the smart bomb, the shop, quit, the end
-- of a game, all levels, the ending, and the title again.
local k = ...
local function state() return k.st("level"), k.word("st") end
local function on_title() return k.get("sound_on") == 1 and k.get("ay_playing") ~= 0 end
local function playing(n) return k.get("loaded") == n and k.thing(0, "flags") & 1 == 1 and k.word("st", k.layout["st.limit"]) ~= 0 end
local function text(row, col, n)        -- tile numbers of a text on the tilemap, page 11
    local s = k.page(11, n * 2, ((row + 4) * 40 + col + 4) * 2)
    local t = {}
    for i = 1, n do local c = s:byte(i * 2 - 1); t[i] = c == 0 and " " or string.char(c < 21 and c + 0x27 or c + 0x2C) end
    return table.concat(t)
end
-- a text of the original, by its address, from the program that the game loaded
local function theirs(a)
    local t, at = {}, a - 0x5E00
    repeat
        local c = k.page(60 + (at >> 13), 1, at & 0x1FFF):byte()
        t[#t + 1] = string.char(c & 127); at = at + 1
    until c > 127
    return table.concat(t)
end
local function shows(row, col, a) local t = theirs(a); return text(row, col, #t) == t end
local function level_name(n) return shows(11, 12, 0xD52B + n * 8) end
k.title(); k.snap("title")
k.check("the texts of the title", shows(8, 9, 0xC814), text(8, 9, 12))
k.tap("2", 10); k.wait(10); k.check("Kempston", k.get("control") == 1); k.tap("1", 10); k.wait(10)
k.tap("0", 8); k.wait(40); k.snap("choose")
k.check("the choice", shows(8, 9, 0xD51E) and level_name(0), text(11, 12, 8))
k.tap("X", 8); k.wait(20); k.check("the next level", k.st("level") == 1 and level_name(1), text(11, 12, 8))
k.tap("Z", 8); k.wait(20); k.check("back", k.st("level") == 0)
k.tap("0", 8); k.till(function() return playing(0) end, 3000, "the first level"); k.wait(30)
-- pause: nothing moves
k.tap("e", 8); k.wait(20)
local a = k.bytes("things", 8 * k.layout["thing.size"]); k.wait(60)
k.check("the pause", a == k.bytes("things", 8 * k.layout["thing.size"]) and shows(23, 0, 0xCD52), text(23, 0, 10)); k.snap("pause")
k.tap("e", 8); k.wait(30); k.check("it goes on", a ~= k.bytes("things", 8 * k.layout["thing.size"]) and not shows(23, 0, 0xCD52))
-- the smart bomb
k.check("a smart bomb", k.st("bomb") == 1); k.tap("s", 12); k.wait(12); k.check("it is gone", k.st("bomb") == 0); k.snap("bomb")
-- the shop, by the state that the door sets
k.st("money", 200); k.st("shop", 0xff); k.wait(40); k.snap("shop")
k.check("in the shop", k.st("shop") == 0x7f)
local item, before
for _ = 1, 90 do k.keys(_ % 30 < 22 and "X" or "XO"); k.wait(4); if k.st("shop_item") ~= 0 and k.st("shop_price") ~= 0 and k.st("shop_price") <= 200 then item = k.st("shop_item"); break end end
k.keys(); k.wait(4); k.snap("item")
if item then before = k.st("money"); k.tap("0", 10); k.wait(10); k.check("he buys thing " .. item, k.st("money") < before, before .. " to " .. k.st("money"))
else k.say("no thing to buy was found on the way") end
-- the end of a game, with a score
k.st("shop", 0); k.st("energy", 0); k.st("life", 0); k.st("dead", 0xff)
k.till(function() return shows(10, 11, 0xCD19) end, 600, "the end of the game"); k.snap("over"); k.wait(20)
k.st("score", 57, 0); k.st("score", 48, 1); k.st("score", 0, 2)     -- 12345
k.tap("0", 8); k.title(); k.wait(20); k.check("the last score", text(15, 18, 6) == "012345", text(15, 18, 6))
-- quit
k.tap("0", 8); k.wait(40); k.tap("0", 8); k.till(function() return playing(0) end, 3000, "the first level again"); k.wait(30)
k.tap("Q", 10); k.till(on_title, 1500, "the title after Q"); k.wait(30)
-- all levels
k.tap("0", 8)
for n = 0, 4 do
    k.wait(60)
    k.till(function() return shows(8, 9, 0xD51E) end, 1500, "the choice for level " .. n); k.wait(20)
    local l = k.st("level")
    k.check("level " .. n .. " is offered", l == n and level_name(n), text(11, 12, 8))
    k.tap("0", 8); k.till(function() return playing(n) and k.st("boss_dead") == 0 end, 3000, "level " .. n); k.wait(40); k.snap("level" .. n)
    k.st("won", 1, n)
    for i = 1, 7 do k.thing(i, "flags", 0) end
    k.st("boss_dead", 0xff)
    for _ = 1, 8 do for i = 1, 7 do k.thing(i, "flags", 0) end k.wait(1) end
end
k.till(function() return shows(6, 8, 0xD679) end, 1500, "the ending"); k.snap("ending")
k.check("the ending", shows(12, 8, 0xD6B2), text(12, 8, 14))
k.wait(1450); k.tap("X", 10)
k.till(on_title, 1500, "the title after the ending")
