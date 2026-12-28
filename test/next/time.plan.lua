-- The frame rate in play: how many frames show a new picture, and whether the rules
-- keep their time. A pass has 3 or 4 fiftieths, a scroll 16.
local k = ...
local level = tonumber(os.getenv("MOLE_LEVEL") or "0")
-- MOLE_60=1: the display has 60 frames a second
if os.getenv("MOLE_60") then
    -- NextZXOS sets the display itself, so this is done when the program runs
    k.till(function() return k.time() > 8 and k.pc() >= 0x8000 and k.pc() < 0xC000 end, 1500, "the program")
    local old = k.ports:read_u8(0x243B)
    k.ports:write_u8(0x243B, 5); k.ports:write_u8(0x253B, k.ports:read_u8(0x253B) | 4); k.ports:write_u8(0x243B, old)
end
k.play(level)
local f1, s1 = k.get("frames"), k.time()
k.wait(100)
k.say("%.1f frames a second", ((k.get("frames") - f1) & 255) / (k.time() - s1))
local passes, shown, scrolls, longest, begin = 0, 0, 0, 0, nil
rules_tap = k.memory:install_read_tap(k.at.rules_do, k.at.rules_do, "rules", function()
    if k.pc() == k.at.rules_do then passes = passes + 1; begin = k.time() end
end)
view_tap = k.memory:install_read_tap(k.at.view_do, k.at.view_do, "view", function()
    if k.pc() ~= k.at.view_do then return end
    local sp = k.reg("SP")
    local what, a = k.memory:read_u8(sp + 2), k.memory:read_u8(sp + 3)
    if what == 5 then
        shown = shown + 1
        if begin then longest = math.max(longest, k.time() - begin); begin = nil end
        if k.get("view_steps") == 16 and a == 1 then scrolls = scrolls + 1 end
    end
end)
local t0, f0, frames, last = k.time(), k.get("ticks"), 0, k.get("ticks")
local function go(keys, n)
    k.keys(keys)
    for _ = 1, n do
        k.wait(1)
        local t = k.get("ticks")
        frames = frames + ((t - last) & 255); last = t
        k.put("st", 18, 7)                                      -- energy, to go on
    end
end
for _ = 1, 3 do go("X", 120); go("XO", 80); go("X0", 100); go("XO", 100); go("Z", 40) end
k.keys()
local want = (passes - scrolls) * 3.5 + scrolls * 16
k.say("level %d: %d passes, %d scrolls, %d of %d frames have a new picture (%.1f%%)", level, passes, scrolls, shown, frames, 100 * shown / frames)
k.say("the rules took %d ticks for %.1f (%.1f%%); from a pass to its first picture %.1f ms at most", frames, want, 100 * frames / want, longest * 1000)
