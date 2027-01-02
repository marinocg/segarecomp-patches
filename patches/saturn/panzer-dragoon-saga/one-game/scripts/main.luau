-- The game asks for another disc with one of four screens, and waits there for the drive to be opened.
local SCREEN = 0x525f8 -- which part of the game runs
local DRIVE = 0x52648 -- the disc the program found in the drive, from 0
local LOADING = 0x4a -- the list of saves
local FIRST_ASK = 0x4b -- "Please switch to Disk 1"; the next three ask for the others
local START = 0x800

local shown = 0 -- frames the request has been on screen
local resume = false -- a disc was changed: back to the list of saves

local function read(offset, width)
    return sega.mem.read("sh2.high_ram", offset, width)
end

function frame_end(frame)
    local screen = read(SCREEN, 2)
    local wanted = screen - FIRST_ASK + 1
    if wanted >= 1 and wanted <= sega.disc.count() and read(DRIVE, 4) == sega.disc.number() - 1 then
        shown = shown + 1
        if shown == 120 and wanted ~= sega.disc.number() then
            resume = true
            sega.disc.change(wanted)
        end
    else
        shown = 0
    end
    if screen == LOADING then
        resume = false
    end
end

-- From the console's start to the list of saves without a hand on the pad. Any button ends it.
function input(frame)
    if not resume or frame < 800 then
        return
    end
    if sega.input.get(1) ~= 0 then
        resume = false
    elseif frame % 64 < 8 then
        sega.input.set(1, START)
    end
end

-- The radar is drawn last, from its base on. Hidden, it waits 80 dots to the right of its place.
function render(frame)
    local base = sega.drawing.find(0, "source", 0x1e440, 0x1e440)
    if not base or sega.drawing.get(base, "color") ~= 0x5048 then
        return
    end
    for i = base, sega.drawing.count() - 1 do
        if sega.drawing.get(i, "left") >= 230 and sega.drawing.get(i, "bottom") < 90 then
            sega.drawing.pin(i, "right")
        end
    end
end
