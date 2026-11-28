-- One bounded retail run. After the submit entry, log every watched
-- function entry with its arguments. Do not quit on the first call.
-- Do not follow the BIOS vector.
--
--   PCSX_STATE  savestate (required)
--   PCSX_FRAMES VSync cap (default 30)
--   PCSX_OUT    trace path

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
local FRAMES = tonumber(env_string("PCSX_FRAMES") or "30")
local OUT = env_string("PCSX_OUT") or "build/research/behavior/boundaries/retail.txt"

local WATCH = {
    0x800216e0, 0x8008c46c, 0x8007abf8, 0x8007acb0,
    0x8007b128, 0x8007e130, 0x8007afa0, 0x800218e4,
    0x80021bf4, 0x80021d50, 0x80021d60, 0x8001f6b4,
    0x8006444c, 0x8007f3c8, 0x8006f19c, 0x8006f598,
    0x8006f7f0, 0x8006f848,
    0x80070a48, 0x80070ab0,
}

local function hex32(value)
    return string.format("0x%08x", tonumber(value) % 4294967296)
end

local frame = 0
local loaded = false
local armed = false
local done = false
local submit_seen = false
local after_marker = false
local lines = {}
local hits = 0
local fetches = 0

local function flush()
    inc.ensure_parent(OUT)
    local file = io.open(OUT, "w")
    if not file then
        error("cannot open " .. OUT)
    end
    for _, line in ipairs(lines) do
        file:write(line .. "\n")
    end
    file:close()
end

local function on_hit()
    local regs = PCSX.getRegisters()
    local gpr = regs.GPR.n
    local pc = tonumber(regs.pc) % 4294967296
    if pc == 0x800216e0 then
        submit_seen = true
    end
    if not submit_seen then
        return true
    end
    if pc == 0x8006f598 and hex32(gpr.a0) == "0x8006d740" then
        after_marker = true
    end
    if pc == 0x8006f784 and not after_marker then
        return true
    end
    if pc == 0x8006f7f0 or pc == 0x8006f848 then
        local ptr = tonumber(gpr.a0) % 4294967296
        if ptr < 0x8006d7a4 or ptr > 0x8006d7b8 then
            return true
        end
    end
    hits = hits + 1
    if pc == 0x8006f784 then
        fetches = fetches + 1
    end
    lines[#lines + 1] = string.format(
        "enter addr=0x%08x depth=0 n=%d a0=%s a1=%s a2=%s a3=%s sp=%s ra=%s v0=%s t9=%s",
        pc, hits, hex32(gpr.a0), hex32(gpr.a1), hex32(gpr.a2),
        hex32(gpr.a3), hex32(gpr.sp), hex32(gpr.ra), hex32(gpr.v0),
        hex32(gpr.t9)
    )
    if (pc == 0x8006f7f0 or pc == 0x8006f848) and regs.CP2D then
        lines[#lines] = lines[#lines] .. " t0=" .. hex32(gpr.t0) .. " t2=" .. hex32(gpr.t2) .. " at=" .. hex32(gpr.at)
        lines[#lines] = lines[#lines]
            .. " t3=" .. hex32(gpr.t3)
            .. " sxy0=" .. hex32(regs.CP2D.r[12])
            .. " sxy1=" .. hex32(regs.CP2D.r[13])
            .. " sxy2=" .. hex32(regs.CP2D.r[14])
            .. " mac0=" .. hex32(regs.CP2D.r[24])
    end
    if pc == 0x8006f798 then
        lines[#lines] = lines[#lines] .. " t2=" .. hex32(gpr.t2)
    end
    flush()
    print(lines[#lines])
    if pc == 0x8001f6b4 or fetches >= 80 or (after_marker and pc == 0x8007e130) or hits >= 500 then
        done = true
        PCSX.quit(0)
        return false
    end
    return true
end

local function arm()
    if armed then
        return
    end
    armed = true
    for _, pc in ipairs(WATCH) do
        PCSX.addBreakpoint(pc, "Exec", 4, "am3d boundary", function()
            local ok, err = pcall(on_hit)
            if not ok then
                lines[#lines + 1] = "error " .. tostring(err)
                flush()
                PCSX.quit(2)
                return false
            end
            return err
        end)
    end
end

PCSX.Events.createEventListener("GPU::Vsync", function()
    local ok, err = pcall(function()
        frame = frame + 1
        if not loaded then
            if not STATE then
                error("PCSX_STATE is missing")
            end
            loaded = true
            local file = Support.File.open(STATE)
            if not PCSX.loadSaveState(file) then
                error("savestate load failed: " .. STATE)
            end
            arm()
        end
        if done then
            return
        end
        if frame >= FRAMES then
            done = true
            flush()
            PCSX.quit(0)
        end
    end)
    if not ok then
        lines[#lines + 1] = "error " .. tostring(err)
        flush()
        PCSX.quit(2)
    end
end)
