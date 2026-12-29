-- Runs the original on MAME's 128K Spectrum. The tape's blocks go straight to memory, then the
-- script presses keys as far as the first pass of the game. ROCKY_DO is a Lua file that gets a
-- table: read, write, word, press(name, frames), at(address, f), frame, log, done, start(f), who.
local K = {frame = 0, taps = {}, who = "B"}
local cpu = manager.machine.devices[":maincpu"]
local mem, io_space = cpu.spaces["program"], cpu.spaces["io"]
local tape = io.open(os.getenv("ROCKY_TAPE"), "rb"):read("a")
local out = io.open(os.getenv("ROCKY_LOG"), "w")
K.cpu, K.mem, K.io = cpu, mem, io_space
function K.log(s) out:write(s, "\n"); out:flush() end
function K.read(a) return mem:read_u8(a) end
function K.word(a) return mem:read_u8(a) + 256 * mem:read_u8(a + 1) end
function K.write(a, v) mem:write_u8(a, v) end
function K.now() return manager.machine.time:as_double() * 3546900 end     -- T-states
local held = {}
function K.press(name, frames)
    for _, port in pairs(manager.machine.ioport.ports) do
        for field_name, field in pairs(port.fields) do
            if field_name == name or (#name == 1 and field_name:match("^" .. name:lower() .. "%s")) then 
                field:set_value(1); held[#held + 1] = {field, K.frame + (frames or 6)}; return
            end
        end
    end
    error("no key " .. name)
end
function K.at(a, f)
    K.taps[#K.taps + 1] = mem:install_read_tap(a, a, "k" .. a, function(_, data)
        if cpu.state["CURPC"].value == a then return f(cpu) or data end
        return data
    end)
end
local begun = false
function K.start(f) K.at(0x97FC, function(c) if not begun then begun = true; f(c) end end) end
function K.screen(path)
    local f = io.open(path, "wb")
    for a = 0x4000, 0x5AFF do f:write(string.char(mem:read_u8(a))) end
    f:close()
end
function K.done() out:close(); manager.machine:exit() end
local function put(offset, length, address)
    for i = 0, length - 1 do mem:write_u8(address + i, tape:byte(offset + i + 1)) end
end
local started = false
K.keep = emu.add_machine_frame_notifier(function()
    K.frame = K.frame + 1
    for i = #held, 1, -1 do
        if held[i][2] <= K.frame then held[i][1]:clear_value(); table.remove(held, i) end
    end
    if not started and K.frame == 120 then
        started = true
        for _, b in ipairs({{5, 741}, {0, 17129}, {1, 33517}, {3, 49905}}) do
            io_space:write_u8(0x7FFD, 0x10 + b[1]); put(b[2], 16384, 0xC000)
        end
        io_space:write_u8(0x7FFD, 0x10)
        put(66293, 13905, 0x8179); put(80202, 1536, 0xBA00)
        cpu.state["IY"].value = 0x5C3A
        cpu.state["PC"].value = 0x818E
        K.frame = 0
    elseif started then
        if not begun and K.frame % 60 == 0 then
            K.press(K.frame % 120 == 0 and "ENTER" or K.who, 8)
        end
        if K.each then
            local ok, why = pcall(K.each, K)
            if not ok then K.log("error: " .. tostring(why)); K.done() end
        end
    end
end)
local ok, why = pcall(function() assert(loadfile(os.getenv("ROCKY_DO")))(K) end)
if not ok then K.log("error: " .. tostring(why)); K.done() end
