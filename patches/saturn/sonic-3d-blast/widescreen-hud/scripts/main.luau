-- In every act the display lies at the same places and uses the same textures: the rings at the top
-- left, the lives at the bottom left and the Flickies at the bottom right. The special stage's own
-- display is in the middle and uses others.
local FIRST, LAST = 0x2a800, 0x2b2ff
local TOP, BOTTOM = 8, 200

-- The title card is made of plain polygons. The game leaves the pieces it does not need just past the
-- right edge of its own picture, where widescreen would show them.
local EDGE = 320
local CARD_FIRST, CARD_LAST = 0x7131, 0x713e

function render(frame)
    local get = sega.drawing.get
    local index = sega.drawing.find(0, "source", FIRST, LAST)
    while index do
        local top, left = get(index, "top"), get(index, "left")
        if top == TOP and left >= 16 and left <= 74 or top == BOTTOM and left >= 16 and left <= 48 then
            sega.drawing.pin(index, "left")
        elseif top == BOTTOM and left >= 224 and left <= 288 then
            sega.drawing.pin(index, "right")
        end
        index = sega.drawing.find(index + 1, "source", FIRST, LAST)
    end
    index = sega.drawing.find(0, "color", CARD_FIRST, CARD_LAST)
    while index do
        if get(index, "flags") % 2 == 0 and get(index, "left") >= EDGE then
            sega.drawing.hide(index)
        end
        index = sega.drawing.find(index + 1, "color", CARD_FIRST, CARD_LAST)
    end
end
