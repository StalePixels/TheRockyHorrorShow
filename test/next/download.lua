-- With no tape on the card (NO_TAPE=1 LIVE=1): the program gets it from the server.
local T = ...
T.till(function() return T.var("l2_shown") == 152 end, 150, "the gate, after a download")
T.wait(30) T.snap()
