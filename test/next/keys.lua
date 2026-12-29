-- RIGHT gets the key B on the keys screen. Then a lamp of the freezer, and Eddie is back in it.
local T = ...
function T.menu()
    for _ = 1, 4 do T.press("SPACE", 8) T.wait(6) end
    T.check(T.var("controls") == 4, "the menu is at the keys: %d", T.var("controls"))
    T.press("ENTER", 10) T.wait(10)
    T.press("CAPS SHIFT", 8)
    for _ = 1, 4 do T.press("SPACE", 8) T.wait(4) end
    T.snap()
    T.press("ENTER", 8) T.wait(6)
    T.press("Q", 8)
end
T.start()
T.wait(20)
for n = 0, 7 do if n ~= 6 then T.put(n, 255, 0x5C, 0x5C) end end
local x = T.who(6, "x")
T.down("B") T.wait(40) T.up("B")
T.check(T.who(6, "x") > x, "B goes right")
T.set("gauge", 0x62) T.go(10, 0x60, 0x5C)
T.till(function() return T.get("lamp_on") == 2 end, 5, "a lamp")
T.wait(10) T.snap()
T.put(4, 1, 0x40, 0x55) T.put(6, 10, 0x4A + 0x30 * T.get("lamp"), 0x2A)
T.wait(8) T.press("SPACE", 12)
T.till(function() return T.get("gauge") <= 0x31 end, 10, "the freezer is cold again")
T.wait(10)
T.check(T.who(4, "room") == 10 and T.get("lamps") == 2, "Eddie is in it, and next time there are two lamps")
