-- What goes to the AY on the title and in play, for sound.py: the registers after
-- each fiftieth of a second.
local k = ...
local regs, reg, log, ticks = {}, 0, {}, nil
for i = 0, 13 do regs[i] = 0 end
ay_tap = k.ports:install_write_tap(0xBFFD, 0xBFFD, "ay", function(a, v) regs[reg & 15] = v end)
select_tap = k.ports:install_write_tap(0xFFFD, 0xFFFD, "select", function(a, v) reg = v end)
k.till(function() return k.get("sound_on") == 1 and k.get("ay_playing") ~= 0 end, 3000, "the title")
tick_tap = k.memory:install_write_tap(k.at.ticks, k.at.ticks, "tick", function()
    local t = {}
    for i = 0, 13 do t[#t + 1] = string.char(regs[i]) end
    log[#log + 1] = table.concat(t)
end)
k.wait(1100)
k.write("title.bin", table.concat(log))
k.say("%d steps of the title tune", #log)
