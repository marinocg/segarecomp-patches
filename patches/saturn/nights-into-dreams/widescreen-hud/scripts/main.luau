-- Three things sit at a fixed place in every stage: the panel with the spheres and the Ideya at the
-- top left, the score at the top right and the bar of the drill dash at the bottom left. The time in
-- the middle stays there. The panel's textures lie elsewhere in each stage, so it is known by its
-- place and by how it is drawn; the digits and the bar always use the same ones.
local DIGITS = { 0x28180, 0x288ff }
local BAR = { 0x29fe0, 0x2a2ff }

local function inside(index, left, top, right, bottom)
    local get = sega.drawing.get
    return get(index, "left") >= left and get(index, "right") <= right and get(index, "top") >= top and get(index, "bottom") <= bottom
end

function render(frame)
    local count = sega.drawing.count()
    if count == 0 then
        return
    end
    local index = sega.drawing.find(0, "source", DIGITS[1], DIGITS[2])
    while index do
        if inside(index, 216, 8, 336, 46) then
            sega.drawing.pin(index, "right")
        end
        index = sega.drawing.find(index + 1, "source", DIGITS[1], DIGITS[2])
    end
    index = sega.drawing.find(0, "source", BAR[1], BAR[2])
    while index do
        if inside(index, 12, 194, 132, 212) then
            sega.drawing.pin(index, "left")
        end
        index = sega.drawing.find(index + 1, "source", BAR[1], BAR[2])
    end
    -- From the panel's first part on, only the status display is drawn.
    index = sega.drawing.find(0, "mode", 0x88, 0x88)
    while index and not inside(index, 20, 14, 130, 56) do
        index = sega.drawing.find(index + 1, "mode", 0x88, 0x88)
    end
    while index and index < count do
        if inside(index, 20, 14, 130, 56) then
            sega.drawing.pin(index, "left")
        end
        index = index + 1
    end
end
