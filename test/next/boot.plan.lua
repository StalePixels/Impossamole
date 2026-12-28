-- The start-up: the loading screen comes on Layer 2, and the program goes on.
local k = ...
k.wait(50 * 9)
local function shown() local s = k.page(18, 6144) return s:byte(1) ~= 0 and s:find("[^" .. "%" .. s:sub(1, 1) .. "]") end
k.till(shown, 1500, "the loading screen")
k.wait(60); k.snap("boot")
k.say("pc %04X main %04X slot7 %d", k.pc(), k.at.main or 0, 0)
k.write("layer2.bin", k.page(18, 8192) .. k.page(19, 8192) .. k.page(20, 8192) .. k.page(21, 8192) .. k.page(22, 8192) .. k.page(23, 8192))
