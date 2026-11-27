-- Log the animation quotient operands. Output stays under build/.
local STATE = os.getenv("PCSX_STATE")
local OUT = os.getenv("PCSX_OUT")
local FRAMES = tonumber(os.getenv("PCSX_FRAMES") or "40")
local frame, loaded, n, lines = 0, false, 0, {}
local function note(t) lines[#lines+1]=t; print(t) end
local function hex(v) return string.format("0x%08x", tonumber(v) % 4294967296) end
PCSX.Events.createEventListener("GPU::Vsync", function()
    frame = frame + 1
    if not loaded then
        loaded = true
        PCSX.loadSaveState(Support.File.open(STATE))
        PCSX.addBreakpoint(0x80012014, "Exec", 4, "am3d quot", function()
            if n >= 6 then return true end
            n = n + 1
            local g = PCSX.getRegisters().GPR.n
            note(string.format("quot %d a0 %s v0 %s a1 %s", n, hex(g.a0), hex(g.v0), hex(g.a1)))
            return true
        end)
        if os.getenv("PCSX_PAD") then
            -- held from frame 8 by the loop below
        end
    end
    if os.getenv("PCSX_PAD") and frame == 8 then
        PCSX.SIO0.slots[1].pads[1].setOverride(tonumber(os.getenv("PCSX_PAD")))
    end
    if frame >= FRAMES then
        local f = io.open(OUT, "w")
        f:write(table.concat(lines, "\n") .. "\n")
        f:close()
        PCSX.quit(0)
    end
end)
