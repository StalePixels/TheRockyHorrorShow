-- The state of the original at the start of each pass, for pass_host.c. A random player walks, and
-- every 45 passes he is put in another room. One record a pass: the ranges below, then what was
-- pressed, how the last pass ended, and Eddie's side. ROCKY_SEED decides all that is random: the
-- keys, the game's seed and the CPU's counter R that Eddie reads, so a run can be repeated.
local K = ...
local ranges = {{0xA0BB, 129}, {0xA2A3, 2}, {0xA2CE, 2}, {0xA322, 2}, {0xA27D, 1}, {0xA2F0, 2}, {0x9B83, 1}, {0x9B91, 1}, {0x9B29, 1}, {0x9B37, 1},
    {0x9B59, 1}, {0x9B67, 1}, {0xA8B3, 2}, {0x81CB, 2}, {0xB114, 5}, {0xB29C, 1}, {0x97E3, 2}, {0xA7C3, 2}, {0xA196, 1}, {0x86AD, 1}, {0xA8B5, 1},
    {0xA98F, 4}, {0xB552, 5}, {0x97E6, 1}, {0x86AA, 1}, {0x9893, 1}, {0x9649, 48}, {0xA758, 8}, {0xA9C9, 4}, {0x8A4B, 16}, {0x8ADB, 1}, {0xA1D5, 1},
    {0x8ADD, 1}, {0xA1A9, 1}, {0xA19A, 1}, {0x902F, 1}, {0x9B53, 1}, {0x97E0, 1}, {0xA294, 1}, {0xA6FE, 1}, {0xB955, 119}, {0x9030, 2}}
local out = io.open(os.getenv("ROCKY_CASES"), "wb")
local limit = tonumber(os.getenv("ROCKY_PASSES") or "4000")
local n, joy, over, hold, talk = 0, 0, 0, 0, 0
local r = tonumber(os.getenv("ROCKY_SEED") or "7")
local function rnd(k) r = (r * 1103515245 + 12345) & 0x7FFFFFFF return (r >> 12) % k end
local rooms = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13}
local jump
local side = 0
local took, last = 0, nil           -- the length of the last pass, in 1/64 of a frame
local function dump()
    local t = {}
    for _, q in ipairs(ranges) do t[#t + 1] = K.mem:read_range(q[1], q[1] + q[2] - 1, 8) end
    t[#t + 1] = string.char(joy, over, talk, jump and 1 or 0, side, took & 255, took >> 8)
    out:write(table.concat(t))
end
K.at(0x97FC, function(c)
    if K.log_sp and n < 140 then K.log(string.format("%d sp %04x", n, c.state["SP"].value)) end
    c.state["SP"].value = 0xB9F8       -- a pass that ends early leaves something on the stack
    if hold <= 0 then
        hold = 3 + rnd(25)
        joy = ({1, 2, 4, 8, 5, 6, 9, 10, 0, 16, 17, 18, 24})[1 + rnd(13)]
    end
    hold = hold - 1
    if n % 45 == 0 then
        jump = true
        K.write(0xA0EB, rooms[1 + rnd(14)]); K.write(0xA0EC, 16 + 2 * rnd(100)); K.write(0xA0ED, 0x38 + 2 * rnd(17))
        local kind = rnd(6)
        if kind == 0 then                                   -- beside a piece
            local i = 0x9649 + 3 * rnd(15)
            if K.read(i) < 13 then K.write(0xA0EB, K.read(i)); K.write(0xA0EC, K.read(i + 1)); K.write(0xA0ED, math.min(K.read(i + 2), 94) & 254) joy, hold = 16, 3 end
        elseif kind == 1 then                               -- on the stage, with the curtain up and perhaps a piece
            K.write(0xA0EB, 3); K.write(0xA0EC, 0x40 + 2 * rnd(16)); K.write(0xA0ED, 0x2C); K.write(0xA196, 1); K.write(0xA7C3, 255)
            if rnd(2) == 0 then K.write(0xB114, 0xF1); K.write(0xB116, rnd(15)); K.write(0xB167, 0x58); K.write(0xB168, 0x5A) end
            joy, hold = 8, 12
        elseif kind == 2 then                               -- at the lift
            local top = rnd(2)
            K.write(0x97E3, top * 0x68); K.write(0xA112, 255); K.write(0xA100, 30)
            K.write(0xA0EB, top == 1 and 4 or 7); K.write(0xA0EC, top == 1 and 0xB2 or 0xAA); K.write(0xA0ED, top == 1 and 0x42 or 0x3A) joy, hold = 8, 45
        elseif kind == 3 then                               -- with somebody
            local w = ({0, 1, 2, 7})[1 + rnd(4)]
            K.write(0xA0EB, K.read(0xA0BB + 8 * w)); K.write(0xA0ED, K.read(0xA0BD + 8 * w)); K.write(0xA0EC, (K.read(0xA0BC + 8 * w) + 60) & 0x7E | 32)
        end
        K.write(0xA124, K.read(0xA0EC)); K.write(0xA125, K.read(0xA0ED)); K.write(0xA110, 99)
        K.write(0xA102, 50); K.write(0xA101, 50); K.write(0x9893, 0); K.write(0x86AA, 0)
        if rnd(3) == 0 then K.write(0x86AD, 0x60) end
        if rnd(3) == 0 then K.write(0xB29C, 0xC0) end
        if rnd(2) == 0 then K.write(0x81CC, 0) end
    end
    local now = K.now()
    if last then took = math.min(65535, math.floor((now - last) * 64 / 70908 + 0.5)) end
    last = now
    side = rnd(2)
    if n == 0 then K.write(0xA8B3, r & 255) K.write(0xA8B4, r >> 8 & 255) end     -- the game's own seed
    dump()
    n = n + 1
    over, talk, jump = 0, 0, false
    if n > limit then out:close(); K.log("passes " .. limit); K.done() end
end)
local function a_set(v) K.cpu.state["AF"].value = v << 8 | (K.cpu.state["AF"].value & 255) end
K.at(0xA1CB, function() a_set(joy) end)                 -- ld e,a after the keys
K.at(0xA8C0, function() a_set(side) end)                -- Eddie's side: after ld a,r
K.at(0xB306, function(c) a_set(joy) c.state["DE"].value = (c.state["DE"].value & 0xFF00) | joy end)
K.at(0xADD7, function(c) talk = c.state["AF"].value >> 8 return 0xC9 end)
K.at(0xB08B, function() return 0xC9 end)
K.at(0xAEF7, function(c)
    over = (c.state["AF"].value >> 8) + 1
    c.state["SP"].value = 0xB9FC
    K.write(0x9893, 0)
    return 0
end)
K.at(0xAEF8, function(c) c.state["PC"].value = 0x97FC return 0 end)
local seen, still = 0, 0
K.each = function()                                     -- a run that hangs says where
    if n > 0 and n == seen then still = still + 1 else still = 0 end
    seen = n
    if still == 400 then
        out:close()
        K.log(string.format("stopped after %d passes at %04x, sp %04x, room %d, joy %02x", n, K.cpu.state["PC"].value, K.cpu.state["SP"].value, K.read(0xA0EB), joy))
        K.done()
    end
end
