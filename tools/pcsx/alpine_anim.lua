-- Dump the animation record FUN_80011da0 reads during one Up hold.
-- Output stays under build/. Rewrites PCSX_OUT on each note and VSync.
-- Host check: python3 tools/pcsx/simulate_incremental_flush.py

local INC_DIR = (function()
    local s = debug.getinfo(1, "S").source
    if s:sub(1, 1) == "@" then
        s = s:sub(2)
    end
    return s:match("^(.*)/") or "."
end)()
local inc = dofile(INC_DIR .. "/incremental_out.lua")

local function env_string(name)
    local value = os.getenv(name)
    if value == nil or value == "" then
        return nil
    end
    return value
end

local STATE = env_string("PCSX_STATE")
local OUT = env_string("PCSX_OUT") or "build/research/behavior/alpine-control/anim-record.txt"
local FRAMES = tonumber(env_string("PCSX_FRAMES") or "40")
local PAD = tonumber(env_string("PCSX_PAD") or "")
local frame, loaded, n, lines = 0, false, 0, {}

local function flush(complete)
    inc.flush_text(OUT, lines, complete, frame, FRAMES)
end

local function note(text)
    lines[#lines + 1] = text
    print(text)
    flush(false)
end

local function hex32(value)
    return string.format("%08x", tonumber(value) % 4294967296)
end

local function half_at(addr)
    local mem = PCSX.getMemoryAsFile()
    local aligned = addr - (addr % 4)
    local word = tonumber(mem:readU32At(aligned))
    local shift = (addr % 4) * 8
    local half = math.floor(word / (2 ^ shift)) % 65536
    if half >= 32768 then
        half = half - 65536
    end
    return half
end

local function byte_at(addr)
    local half = half_at(addr - (addr % 2))
    if addr % 2 == 1 then
        return math.floor(half / 256) % 256
    end
    return half % 256
end

PCSX.Events.createEventListener("GPU::Vsync", function()
    frame = frame + 1
    if not loaded and STATE then
        loaded = true
        local ok = PCSX.loadSaveState(Support.File.open(STATE))
        print("am3d state " .. tostring(ok))
        PCSX.addBreakpoint(0x80011fb4, "Exec", 4, "am3d anim", function()
            if n >= 8 then
                return true
            end
            n = n + 1
            local gpr = PCSX.getRegisters().GPR.n
            local sp = tonumber(gpr.sp)
            local obj = tonumber(gpr.s0)
            local anim = tonumber(gpr.s1)
            note(string.format(
                "n %d frame %d obj %s anim %s idx %d time %d flag %d budget %s dur %s halves %d %d %d",
                n, frame, hex32(obj), hex32(anim),
                byte_at(obj + 31), half_at(obj + 28), byte_at(obj + 32),
                hex32(gpr.s3), hex32(gpr.a1),
                half_at(sp + 16), half_at(sp + 18), half_at(sp + 20)))
            if n == 1 then
                local mem = PCSX.getMemoryAsFile()
                local dur = tonumber(mem:readU32At(anim + 28))
                local deltas = tonumber(mem:readU32At(anim + 32))
                note(string.format("tables dur %s delta %s count %d", hex32(dur), hex32(deltas), byte_at(anim + 12)))
                local durs = {}
                for i = 0, 9 do
                    durs[#durs + 1] = tostring(half_at(dur + i * 2))
                end
                note("durations " .. table.concat(durs, " "))
                for i = 0, 7 do
                    local base = deltas + i * 8
                    note(string.format("delta %d %d %d %d", i, half_at(base), half_at(base + 2), half_at(base + 4)))
                end
            end
            return true
        end)
    end
    if PAD and frame == 8 then
        PCSX.SIO0.slots[1].pads[1].setOverride(PAD)
    end
    flush(false)
    if frame >= FRAMES then
        flush(true)
        PCSX.quit(0)
    end
end)
