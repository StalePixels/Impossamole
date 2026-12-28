-- Layer 2 as it shows, at some places after scrolls, for ground.py.
local k = ...
local level = tonumber(os.getenv("MOLE_LEVEL") or "0")
k.play(level)
local n = 0
local function take()
    for _ = 1, 400 do                       -- a frame in which no scroll goes on
        k.wait(1)
        if k.get("view_steps") ~= 16 then break end
    end
    k.wait(3)
    if k.get("view_steps") == 16 then return end
    local function reg(r) k.ports:write_u8(0x243B, r); return k.ports:read_u8(0x253B) end
    local bank, x = reg(0x12), reg(0x16)
    local t = { string.char(bank, x, k.word("st") & 255, k.word("st") >> 8), k.bytes("cells", 1408) }
    for p = 0, 5 do t[#t + 1] = k.page(bank * 2 + p, 8192) end
    n = n + 1
    k.write("ground" .. n .. ".bin", table.concat(t))
end
take()
for _ = 1, 6 do
    for _ = 1, 4 do k.keys("X"); k.wait(50); k.keys("XO"); k.wait(40); k.st("energy", 18) end
    k.keys(); take()
end
k.say("level %d: %d pictures of the ground, the last at column %d", level, n, k.word("st"))
