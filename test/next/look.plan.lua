-- Pictures of the title, the choice, and of play in level MOLE_LEVEL (0 to 4).
local k = ...
local level = tonumber(os.getenv("MOLE_LEVEL") or "0")
k.title(); k.snap("title")
k.play(level); k.snap("play0")
k.wait(50); k.snap("play1")
local t0, f0 = k.time(), k.get("ticks")
k.keys("X"); k.wait(150); k.snap("play2")
k.keys("XO"); k.wait(100); k.snap("play3")
k.keys("X0"); k.wait(200); k.snap("play4")
k.keys()
k.say("level %d pos %d x %d y %d energy %d ticks %d", k.get("loaded"), k.word("st"), k.word("things"), k.get("things", 2), k.get("st", 7), k.get("ticks"))
