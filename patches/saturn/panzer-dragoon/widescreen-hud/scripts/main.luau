-- The status display is drawn last, from textures that lie at the same place in every episode.
-- Everything else in the picture stays where it is.
local BARS = { { 0x27fc0, 0x28200 }, { 0x12f20, 0x12fff } } -- the player's energy, the boss's
local RADAR = { { 0x27ea0, 0x27fbf }, { 0x28201, 0x2843f } } -- the disc, the sweep, the dots

local function pin(parts, side)
    for _, range in parts do
        local index = sega.drawing.find(0, "source", range[1], range[2])
        while index do
            sega.drawing.pin(index, side)
            index = sega.drawing.find(index + 1, "source", range[1], range[2])
        end
    end
end

function render(frame)
    if sega.drawing.count() > 0 then
        pin(BARS, "left")
        pin(RADAR, "right")
    end
end
