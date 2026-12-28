-- With no tape on the card: the program gets it from the server and goes on.
local k = ...
k.wait(50 * 14); k.snap("download")
k.title()
k.say("the title came %.0f s after the start of the machine", k.time())
