-- Every place in every room, through the original's own routine. Each case is one line of the log
-- file ROCKY_CASES, with 9 bytes for each place: room, x, y, and the flags.
local K = ...
local PUT, ROW = 0x5CC0, 0xD000   -- PUT stores A in the row
local cases, n = {}, 0
for room = 0, 12 do for _, w in ipairs({16, 32}) do for kind = 0, 3 do
    if w == 16 or kind % 3 == 0 then cases[#cases + 1] = {room, w, kind} end     -- the wide one has no keys
end end end
local flags = {0xA198, 0x8FCE, 0x8ADC, 0xA1A8, 0xA1A7, 0x97E5}
local code = {}
local function b(...) for _, v in ipairs({...}) do code[#code + 1] = v end end
local function w16(v) return v & 255, v >> 8 end
local buffer = {}
local out = io.open(os.getenv("ROCKY_CASES"), "wb")
local function build(room, w, kind)
    code = {}
    b(0xF3, 0x01, 0, 0)                                     -- di; ld bc,0
    local loop = 0x5C00 + #code
    b(0xED, 0x43, w16(0x5CE0))                              -- ld (5CE0),bc
    b(0x3E, room, 0x32, w16(0x826F))
    b(0x21, 1, kind == 3 and 0x16 or 3, 0x22); b(w16(0x88AB))
    b(0x11, w, 0x20, 0xCD); b(w16(0x8B93))
    b(0x3A); b(w16(0x826F)); b(0xCD); b(w16(PUT))
    b(0x79, 0xCD); b(w16(PUT)); b(0x78, 0xCD); b(w16(PUT))
    for _, f in ipairs(flags) do b(0x3A); b(w16(f)); b(0xCD); b(w16(PUT)); b(0xAF, 0x32); b(w16(f)) end
    b(0xED, 0x4B); b(w16(0x5CE0))
    b(0x0C, 0x0C, 0xC2); b(w16(loop))
    b(0x32); b(w16(0x5CF0)); b(0x21, w16(ROW)); b(0x22); b(w16(0x5CE2))
    b(0x04, 0x04, 0x78, 0xFE, 0x60, 0xC2); b(w16(loop))
    b(0x3E, 1, 0x32); b(w16(0x5CF2)); b(0x18, 0xFE)
    for i, v in ipairs({0x2A, 0xE2, 0x5C, 0x77, 0x23, 0x22, 0xE2, 0x5C, 0xC9}) do K.write(PUT - 1 + i, v) end
    K.write(0x5CE2, 0); K.write(0x5CE3, ROW >> 8)
    for i, v in ipairs(code) do K.write(0x5BFF + i, v) end
    K.write(0xB29B, kind == 1 and 255 or 0)
    K.write(0x81CC, kind == 2 and 255 or 0)
    K.write(0xA7C3, kind == 0 and 5 or 255)
    K.write(0xB29C, 0)
    for e = 0, 16 do K.write(0xB955 + 7 * e, kind == 0 and 3 or 2) end
end
K.tap = K.mem:install_write_tap(0x5CF0, 0x5CF0, "row", function() buffer[#buffer + 1] = K.mem:read_range(ROW, ROW + 128 * 9 - 1, 8) end)
local function next_case()
    if n > 0 then out:write(table.concat(buffer)); buffer = {} end
    n = n + 1
    if not cases[n] then out:close(); K.log("cases " .. n - 1); K.done() return end
    build(table.unpack(cases[n]))
    K.cpu.state["SP"].value = 0xB9F0
    K.cpu.state["PC"].value = 0x5C00
end
K.tap2 = K.mem:install_write_tap(0x5CF2, 0x5CF2, "end", function() K.ended = true end)
K.start(function() K.go = true end)
K.each = function() if K.go then K.go = false; next_case() elseif K.ended then K.ended = false; next_case() end end
