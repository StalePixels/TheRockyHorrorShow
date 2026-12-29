-- Eddie takes his side from the register R. In 60 rides he has to come from both sides.
local T = ...
T.start()
T.wait(20)
for n = 0, 7 do if n ~= 6 then T.put(n, 255, 0x5C, 0x5C) end end
local side = {[0] = 0, 0}
for _ = 1, 60 do
    T.set("gauge", 0x70) T.set("time", 90) T.set("eddie_goes", 0) T.set_who(4, "room", 255)
    T.till(function() return T.get("eddie_goes") == 1 end, 10, "a ride")
    side[T.get("eddie_back")] = side[T.get("eddie_back")] + 1
end
T.check(side[0] >= 15 and side[1] >= 15, "from the left %d times, from the right %d times", side[0], side[1])
