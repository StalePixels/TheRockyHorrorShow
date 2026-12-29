-- How long the original takes: to change to each room, for a pass in it with the player alone, and
-- for a pass with one more person. In frames. Everything random starts from the same seed.
local K = ...
local plan, n, last, sum, count, now_at = {}, 0, nil, 0, 0, nil
for room = 0, 13 do plan[#plan + 1] = {room} end
for _, who in ipairs({0, 1, 2, 3, 4, 7}) do plan[#plan + 1] = {11, who} end
for _, joy in ipairs({1, 3}) do plan[#plan + 1] = {11, nil, joy} end      -- walks right; 3: turns in each pass
local at, step, joy = 0, nil, 0
K.at(0xADD7, function() return 0xC9 end)
K.at(0xB08B, function() return 0xC9 end)
K.at(0xB675, function() return 0xC9 end)
K.at(0xA71A, function() return 0xC9 end)                -- the ray does not hit
K.at(0xA1CB, function(c) c.state["AF"].value = joy << 8 end)
K.at(0x9AFD, function() if step and n == 0 then K.write(0xA0EB, step[1]) end end)
K.start(function() end)
K.at(0x97FC, function()
    local t = K.now()
    local d = last and (t - last) / 70908 or 0
    last = t
    if step then
        n = n + 1
        if n == 1 then K.log(string.format("room %d: change %.1f", step[1], d)) end
        if n > 4 and n <= 36 then sum = sum + d; count = count + 1 end
        if n == 36 then
            K.log(string.format("room %d with %s joy %s: %.2f", step[1], tostring(step[2]), tostring(step[3]), sum / count))
            step = nil
        end
    end
    if not step then
        at = at + 1; step = plan[at]; n = 0; sum = 0; count = 0; joy = 0
        if not step then K.done() return end
        K.write(0xA8B3, 3); K.write(0xA8B4, 7)
        for i = 0, 7 do if i ~= 6 and i ~= 5 then           -- the others are in rooms far away
            K.write(0xA0BB + 8 * i, step[1] == 8 and 2 or 8); K.write(0xA0BC + 8 * i, 0xB4 - 8 * i); K.write(0xA0BD + 8 * i, 0x5A)
        end end
        K.write(0xA0EC, 0x60); K.write(0xA0ED, step[1] == 13 and 0x40 or 0x5A)
        if step[2] then K.write(0xA0BB + 8 * step[2], step[1]); K.write(0xA0BC + 8 * step[2], 0xA0); K.write(0xA0BD + 8 * step[2], 0x54) end
        K.write(0xA294, step[2] == 3 and 0 or 9); K.write(0xA379, step[2] == 3 and 0 or 9)
        K.write(0xA115, 255); K.write(0xA113, 255); K.write(0x81CC, 255)
        K.write(0x86AD, step[2] == 4 and 0x70 or 0x30)
        K.write(0xA108, 9); K.write(0xA109, 9); K.write(0xA101, 99); K.write(0xA102, 99)
        K.write(0x97E3, 0x30); K.write(0x9893, 0); K.write(0x86AA, 0)
    end
    if step[3] and n > 2 then joy = step[3] == 1 and 1 or (n % 2 + 1); K.write(0xA0EC, 0x60) end
end)
local still, seen = 0, -1
K.each = function()                                     -- a run that hangs says where
    if step and n == seen then still = still + 1 else still = 0 end
    seen = n
    if still == 300 then
        K.log(string.format("stopped at %04x, sp %04x, pass %d, room %d", K.cpu.state["PC"].value, K.cpu.state["SP"].value, n, K.read(0xA0EB)))
        K.done()
    end
end
