-- Replay active-low digital pad words from an owner savestate.
-- PCSX_STATE, PCSX_INPUT, PCSX_WATCH, and PCSX_OUT are local paths.
-- PCSX_INPUT2 is pad 2. Omit it to leave port 2 released.

local function read_words(variable, maximum, optional)
    local path = os.getenv(variable)
    if not path then
        if optional then return {} end
        error("missing " .. variable)
    end
    local source = assert(io.open(path, "r"))
    local words = {}
    for token in source:read("*a"):gmatch("%S+") do
        local word = tonumber(token, 16)
        assert(token:match("^%x+$") and word and word <= maximum, "invalid word in " .. variable)
        words[#words + 1] = word
    end
    source:close()
    if optional and #words == 0 then return words end
    assert(#words > 0, "empty " .. variable)
    return words
end

local tape = read_words("PCSX_INPUT", 0xffff)
local tape2 = read_words("PCSX_INPUT2", 0xffff, true)
if #tape2 > 0 then
    assert(#tape2 == #tape, "PCSX_INPUT2 length must match PCSX_INPUT")
end
local addresses = read_words("PCSX_WATCH", 0xffffffff)
for _, address in ipairs(addresses) do
    assert(address % 4 == 0 and bit.band(address, 0x1fffffff) < 0x200000, "watch word outside guest RAM")
end
local report = assert(io.open(assert(os.getenv("PCSX_OUT")), "wb"))
report:write("frame\tconnected\tbuttons\tbuttons2\tpc")
for _, address in ipairs(addresses) do report:write(string.format("\t%08x", address)) end
report:write("\n")

local frame = 0
local current = 0xffff
local current2 = 0xffff
local function apply_slot(slot, previous, word)
    local pad = PCSX.SIO0.slots[slot].pads[1]
    local changed = bit.bxor(previous, word)
    for offset = 0, 15 do
        local mask = bit.lshift(1, offset)
        if bit.band(changed, mask) ~= 0 then
            if bit.band(word, mask) == 0 then
                pad.setOverride(offset)
            else
                pad.clearOverride(offset)
            end
        end
    end
    return word
end

phase6_tape_listener = PCSX.Events.createEventListener("GPU::Vsync", function()
    local ok, err = pcall(function()
        if frame == 0 then
            assert(PCSX.loadSaveState(Support.File.open(assert(os.getenv("PCSX_STATE")))))
        else
            local pc = tonumber(PCSX.getRegisters().pc) % 4294967296
            report:write(string.format("%d\t1\t%04x\t%04x\t%08x", frame, current, current2, pc))
            local memory = PCSX.getMemoryAsFile()
            for _, address in ipairs(addresses) do
                report:write(string.format("\t%08x", tonumber(memory:readU32At(address)) % 4294967296))
            end
            report:write("\n")
        end
        if frame == #tape then
            current = apply_slot(1, current, 0xffff)
            current2 = apply_slot(2, current2, 0xffff)
            assert(report:close())
            PCSX.quit(0)
        else
            frame = frame + 1
            current = apply_slot(1, current, tape[frame])
            local next2 = 0xffff
            if #tape2 > 0 then next2 = tape2[frame] end
            current2 = apply_slot(2, current2, next2)
        end
    end)
    if not ok then
        io.stderr:write(tostring(err) .. "\n")
        PCSX.quit(2)
    end
end)
