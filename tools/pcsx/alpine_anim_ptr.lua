-- Log where FUN_80011da0 loads the animation pointer.
-- Rewrites PCSX_OUT on each note and VSync. Host check: python3 tools/pcsx/simulate_incremental_flush.py
local INC_DIR = (function()
    local s = debug.getinfo(1, "S").source
    if s:sub(1, 1) == "@" then
        s = s:sub(2)
    end
    return s:match("^(.*)/") or "."
end)()
local inc = dofile(INC_DIR .. "/incremental_out.lua")
local STATE = os.getenv("PCSX_STATE")
local OUT = os.getenv("PCSX_OUT")
local FRAMES = tonumber(os.getenv("PCSX_FRAMES") or "20")
local frame, armed, lines = 0, false, {}
local function flush(complete)
    inc.flush_text(OUT, lines, complete, frame, FRAMES)
end
local function note(t)
    lines[#lines + 1] = t
    print(t)
    flush(false)
end
local function hex(v)
    return string.format("%08x", tonumber(v) % 4294967296)
end
PCSX.Events.createEventListener("GPU::Vsync", function()
    frame = frame + 1
    if frame == 2 and STATE and not armed then
        armed = true
        PCSX.loadSaveState(Support.File.open(STATE))
        local n = 0
        PCSX.addBreakpoint(0x80011de4, "Exec", 4, "am3d anim ptr", function()
            if n >= 2 then
                return true
            end
            n = n + 1
            local g = PCSX.getRegisters().GPR.n
            local obj = tonumber(g.s0)
            local entry = tonumber(g.v0)
            local mem = PCSX.getMemoryAsFile()
            note(string.format(
                "obj %s entry %s anim %s slot %08x link %08x",
                hex(obj), hex(entry), hex(g.s1),
                tonumber(mem:readU32At(obj)),
                tonumber(mem:readU32At(tonumber(mem:readU32At(obj))))))
            return true
        end)
    end
    if os.getenv("PCSX_PAD") and frame == 8 then
        PCSX.SIO0.slots[1].pads[1].setOverride(tonumber(os.getenv("PCSX_PAD")))
    end
    flush(false)
    if frame >= FRAMES then
        flush(true)
        PCSX.quit(0)
    end
end)