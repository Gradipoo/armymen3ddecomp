-- Sample the velocity halves written for the Alpine actor.
-- PCSX-Redux Lua. Output stays under build/. Do not commit it.
-- Rewrites PCSX_OUT on each note and VSync; last line is incomplete until FRAMES.
-- Host check: python3 tools/pcsx/simulate_incremental_flush.py
--
--   PCSX_STATE   savestate
--   PCSX_PAD     button index, or empty for none
--   PCSX_FRAMES  quit after this many VSyncs
--   PCSX_OUT     text report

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

local STATE = env_string("PCSX_STATE")
local PAD = tonumber(env_string("PCSX_PAD") or "")
local FRAMES = tonumber(env_string("PCSX_FRAMES") or "80")
local OUT = env_string("PCSX_OUT") or "build/research/behavior/alpine-control/velocity.txt"

local function hex32(value)
    return string.format("0x%08x", tonumber(value) % 4294967296)
end

local function u32(address)
    return tonumber(PCSX.getMemoryAsFile():readU32At(address))
end

local lines = {}
local function flush(complete)
    inc.flush_text(OUT, lines, complete, frame, FRAMES)
end

local function note(text)
    lines[#lines + 1] = text
    print(text)
    flush(false)
end

local armed = false
local spin_n = 0
local copy_n = 0
local frame = 0
local loaded = false

local function arm()
    if armed then
        return
    end
    armed = true
    local function half_at(addr)
        local mem = PCSX.getMemoryAsFile()
        local word = tonumber(mem:readU32At(addr - (addr % 4)))
        local shift = (addr % 4) * 8
        local half = math.floor(word / (2 ^ shift)) % 65536
        if half >= 32768 then
            half = half - 65536
        end
        return half
    end
    PCSX.addBreakpoint(0x8001201c, "Exec", 4, "am3d anim", function()
        if spin_n >= 8 then
            return true
        end
        spin_n = spin_n + 1
        local gpr = PCSX.getRegisters().GPR.n
        note(string.format(
            "anim %d frame %d half %s quot %s",
            spin_n, frame, hex32(gpr.v0), hex32(gpr.a0)))
        return true
    end)
    PCSX.addBreakpoint(0x80012030, "Exec", 4, "am3d anim-out", function()
        if copy_n >= 8 then
            return true
        end
        copy_n = copy_n + 1
        local gpr = PCSX.getRegisters().GPR.n
        note(string.format("stored %d frame %d v0 %s", copy_n, frame, hex32(gpr.v0)))
        return true
    end)
end

PCSX.Events.createEventListener("GPU::Vsync", function()
    frame = frame + 1
    if not loaded and STATE then
        loaded = true
        local file = Support.File.open(STATE)
        local ok = PCSX.loadSaveState(file)
        print("am3d state " .. tostring(ok))
        if ok == false then
            PCSX.quit(2)
            return
        end
        arm()
    end
    if PAD and frame == 8 then
        PCSX.SIO0.slots[1].pads[1].setOverride(PAD)
    end
    flush(false)
    if frame >= FRAMES then
        local actor = 0x80139f54
        note(string.format(
            "end x %s z %s vel %s smooth %s pad %s speed %s low %s high %s",
            hex32(u32(actor + 0x18)), hex32(u32(actor + 0x1c)),
            hex32(u32(actor + 0x19c)), hex32(u32(actor + 0x2bc)),
            hex32(u32(0x800dd74c)), hex32(u32(0x800ad69c)),
            hex32(u32(0x800a015c)), hex32(u32(0x800a0160))))
        flush(true)
        PCSX.quit(0)
    end
end)
