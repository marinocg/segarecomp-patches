-- Each display is drawn from one sprite on, which always lies at the same place with the same
-- texture. What is drawn after it, in the area of the display, belongs to it.
local RICHTER, ALUCARD = 0x24760, 0x306a0

-- The gauge of the last enemy of a stage: its frame and its bar. Until the fight it waits just past
-- the right edge of the game's own picture, where widescreen would show it.
local FRAME, BAR = 0x24ee0, 0x25ee0

local function at(source, left, top)
    local get = sega.drawing.get
    local index = sega.drawing.find(0, "source", source, source)
    while index do
        if get(index, "left") == left and get(index, "top") == top then
            return index
        end
        index = sega.drawing.find(index + 1, "source", source, source)
    end
end

function render(frame)
    local get, pin = sega.drawing.get, sega.drawing.pin
    local first = at(RICHTER, 2, 24)
    if first then
        for i = first, sega.drawing.count() - 1 do
            local source = get(i, "source")
            if get(i, "left") >= 160 and (source == FRAME or source == BAR) then
                pin(i, "right")
            elseif get(i, "right") < 130 and get(i, "top") >= 20 and get(i, "bottom") < 120 then
                pin(i, "left")
            end
        end
        return
    end
    first = at(ALUCARD, 4, 22)
    if first then
        -- The bar of his health is a plain polygon, drawn just before.
        if first > 0 and get(first - 1, "left") == 40 and get(first - 1, "top") == 29 then
            pin(first - 1, "left")
        end
        for i = first, sega.drawing.count() - 1 do
            if get(i, "right") < 140 and get(i, "top") >= 20 and get(i, "bottom") < 50 then
                pin(i, "left")
            end
        end
    end
end
