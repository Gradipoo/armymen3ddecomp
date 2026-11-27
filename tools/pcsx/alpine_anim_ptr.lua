-- Log where FUN_80011da0 loads the animation pointer.
local STATE = os.getenv("PCSX_STATE")
local OUT = os.getenv("PCSX_OUT")
local frame, armed, lines = 0, false, {}
local function note(t)
    lines[#lines + 1] = t
    print(t)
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
        if os.getenv("PCSX_PAD") then
            -- pressed later
        end
    end
    if os.getenv("PCSX_PAD") and frame == 8 then
        PCSX.SIO0.slots[1].pads[1].setOverride(tonumber(os.getenv("PCSX_PAD")))
    end
    if frame >= 20 then
        local f = io.open(OUT, "w")
        f:write(table.concat(lines, "\n") .. "\n")
        f:close()
        PCSX.quit(0)
    end
end)
