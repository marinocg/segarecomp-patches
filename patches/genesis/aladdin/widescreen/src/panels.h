/* Authored side panels for the screens the game never draws beyond its picture (title, story, help, Jafar's message, Genie bonus, continue, scarab, the cave messages, the ending's night sky, Abu's bonus round). */
#ifndef ALADDIN_PANELS_H
#define ALADDIN_PANELS_H
#include <stdint.h>
#include <segarecomp_mod_genesis.h>
/* Requests the panel asset (assets/panels.aldart) the first time it is called and checks its header and chunk table; 1 when the panels can be drawn. A failure is remembered for the session. */
uint32_t aladdin_panels_load(const SegaModHost *h);
/* The scene this exact frame is (0..PANEL_SCENES-1), or -1 (not a scene, or no margin). */
int32_t aladdin_panels_scene(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp);
/* The planes' colour index (palette line * 16 + colour, backdrop included, sprites ignored) at picture column x (any integer: beside the picture too) of line y. */
uint32_t aladdin_panels_index(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t x, uint32_t y);
/* Before the two calls below: whether this frame is a plain screen (its margins show the frame's own lines and sprites; the panels then leave each line's colour transparent). */
void aladdin_panels_plain(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, uint32_t on);
/* Writes the left panel, recoloured from the frame's CRAM, into an RGBA buffer `buf_w` pixels wide whose column 0 is the left edge of the visible left margin (the fixed HUD overlay's place): the panel's
 * inner min(side, 64) columns end at column side. 1 when written. */
uint32_t aladdin_panels_left(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t s, uint8_t *buf, uint32_t buf_w);
/* Declares bitmap layer `layer` for the right panel (presentation-anchored, touching the picture) and draws it. 1 when drawn. */
uint32_t aladdin_panels_right(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t s, uint32_t layer);
#endif
