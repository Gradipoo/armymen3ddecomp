-- Replay active-low digital pad words from an owner savestate.
-- PCSX_STATE, PCSX_INPUT, PCSX_WATCH, and PCSX_OUT are local paths.

local function read_words(variable, maximum)
    local source = assert(io.open(assert(os.getenv(variable)), "r"))
    local words = {}
    for token in source:read("*a"):gmatch("%S+") do
        local word = tonumber(token, 16)
        assert(token:match("^%x+$") and word and word <= maximum, "invalid word in " .. variable)
        words[#words + 1] = word
    end
    source:close()
    assert(#words > 0, "empty " .. variable)
    return words
end

local tape = read_words("PCSX_INPUT", 0xffff)
local addresses = read_words("PCSX_WATCH", 0xffffffff)
for _, address in ipairs(addresses) do
    assert(address % 4 == 0 and bit.band(address, 0x1fffffff) < 0x200000, "watch word outside guest RAM")
end
local report = assert(io.open(assert(os.getenv("PCSX_OUT")), "wb"))
report:write("frame\tconnected\tbuttons\tpc")
for _, address in ipairs(addresses) do report:write(string.format("\t%08x", address)) end
report:write("\n")

local frame = 0
local current = 0xffff
local function apply(word)
    local pad = PCSX.SIO0.slots[1].pads[1]
    local changed = bit.bxor(current, word)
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
    current = word
end

phase6_tape_listener = PCSX.Events.createEventListener("GPU::Vsync", function()
    local ok, err = pcall(function()
        if frame == 0 then
            assert(PCSX.loadSaveState(Support.File.open(assert(os.getenv("PCSX_STATE")))))
        else
            local pc = tonumber(PCSX.getRegisters().pc) % 4294967296
            report:write(string.format("%d\t1\t%04x\t%08x", frame, current, pc))
            local memory = PCSX.getMemoryAsFile()
            for _, address in ipairs(addresses) do
                report:write(string.format("\t%08x", tonumber(memory:readU32At(address)) % 4294967296))
            end
            report:write("\n")
        end
        if frame == #tape then
            apply(0xffff)
            assert(report:close())
            PCSX.quit(0)
        else
            frame = frame + 1
            apply(tape[frame])
        end
    end)
    if not ok then
        io.stderr:write(tostring(err) .. "\n")
        PCSX.quit(2)
    end
end)
