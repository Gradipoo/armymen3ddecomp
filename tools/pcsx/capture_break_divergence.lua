-- Retail path: does execution reach break 0x8001f6b4 from the submit fixture?
-- Stop on the break. Do not follow the BIOS vector.
--
--   PCSX_STATE   savestate (required)
--   PCSX_FRAMES  VSync cap (default 240)
--   PCSX_OUT     report JSONL path
--   PCSX_EXE_OUT optional host path for exe identity line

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
local FRAMES = tonumber(env_string("PCSX_FRAMES") or "240")
local OUT = env_string("PCSX_OUT") or "build/research/behavior/break-divergence/report.jsonl"
local EXE_OUT = env_string("PCSX_EXE_OUT")

local PC_BREAK = 0x8001f6b4
local PC_ADD = 0x80072060
local PC_ADD_NEXT = 0x80072064
local PC_OVERFLOW = 0x80002638
local PC_CALLBACK = 0x8007cc18

local function hex32(value)
    return string.format("0x%08x", tonumber(value) % 4294967296)
end

local frame = 0
local loaded = false
local armed = false
local done = false

local last_pc = "0x00000000"
local callback_hits = 0
local break_hit = false
local add_logged = false
local add_exception = nil
local add_next_armed = false
local overflow_armed = false

local report_lines = {}

