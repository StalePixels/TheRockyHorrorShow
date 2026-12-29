-- Runs a plan on the Next: ROCKY_PLAN is a Lua file that gets the table T and runs as a coroutine,
-- one step a frame. ROCKY_MAP is the link map of the build, ROCKY_OFFSETS the output of offsets.c,
-- ROCKY_OUT the log. The harness starts this file as its probe.
local pinesy = ...
local machine = manager.machine
local cpu = machine.devices[":maincpu"]
local mem = cpu.spaces["program"]        -- main memory is always at 0x8000 to 0xBFFF
local O = assert(loadfile(os.getenv("ROCKY_OFFSETS")))()
local out = io.open(os.getenv("ROCKY_OUT"), "w")
local sym = {}
for l in io.lines(os.getenv("ROCKY_MAP")) do
    local name, a = l:match("^(%S+)%s*=%s*%$(%x+)")
    if name and not sym[name] then sym[name] = tonumber(a, 16) end
end
local T = {sym = sym, frame = 0, fails = 0}
function T.log(...) out:write(string.format("%8.2f ", machine.time:as_double()), string.format(...), "\n"); out:flush() end
function T.now() return machine.time:as_double() end
function T.peek(a) return mem:read_u8(a) end
function T.poke(a, v) mem:write_u8(a, v) end
function T.var(name, n) local v = 0 for i = (n or 1) - 1, 0, -1 do v = v * 256 + T.peek(sym["_" .. name] + i) end return v end
function T.set_var(name, v, n) for i = 0, (n or 1) - 1 do T.poke(sym["_" .. name] + i, v >> 8 * i & 255) end end
function T.get(f, i) return T.peek(sym._g + O.fields[f][1] + (i or 0)) end
function T.set(f, v, i) T.poke(sym._g + O.fields[f][1] + (i or 0), v) end
local function person(n, f) return sym._g + O.fields.who[1] + n * O.person_size + O.person[f][1] end
function T.who(n, f) return T.peek(person(n, f)) end
function T.set_who(n, f, v) T.poke(person(n, f), v) end
function T.thing(n) local a = sym._g + O.fields.thing[1] + n * O.thing_size return T.peek(a), T.peek(a + 1), T.peek(a + 2) end
function T.set_thing(n, r, x, y) local a = sym._g + O.fields.thing[1] + n * O.thing_size T.poke(a, r) T.poke(a + 1, x) T.poke(a + 2, y) end
function T.put(n, room, x, y) T.set_who(n, "room", room) T.set_who(n, "x", x) T.set_who(n, "px", x) T.set_who(n, "y", y) T.set_who(n, "py", y) end
-- Puts the player in a room and has it drawn. The rules clear g.want in each pass, so it is set there.
local want = sym._g + O.fields.want[1]
-- A new game clears g. The seed is set then, so each run of a plan has the same game.
rocky_seed = cpu.spaces["program"]:install_write_tap(sym._g, sym._g, "seed", function(_, d)
    if T.var("playing") == 0 then T.set_var("seed", 3, 2) end
end)
rocky_want = cpu.spaces["program"]:install_write_tap(want, want, "want", function(_, d)
    if d == 0 then T.pass_took = T.frame - (T.pass_at or 0) T.pass_at = T.frame end      -- a pass starts
    if T.force and d == 0 then T.force = false T.long = 0 return 1 end
    if T.long and T.long < T.pass_took then T.long = T.pass_took end
end)
function T.go(room, x, y) T.put(6, room, x, y) T.force = true while T.force do coroutine.yield() end T.wait(26) end
function T.wait(n) for _ = 1, n or 1 do coroutine.yield() end end
function T.till(f, seconds, what)
    local to = T.now() + (seconds or 20)
    while not f() do
        if T.now() > to then T.check(false, what or "wait") return false end
        coroutine.yield()
    end
    return true
end
function T.check(ok, ...) if not ok then T.fails = T.fails + 1 end T.log("%s %s", ok and "ok  " or "FAIL", string.format(...)) return ok end
local fields = {}
for _, port in pairs(machine.ioport.ports) do for name, f in pairs(port.fields) do fields[name] = f end end
local function field(name)
    if fields[name] then return fields[name] end
    for n, f in pairs(fields) do if #name == 1 and n:lower():match("^" .. name:lower() .. "%s") then return f end end
    error("no key " .. name)
end
function T.keys() local t = {} for n in pairs(fields) do t[#t + 1] = n end table.sort(t) return table.concat(t, "|") end
function T.down(name) field(name):set_value(1) end
function T.up(name) field(name):clear_value() end
function T.press(name, n) T.down(name) T.wait(n or 6) T.up(name) T.wait(6) end
function T.snap() machine.video:snapshot() end
function T.pc() return cpu.state["PC"].value end
function T.ram(page, at, n) return pinesy.ram_read(0x40000 + page * 0x2000 + at, n) end
-- From the gate to a game. The dance is made short, unless T.whole is set.
function T.start(janet)
    T.till(function() return T.var("ready") == 1 or T.var("l2_shown") == 152 end, 60, "the gate")
    T.wait(60) T.press("SPACE", 10)
    T.press("ENTER", 1)
    T.down("ENTER")
    if not T.whole then         -- the dance is as if its tune were over
        T.wait(20)
        local t = sym._tune_at
        rocky_tune = mem:install_read_tap(t, t + 1, "tune", function(a, d) if not T.walked then return a == t and 0xA4 or 0xE8 end end)
    end
    T.till(function() return T.var("sprites_n") == 4 end, 120, "the walk")
    T.walked = true
    T.up("ENTER")
    T.till(function() return T.var("sprites_n") == 4 end)
    T.wait(280)
    T.press(janet and "J" or "B", 12) T.wait(20)
    if T.menu then T.menu() end
    T.press("ENTER", 12)
    return T.till(function() return T.var("playing") == 1 end, 20, "the game")
end
local plan = coroutine.create(function() assert(loadfile(os.getenv("ROCKY_PLAN")))(T) end)
rocky_notifier = emu.add_machine_frame_notifier(function()
    if not plan or machine.time:as_double() < 7 then return end
    T.frame = T.frame + 1
    local ok, why = coroutine.resume(plan)
    if not ok then T.log("FAIL error: %s", tostring(why)) plan = nil T.fails = T.fails + 1 end
    if not ok or coroutine.status(plan) == "dead" then
        T.log("end, %d failed", T.fails) plan = nil out:close() machine:exit()
    end
end)
