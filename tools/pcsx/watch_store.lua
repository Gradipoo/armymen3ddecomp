-- Watch selected RAM writes and one execution address.
-- PCSX-Redux Lua. Docs: https://pcsx-redux.consoledev.net/Lua/breakpoints/
--
--   PCSX_WATCH   comma-separated write addresses
--   PCSX_PC      execution address, or empty to skip
--   PCSX_HITS    stop after this many logged events
--   PCSX_OUT     JSON lines path
--   PCSX_STATE   savestate file to load on the first VSync
--   PCSX_FRAMES  quit after this many VSyncs
--   PCSX_PAD     pad override index from the existing Alpine driver, held 30 frames
--
-- Output stays under build/. Do not commit it.
-- Event lines append immediately; each VSync appends a status line (incomplete or complete).

local INC_DIR = (function()
    local s = debug.getinfo(1, "S").source
    if s:sub(1, 1) == "@" then
        s = s:sub(2)
    end
    return s:match("^(.*)/") or "."
end)()
local inc = dofile(INC_DIR .. "/incremental_out.lua")

local function env_string(name)
    if not os or not os.getenv then
        return nil
    end
    local value = os.getenv(name)
    if value == nil or value == "" then
        return nil
    end
    return value
end

local function parse_number(text)
    return tonumber(text)
end

local WATCH = {
    writes = { 0x80139f6c, 0x80139f70 },
    pcs = { 0x80030ba4 },
    hits = 8,
    out = "build/research/behavior/alpine-watch.jsonl",
    state = nil,
    frames = 120,
    pad = nil,
}

local function apply_env()
    local writes = env_string("PCSX_WATCH")
    if writes then
        WATCH.writes = {}
        for part in string.gmatch(writes, "[^,]+") do
            local trimmed = string.match(part, "^%s*(.-)%s*$")
            WATCH.writes[#WATCH.writes + 1] = parse_number(trimmed)
        end
    end
    local pc = env_string("PCSX_PC")
    if pc then
        WATCH.pcs = {}
        for part in string.gmatch(pc, "[^,]+") do
            local trimmed = string.match(part, "^%s*(.-)%s*$")
            WATCH.pcs[#WATCH.pcs + 1] = parse_number(trimmed)
        end
    end
    local hits = env_string("PCSX_HITS")
    if hits then
        WATCH.hits = parse_number(hits)
    end
    local out = env_string("PCSX_OUT")
    if out then
        WATCH.out = out
    end
    WATCH.state = env_string("PCSX_STATE")
    local frames = env_string("PCSX_FRAMES")
    if frames then
        WATCH.frames = parse_number(frames)
    end
    local pad = env_string("PCSX_PAD")
    if pad then
        WATCH.pad = parse_number(pad)
    end
end

apply_env()

local function hex32(value)
    return string.format("0x%08x", tonumber(value) % 4294967296)
end

local function ensure_parent(path)
    local parent = string.match(path, "^(.*)/[^/]+$")
    if parent and parent ~= "" and os.execute then
        os.execute("mkdir -p " .. string.format("%q", parent))
    end
end

local function append_line(fields)
    ensure_parent(WATCH.out)
    local file = io.open(WATCH.out, "a")
    if not file then
        error("cannot open " .. WATCH.out)
    end
    file:write("{" .. table.concat(fields, ",") .. "}\n")
    file:close()
end

local hit_count = 0
local armed = false

local function log_event(kind, address)
    hit_count = hit_count + 1
    local regs = PCSX.getRegisters()
    local gpr = regs.GPR.n
    local fields = {
        '"hit":' .. tostring(hit_count),
        '"kind":"' .. kind .. '"',
        '"address":"' .. hex32(address) .. '"',
        '"pc":"' .. hex32(regs.pc) .. '"',
        '"ra":"' .. hex32(gpr.ra) .. '"',
        '"a0":"' .. hex32(gpr.a0) .. '"',
        '"a1":"' .. hex32(gpr.a1) .. '"',
        '"a2":"' .. hex32(gpr.a2) .. '"',
        '"a3":"' .. hex32(gpr.a3) .. '"',
        '"v0":"' .. hex32(gpr.v0) .. '"',
    }
    append_line(fields)
    print(table.concat(fields, " "))
    if WATCH.hits and hit_count >= WATCH.hits then
        inc.append_status_jsonl(WATCH.out, true, frame, WATCH.frames)
        PCSX.quit(0)
    end
    return true
end

local function arm()
    if armed then
        return
    end
    armed = true
    for _, address in ipairs(WATCH.writes) do
        local watched = address
        PCSX.addBreakpoint(watched, "Write", 4, "am3d watch", function()
            local ok, err = pcall(log_event, "write", watched)
            if not ok then
                print("am3d watch error: " .. tostring(err))
            end
            return true
        end)
    end
    for _, address in ipairs(WATCH.pcs) do
        if address ~= 0 then
            local watched = address
            PCSX.addBreakpoint(watched, "Exec", 4, "am3d exec", function()
                local ok, err = pcall(log_event, "exec", watched)
                if not ok then
                    print("am3d exec error: " .. tostring(err))
                end
                return true
            end)
        end
    end
    print("am3d watch armed")
end

if not WATCH.state then
    arm()
end

local frame = 0
local loaded = false
local held = nil

PCSX.Events.createEventListener("GPU::Vsync", function()
    frame = frame + 1
    if not loaded and WATCH.state then
        loaded = true
        local ok, err = pcall(function()
            local file = Support.File.open(WATCH.state)
            return PCSX.loadSaveState(file)
        end)
        print("am3d state load " .. tostring(ok) .. " " .. tostring(err))
        if not ok or err == false then
            PCSX.quit(2)
            return
        end
        arm()
    end
    local pad = PCSX.SIO0.slots[1].pads[1]
    if held and frame == held.until_frame then
        pad.clearOverride(held.button)
        held = nil
    end
    if WATCH.pad and frame == 5 then
        pad.setOverride(WATCH.pad)
        held = { button = WATCH.pad, until_frame = WATCH.frames or (frame + 30) }
    end
    if frame == 10 then
        local pc = PCSX.getRegisters().pc
        print("am3d pc " .. string.format("0x%08x", tonumber(pc)))
    end
    if WATCH.frames and frame >= WATCH.frames then
        inc.append_status_jsonl(WATCH.out, true, frame, WATCH.frames)
        PCSX.quit(0)
    else
        inc.append_status_jsonl(WATCH.out, false, frame, WATCH.frames)
    end
end)