local function append_event(obj)
    local parts = {}
    for key, value in pairs(obj) do
        if type(value) == "number" then
            parts[#parts + 1] = '"' .. key .. '":' .. tostring(value)
        elseif type(value) == "boolean" then
            parts[#parts + 1] = '"' .. key .. '":' .. (value and "true" or "false")
        else
            local text = tostring(value)
            text = string.gsub(text, "\\", "\\\\")
            text = string.gsub(text, "\"", "\\\"")
            parts[#parts + 1] = '"' .. key .. '":"' .. text .. '"'
        end
    end
    report_lines[#report_lines + 1] = "{" .. table.concat(parts, ",") .. "}"
    inc.ensure_parent(OUT)
    local file = io.open(OUT, "w")
    if not file then
        error("cannot open " .. OUT)
    end
    for _, line in ipairs(report_lines) do
        file:write(line .. "\n")
    end
    file:write(
        inc.status_line(done, frame, FRAMES)
            .. " break="
            .. (break_hit and "1" or "0")
            .. " callbacks="
            .. tostring(callback_hits)
            .. " last_pc="
            .. last_pc
            .. "\n"
    )
    file:close()
    print(report_lines[#report_lines])
end

local function read_cop0_epc()
    local ok, regs = pcall(PCSX.getRegisters)
    if not ok or not regs then
        return nil
    end
    local cop0 = regs.COP0
    if not cop0 then
        return nil
    end
    local ok_r, r = pcall(function()
        return cop0.r
    end)
    if not ok_r or not r then
        return nil
    end
    local ok_epc, epc = pcall(function()
        return r[14]
    end)
    if ok_epc and epc then
        return tonumber(epc)
    end
    return nil
end

local function read_exe_identity()
    local mem = PCSX.getMemoryAsFile()
    local serial = "unknown"
    local ok, text = pcall(function()
        local bytes = {}
        for i = 0, 15 do
            local b = tonumber(mem:readU8At(0x800f5240 + i))
            if not b or b == 0 then
                break
            end
            bytes[#bytes + 1] = string.char(b % 256)
        end
        return table.concat(bytes)
    end)
    if ok and text and text ~= "" then
        serial = text
    end
    local load_pc = "unknown"
    local ok_pc, pc_word = pcall(function()
        return mem:readU32At(0x80010010)
    end)
    if ok_pc and pc_word then
        load_pc = hex32(pc_word)
    end
    append_event({
        event = "exe_identity",
        serial = serial,
        header_pc = load_pc,
    })
    if EXE_OUT then
        inc.ensure_parent(EXE_OUT)
        local file = io.open(EXE_OUT, "w")
        if file then
            file:write(serial .. " header_pc=" .. load_pc .. "\n")
            file:close()
        end
    end
end

local function on_callback_hit()
    callback_hits = callback_hits + 1
    append_event({
        event = "callback",
        hit = callback_hits,
        frame = frame,
        pc = hex32(PC_CALLBACK),
    })
    return true
end

local function on_overflow_hit()
    if not overflow_armed or add_exception ~= nil then
        return true
    end
    local epc = read_cop0_epc()
    if epc == PC_ADD then
        add_exception = true
        append_event({
            event = "add_overflow",
            frame = frame,
            pc = hex32(PC_OVERFLOW),
            epc = hex32(epc),
            exception = true,
        })
    end
    return true
end

local function on_add_next_hit()
    if not add_next_armed or add_exception ~= nil then
        return true
    end
    add_exception = false
    local regs = PCSX.getRegisters()
    local gpr = regs.GPR.n
    append_event({
        event = "add_after",
        frame = frame,
        pc = hex32(PC_ADD_NEXT),
        s1 = hex32(gpr.s1),
        exception = false,
    })
    add_next_armed = false
    overflow_armed = false
    return true
end

local function on_add_hit()
    if add_logged then
        return true
    end
    add_logged = true
    local regs = PCSX.getRegisters()
    local gpr = regs.GPR.n
    local v0 = tonumber(gpr.v0)
    local s0 = tonumber(gpr.s0)
    local s1 = tonumber(gpr.s1)
    append_event({
        event = "add",
        frame = frame,
        pc = hex32(PC_ADD),
        v0 = hex32(v0),
        s0 = hex32(s0),
        s1 = hex32(s1),
    })
    add_next_armed = true
    overflow_armed = true
    return true
end

local function on_break_hit()
    if break_hit then
        return false
    end
    break_hit = true
    done = true
    local regs = PCSX.getRegisters()
    local gpr = regs.GPR.n
    local hi = nil
    local lo = nil
    local ok_hi, hi_val = pcall(function()
        return gpr.hi
    end)
    if ok_hi and hi_val then
        hi = hex32(hi_val)
    end
    local ok_lo, lo_val = pcall(function()
        return gpr.lo
    end)
    if ok_lo and lo_val then
        lo = hex32(lo_val)
    end
    local row = {
        event = "break",
        frame = frame,
        pc = hex32(regs.pc),
        ra = hex32(gpr.ra),
        a0 = hex32(gpr.a0),
        a2 = hex32(gpr.a2),
    }
    if hi then
        row.hi = hi
    end
    if lo then
        row.lo = lo
    end
    append_event(row)
    PCSX.quit(0)
    return false
end

local function arm()
    if armed then
        return
    end
    armed = true
    PCSX.addBreakpoint(PC_BREAK, "Exec", 4, "am3d break", function()
        local ok, err = pcall(on_break_hit)
        if not ok then
            append_event({ event = "error", detail = tostring(err) })
            PCSX.quit(2)
            return false
        end
        return err
    end)
    PCSX.addBreakpoint(PC_ADD, "Exec", 4, "am3d add", function()
        local ok, err = pcall(on_add_hit)
        if not ok then
            append_event({ event = "error", detail = tostring(err) })
            PCSX.quit(2)
            return false
        end
        return err
    end)
    PCSX.addBreakpoint(PC_ADD_NEXT, "Exec", 4, "am3d add next", function()
        local ok, err = pcall(on_add_next_hit)
        if not ok then
            append_event({ event = "error", detail = tostring(err) })
            PCSX.quit(2)
            return false
        end
        return err
    end)
    PCSX.addBreakpoint(PC_OVERFLOW, "Exec", 4, "am3d overflow", function()
        local ok, err = pcall(on_overflow_hit)
        if not ok then
            append_event({ event = "error", detail = tostring(err) })
            PCSX.quit(2)
            return false
        end
        return err
    end)
    PCSX.addBreakpoint(PC_CALLBACK, "Exec", 4, "am3d vsync cb", function()
        local ok, err = pcall(on_callback_hit)
        if not ok then
            append_event({ event = "error", detail = tostring(err) })
            PCSX.quit(2)
            return false
        end
        return err
    end)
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
            append_event({ event = "state_loaded", frame = frame, state = STATE })
            read_exe_identity()
            arm()
        end
        if done then
            return
        end
        local regs = PCSX.getRegisters()
        last_pc = hex32(regs.pc)
        if frame % 10 == 0 or frame == 1 then
            append_event({
                event = "vsync",
                frame = frame,
                last_pc = last_pc,
                callback_hits = callback_hits,
            })
        end
        if frame >= FRAMES then
            done = true
            append_event({
                event = "vsync_limit",
                frame = frame,
                last_pc = last_pc,
                callback_hits = callback_hits,
                break_hit = break_hit,
            })
            PCSX.quit(break_hit and 0 or 1)
        end
    end)
    if not ok then
        append_event({ event = "error", detail = tostring(err) })
        PCSX.quit(2)
    end
end)