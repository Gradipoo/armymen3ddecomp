-- First SetColorMatrix at 0x8008c46c after the soldier submit at 0x800216e0.
-- Do not follow the BIOS vector. One submit gate, one SetColorMatrix hit, then quit.
--
--   PCSX_STATE  savestate (required)
--   PCSX_FRAMES VSync cap (default 30)
--   PCSX_OUT    JSONL report path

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
local OUT =
    env_string("PCSX_OUT")
    or "build/research/behavior/setcolor-check/report.jsonl"

local SUBMIT_PC = 0x800216e0
local SETCOLOR_PC = 0x8008c46c

local function hex32(value)
    return string.format("0x%08x", tonumber(value) % 4294967296)
end

local frame = 0
local loaded = false
local armed = false
local done = false
local submit_seen = false
local setcolor_hit = false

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
            .. " submit="
            .. (submit_seen and "1" or "0")
            .. " hit="
            .. (setcolor_hit and "1" or "0")
            .. "\n"
    )
    file:close()
    print(report_lines[#report_lines])
end

local function read_word(mem, address)
    return tonumber(mem:readU32At(address)) % 4294967296
end

local function read_matrix_words(mem, base)
    local words = {}
    for i = 0, 4 do
        words[#words + 1] = hex32(read_word(mem, base + i * 4))
    end
    return words
end

local function on_submit_hit()
    if submit_seen then
        return true
    end
    submit_seen = true
    local regs = PCSX.getRegisters()
    local gpr = regs.GPR.n
    append_event({
        event = "submit_seen",
        frame = frame,
        pc = hex32(regs.pc),
        a0 = hex32(gpr.a0),
        sp = hex32(gpr.sp),
        ra = hex32(gpr.ra),
    })
    return true
end

local function on_setcolor_hit()
    if not submit_seen or setcolor_hit then
        return true
    end
    setcolor_hit = true
    done = true
    local regs = PCSX.getRegisters()
    local gpr = regs.GPR.n
    local mem = PCSX.getMemoryAsFile()
    local a0 = tonumber(gpr.a0) % 4294967296
    local words = read_matrix_words(mem, a0)
    append_event({
        event = "setcolor_matrix",
        frame = frame,
        pc = hex32(regs.pc),
        a0 = hex32(a0),
        sp = hex32(gpr.sp),
        ra = hex32(gpr.ra),
        w0 = words[1],
        w1 = words[2],
        w2 = words[3],
        w3 = words[4],
        w4 = words[5],
    })
    PCSX.quit(0)
    return false
end

local function arm()
    if armed then
        return
    end
    armed = true
    PCSX.addBreakpoint(SUBMIT_PC, "Exec", 4, "am3d submit gate", function()
        local ok, err = pcall(on_submit_hit)
        if not ok then
            append_event({ event = "error", detail = tostring(err) })
            PCSX.quit(2)
            return false
        end
        return err
    end)
    PCSX.addBreakpoint(SETCOLOR_PC, "Exec", 4, "am3d setcolor after submit", function()
        local ok, err = pcall(on_setcolor_hit)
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
            append_event({
                event = "state_loaded",
                frame = frame,
                state = STATE,
                submit_pc = hex32(SUBMIT_PC),
                setcolor_pc = hex32(SETCOLOR_PC),
            })
            arm()
        end
        if done then
            return
        end
        if frame >= FRAMES then
            done = true
            append_event({
                event = "vsync_limit",
                frame = frame,
                setcolor_pc = hex32(SETCOLOR_PC),
                submit_seen = submit_seen,
                hit = setcolor_hit,
            })
            PCSX.quit(setcolor_hit and 0 or 1)
        end
    end)
    if not ok then
        append_event({ event = "error", detail = tostring(err) })
        PCSX.quit(2)
    end
end)