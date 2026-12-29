-- Every room: Layer 2 against the painted room, everybody's sprites, and the frames between pictures.
-- ROOMS_SNAP=1 takes a snapshot of each.
local T = ...
T.start()
T.wait(20)
local snap = os.getenv("ROOMS_SNAP")
local function l2(y) return T.var("l2_shown") + (y >> 5) end
for room = 0, 13 do
    T.set("time", 90) T.set("tank", 255) T.set("over", 0)
    for n = 0, 7 do if n ~= 4 and n ~= 6 then T.put(n, 255, 0x5C, 0x5C) end end
    local crowd = ({[0] = {0, 1}, {2, 7}, {0, 3}, {1}, {7}, {1}, {3}, {2}, {0}, {7}, {4}, {2, 0}, {1}})[room]
    for i, n in ipairs(crowd or {}) do T.put(n, room, 0x18 + 0x70 * i & 0xFF, n == 1 and 0x4C or 0x58) T.set_who(n, "way", 0) T.set_who(n, "count", 200) end
    T.go(room, room == 13 and 100 or 0x60, room == 13 and 70 or 0x5A)
    T.wait(room == 6 and 120 or 40)         -- in 6 the light comes down first: 8 steps of 10 frames
    -- a line of the picture that nothing moves on
    local same, n = 0, 0
    for _, y in ipairs({3, 14, 20}) do
        local a, b = T.ram(l2(y), (y & 31) * 256, 256), T.ram(96 + 4 * room + (y >> 5), (y & 31) * 256, 256)
        for i = 1, 256 do n = n + 1 if a:byte(i) == b:byte(i) then same = same + 1 end end
    end
    T.check(same > n * 0.8, "room %d is on the screen: %d of %d", room, same, n)
 
    local want = ({[0] = 30, 30, 30, 35, 27, 26, 30, 27, 30, 27, 28, 27, 46, 24})[room]
    if room == 6 then want = want + 80 end
    T.check(T.long >= want and T.long <= want + 8, "the change to room %d took %d frames, the original %d and a pass", room, T.long, want)
    T.check(T.var("sprites_n") >= 2, "room %d has %d sprites", room, T.var("sprites_n"))
    if snap then T.snap() end
end
