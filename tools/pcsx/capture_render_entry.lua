-- Stop at PCSX_PC after an Alpine savestate load. Log a0-a3, CP2C 24-26, and words at a0 or an actor.
-- PCSX-Redux Lua. Output stays under build/. Do not commit it.
--
--   PCSX_STATE       savestate (required)
--   PCSX_FRAMES      quit after this many VSyncs without a hit (default 240)
--   PCSX_PC          execution address (default 0x8007f3c8)
--   PCSX_LW_PC       optional second stop; loads actor from a0 and dumps PCSX_ACTOR_WORDS there
--   PCSX_ACTOR_WORDS word dump count at the lw load (default 8; a0 dump when PCSX_LW_PC unset)
--   PCSX_OUT         JSONL report path
--
-- On hit, also reads the live word at 0x800a8468. When that word is a main RAM
-- or scratchpad pointer (not 0 or 0xc0), dumps 16 words there.

local TARGET_PC = tonumber(os.getenv("PCSX_PC") or "0x8007f3c8")
local LW_PC = tonumber(os.getenv("PCSX_LW_PC") or "")
local STATE = os.getenv("PCSX_STATE")
local FRAMES = tonumber(os.getenv("PCSX_FRAMES") or "240")
local OUT = os.getenv("PCSX_OUT") or "build/research/behavior/render-entry-capture.jsonl"
local ACTOR_WORDS = tonumber(os.getenv("PCSX_ACTOR_WORDS") or "8")
local SUBMIT_GLOBAL_ADDR = 0x800a8468
local SUBMIT_PTR_WORDS = tonumber(os.getenv("PCSX_PTR_WORDS") or "80")
local EXTRA_ADDR = tonumber(os.getenv("PCSX_EXTRA_ADDR") or "0") or 0
local EXTRA_WORDS = tonumber(os.getenv("PCSX_EXTRA_WORDS") or "0") or 0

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
local entry_a0 = nil
local lw_armed = false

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

local function global_ptr_ok(word)
    word = tonumber(word)
    if not word then
        return false
    end
    if word == 0 or word == 0xc0 then
        return false
    end
    return ram_readable(word)
end

local dump_words

local function dump_words_impl(mem, base, count)
    local word_parts = {}
    local ok_all = ram_readable(base)
    if ok_all then
        for i = 0, count - 1 do
            local ok, value = pcall(read_word, mem, base + i * 4)
            if not ok then
                ok_all = false
                break
            end
            word_parts[#word_parts + 1] =
                '"w' .. tostring(i) .. '":"' .. hex32(value) .. '"'
        end
    end
    return ok_all, word_parts
end

dump_words = dump_words_impl

local function capture_submit_global(mem)
    local global_word = nil
    local ok, value = pcall(read_word, mem, SUBMIT_GLOBAL_ADDR)
    if ok then
        global_word = value
    end
    local ptr_ok = false
    local ptr_parts = {}
    if global_word and global_ptr_ok(global_word) then
        ptr_ok, ptr_parts = dump_words(mem, global_word, SUBMIT_PTR_WORDS)
    end
    return global_word, ptr_ok, ptr_parts
end

local function finish_capture(regs, gpr, mem, a0, actor_ptr, actor_words_ok, actor_word_parts)
    captured = true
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
    }
    if entry_a0 then
        parts[#parts + 1] = '"entry_a0":"' .. hex32(entry_a0) .. '"'
    end
    if actor_ptr then
        parts[#parts + 1] = '"lw_actor":"' .. hex32(actor_ptr) .. '"'
        parts[#parts + 1] =
            '"actor_readable":' .. (actor_words_ok and "true" or "false")
        if #actor_word_parts > 0 then
            parts[#parts + 1] =
                '"actor_words":{' .. table.concat(actor_word_parts, ",") .. "}"
        end
    else
        local a0_ok, word_parts = dump_words(mem, a0, ACTOR_WORDS)
        parts[#parts + 1] = '"a0_readable":' .. (a0_ok and "true" or "false")
        if #word_parts > 0 then
            parts[#parts + 1] = '"a0_words":{' .. table.concat(word_parts, ",") .. "}"
        end
    end
    if EXTRA_ADDR ~= 0 and EXTRA_WORDS > 0 then
        local extra_ok, extra_parts = dump_words(mem, EXTRA_ADDR, EXTRA_WORDS)
        parts[#parts + 1] = '"extra_addr":"' .. hex32(EXTRA_ADDR) .. '"'
        parts[#parts + 1] = '"extra_readable":' .. (extra_ok and "true" or "false")
        if #extra_parts > 0 then
            parts[#parts + 1] =
                '"extra_words":{' .. table.concat(extra_parts, ",") .. "}"
        end
    end
    local global_word, global_ptr_ok, global_ptr_parts =
        capture_submit_global(mem)
    if global_word then
        parts[#parts + 1] =
            '"global_800a8468":"' .. hex32(global_word) .. '"'
        parts[#parts + 1] =
            '"global_ptr_readable":' .. (global_ptr_ok and "true" or "false")
        if #global_ptr_parts > 0 then
            parts[#parts + 1] = '"global_ptr_words":{'
                .. table.concat(global_ptr_parts, ",") .. "}"
        end
    end
    append_json("{" .. table.concat(parts, ",") .. "}")
    PCSX.quit(0)
    return false
end

local function on_lw_hit()
    if captured then
        return true
    end
    local regs = PCSX.getRegisters()
    local gpr = regs.GPR.n
    local mem = PCSX.getMemoryAsFile()
    local a0 = tonumber(gpr.a0)
    local actor_ptr = nil
    local actor_words_ok = false
    local actor_word_parts = {}
    if ram_readable(a0) then
        local ok, value = pcall(read_word, mem, a0)
        if ok then
            actor_ptr = value
            actor_words_ok, actor_word_parts =
                dump_words(mem, actor_ptr, ACTOR_WORDS)
        end
    end
    return finish_capture(regs, gpr, mem, a0, actor_ptr, actor_words_ok, actor_word_parts)
end

local function arm_lw()
    if lw_armed or not LW_PC then
        return
    end
    lw_armed = true
    PCSX.addBreakpoint(LW_PC, "Exec", 4, "am3d lw actor", function()
        local ok, err = pcall(on_lw_hit)
        if not ok then
            flush_status("error", tostring(err))
            PCSX.quit(2)
            return false
        end
        return err
    end)
end

local function on_target_hit()
    if captured then
        return true
    end
    local regs = PCSX.getRegisters()
    local gpr = regs.GPR.n
    local mem = PCSX.getMemoryAsFile()
    local a0 = tonumber(gpr.a0)
    if LW_PC then
        entry_a0 = a0
        append_json(
            "{"
                .. '"event":"entry"'
                .. ',"frame":' .. tostring(frame)
                .. ',"pc":"' .. hex32(regs.pc) .. '"'
                .. ',"a0":"' .. hex32(a0) .. '"'
                .. "}"
        )
        arm_lw()
        return true
    end
    return finish_capture(regs, gpr, mem, a0, nil, false, {})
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