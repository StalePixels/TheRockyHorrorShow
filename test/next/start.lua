-- The start-up, the gate, the dance, the walk, the menu, and the first seconds of a game.
local T = ...
T.log("keys %s", T.keys())
T.till(function() return T.var("l2_shown") == 152 end, 40, "the gate")
T.wait(30) T.snap()
T.whole = true
T.start()
T.wait(30)
T.check(T.who(6, "room") == 0, "he starts in room 0") T.check(T.get("time") == 99, "with 99 on the clock")
T.snap()
local x = T.who(6, "x")
T.down("M") T.wait(50) T.up("M") T.wait(5)
T.check(T.who(6, "x") > x, "M goes right: %d to %d", x, T.who(6, "x"))
T.snap()
