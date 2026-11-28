-- Stop at 0x8007f3c8 after an Alpine savestate load. Log a0-a3, CP2C 24-26, and eight words at a0.
-- PCSX-Redux Lua. Output stays under build/. Do not commit it.
--
--   PCSX_STATE   savestate (required)
--   PCSX_FRAMES  quit after this many VSyncs without a hit (default 240)
--   PCSX_PC      execution address (default 0x8007f3c8)
--   PCSX_OUT     JSONL report path

local TARGET_PC = tonumber(os.getenv("PCSX_PC") or "0x8007f3c8")
local STATE = os.getenv("PCSX_STATE")
local FRAMES = tonumber(os.getenv("PCSX_FRAMES") or "240")
local OUT = os.getenv("PCSX_OUT") or "build/research/behavior/render-entry-capture.jsonl"

local function hex32(value)
    return string.format("0x%08x", tonumber(value) % 4294967296)
end

local function ensure_parent(path)
    local parent = string.match(path, "^(.*)/[^/]+$")
    if parent and parent ~= "" and os.execute then
        os.execute("mkdir -p " .. string.format("%q", parent))
    end
end

local function ram_readable(address)
    address = tonumber(address)
    if not address then
        return false
    end
    if address % 4 ~= 0 then
        return false
    end
    if address >= 0x80000000 and address <= 0x801ffffc then
        return true
    end
    if address >= 0x1f800000 and address <= 0x1f8003f8 then
        return true
    end
    return false
end

local function read_word(mem, address)
    return tonumber(mem:readU32At(address)) % 4294967296
end

local function append_json(line)
    ensure_parent(OUT)
    local file = io.open(OUT, "a")
    if not file then
        error("cannot open " .. OUT)
    end
    file:write(line .. "\n")
    file:close()
    print(line)
end

local frame = 0
local loaded = false
local armed = false
local captured = false

local function flush_status(kind, detail)
    local parts = {
        '"event":"' .. kind .. '"',
        '"frame":' .. tostring(frame),
        '"pc_target":"' .. hex32(TARGET_PC) .. '"',
    }
    if detail then
        parts[#parts + 1] = '"detail":"' .. detail .. '"'
    end
    append_json("{" .. table.concat(parts, ",") .. "}")
end

local function on_target_hit()
    if captured then
        return true
    end
    captured = true
    local regs = PCSX.getRegisters()
    local gpr = regs.GPR.n
    local mem = PCSX.getMemoryAsFile()
    local a0 = tonumber(gpr.a0)
    local word_parts = {}
  local a0_ok = ram_readable(a0)
    if a0_ok then
        for i = 0, 7 do
            local ok, value = pcall(read_word, mem, a0 + i * 4)
            if not ok then
                a0_ok = false
                break
            end
            word_parts[#word_parts + 1] =
                '"w' .. tostring(i) .. '":"' .. hex32(value) .. '"'
        end
    end
    local parts = {
        '"event":"hit"',
        '"hit":1',
        '"frame":' .. tostring(frame),
        '"pc":"' .. hex32(regs.pc) .. '"',
        '"ra":"' .. hex32(gpr.ra) .. '"',
        '"a0":"' .. hex32(a0) .. '"',
        '"a1":"' .. hex32(gpr.a1) .. '"',
        '"a2":"' .. hex32(gpr.a2) .. '"',
        '"a3":"' .. hex32(gpr.a3) .. '"',
        '"cp2c_ofx":"' .. hex32(regs.CP2C.r[24]) .. '"',
        '"cp2c_ofy":"' .. hex32(regs.CP2C.r[25]) .. '"',
        '"cp2c_h":"' .. hex32(regs.CP2C.r[26]) .. '"',
        '"a0_readable":' .. (a0_ok and "true" or "false"),
    }
    if #word_parts > 0 then
        parts[#parts + 1] = '"a0_words":{' .. table.concat(word_parts, ",") .. "}"
    end
    append_json("{" .. table.concat(parts, ",") .. "}")
    PCSX.quit(0)
    return false
end

local function arm()
    if armed then
        return
    end
    armed = true
    PCSX.addBreakpoint(TARGET_PC, "Exec", 4, "am3d render entry", function()
        local ok, err = pcall(on_target_hit)
        if not ok then
            flush_status("error", tostring(err))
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
            flush_status("state_loaded", STATE)
            arm()
        end
        if captured then
            return
        end
        if frame >= FRAMES then
            flush_status("vsync_limit", tostring(FRAMES))
            PCSX.quit(1)
        end
    end)
    if not ok then
        flush_status("error", tostring(err))
        PCSX.quit(2)
    end
end)