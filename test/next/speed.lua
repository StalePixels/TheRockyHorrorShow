-- The busiest room: everybody in the laboratory, with the statues in front. Counts the frames in
-- which the sprites were not sent, and the lines that the picture took.
local T = ...
T.start()
T.wait(20)
for n = 0, 7 do if n ~= 6 then T.put(n, 6, 0x10 + 0x1C * n, 0x40 + 6 * n) end end
T.set("tank", 255) T.go(6, 0x70, 0x5C)
local missed, frames, most = 0, 0, 0
for _ = 1, 300 do
    for n = 0, 7 do T.set_who(n, "room", 6) end
    T.set("time", 90) T.set("talk_lines", 0)
    T.wait(1)
    frames = frames + 1
    local sent = T.var("sent")
    if T.sent == sent then missed = missed + 1 end
    T.sent = sent
    most = math.max(most, T.var("sprites_n"))
end
T.log("%d frames, %d without a new picture, up to %d sprites", frames, missed, most)
T.check(missed < 30, "a new picture on nine frames of ten")
T.snap()
