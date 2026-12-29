-- The three screenshots of docs/screenshots/: the first snapshot, one of the lines that Frank says, and the last.
local T = ...
T.till(function() return T.var("l2_shown") == 152 end, 40, "the gate")
T.wait(60) T.press("SPACE", 10)
T.till(function() return T.var("tune_at", 2) >= 0xE874 and T.var("tune_at", 2) < 0xE8A0 end, 90, "the dance") T.wait(20)
T.snap()
T.till(function() return T.var("tune_at", 2) >= 0xE8A4 end, 40) T.wait(30)
T.press("ENTER", 10)
T.till(function() return T.var("sprites_n") == 4 end, 30, "the walk")
T.wait(280) T.press("B", 12) T.wait(20) T.press("ENTER", 12)
T.till(function() return T.var("playing") == 1 end, 20, "the game")
T.wait(20)
local function alone() for n = 0, 7 do if n ~= 6 then T.put(n, 255, 0x5C, 0x5C) end end end
-- dinner, with Frank
alone() T.set("tank", 255) T.set("time", 72) T.set("gauge", 0x52)
for _, n in ipairs({0, 1, 2, 6, 9}) do T.set("placed", 1, n) end
T.set("pieces_in", 5)
T.put(0, 8, 0xB4, 0x5E) T.put(3, 8, 0x5C, 0x5E) T.put(2, 8, 0x28, 0x5E)
for n = 0, 7 do T.set_who(n, "count", 200) T.set_who(n, "way", 0) end
T.go(8, 0xB4, 0x4E)
T.down("S") T.till(function() return T.get("talk_lines") > 0 end, 10, "Frank talks") T.up("S")
T.wait(12)
for _ = 1, 5 do T.wait(24) if T.get("talk_lines") > 0 then T.snap() end end      -- a line each
T.till(function() return T.get("talk_lines") == 0 end, 20)
-- the stage
alone() T.set("undressed", 0) T.set("time", 41)
for _, n in ipairs({3, 4, 5, 7}) do T.set("placed", 1, n) end
T.set("pieces_in", 9) T.set("carried", 8) T.set("gauge", 0x64)
T.go(3, 0x48, 0x38) T.down("A")
T.till(function() return T.get("placed", 8) == 1 end, 25, "the piece") T.up("A") T.wait(20)
T.put(6, 3, 0x48, 0x50) T.put(1, 3, 0xB0, 0x5A) T.put(3, 3, 0x1C, 0x5C) T.put(4, 3, 0x70, 0x5E)
for n = 0, 7 do T.set_who(n, "count", 200) T.set_who(n, "way", 0) end
T.wait(12) T.snap()
