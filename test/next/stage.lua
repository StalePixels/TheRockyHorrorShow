-- The machine: the curtain, 15 pieces put in one by one, the end, the credits, and back at the gate.
local T = ...
T.start()
T.wait(20)
for n = 0, 7 do if n ~= 6 then T.put(n, 255, 0x5C, 0x5C) end end
T.set("tank", 255)
for piece = 0, 14 do
    T.set("time", 90)
    T.set_thing(piece, 2, 0xC0, 0x68)
    T.go(2, 0xC0, 0x5A)
    T.press("SPACE", 12) T.wait(20)
    if not T.check(T.get("carried") == piece, "piece %d is in his hand", piece) then return end
    T.go(3, 0x48, 0x38)
    T.down("A")
    T.till(function() return T.get("placed", piece) == 1 end, 25, "piece " .. piece .. " in the machine")
    T.up("A")
    if piece == 7 then T.snap() end
    T.check(T.get("carried") == 255 and T.get("pieces_in") == piece + 1, "%d in the machine", piece + 1)
end
T.snap()
T.till(function() return T.var("playing") == 0 end, 25, "the end")
T.check(T.get("over") == 6, "he has escaped: %d", T.get("over"))
T.wait(260) T.snap()
T.wait(150) T.snap()
T.wait(300) T.snap()
T.down("SPACE") T.wait(60) T.up("SPACE")
T.wait(120) T.snap()
