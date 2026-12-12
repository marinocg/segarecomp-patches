/* Authored side panels for the screens the game never draws beyond its picture (title, story, help, Jafar's message, Genie bonus, continue, scarab). */
#ifndef ALADDIN_PANELS_H
#define ALADDIN_PANELS_H
#include <stdint.h>
#include <segarecomp_mod_genesis.h>
/* Requests the panel asset (assets/panels.aldart) the first time it is called and checks its header and chunk table; 1 when the panels can be drawn. A failure is remembered for the session. */
uint32_t aladdin_panels_load(const SegaModHost *h);
/* The scene this exact frame is (0..PANEL_SCENES-1), or -1 (not a scene, or no margin). */
int32_t aladdin_panels_scene(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp);
/* Writes the left panel, recoloured from the frame's CRAM, into an RGBA buffer `buf_w` pixels wide whose column 0 is the left edge of the visible left margin (the fixed HUD overlay's place): the panel's
 * inner min(side, 64) columns end at column side. 1 when written. */
uint32_t aladdin_panels_left(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t s, uint8_t *buf, uint32_t buf_w);
/* Declares bitmap layer `layer` for the right panel (presentation-anchored, touching the picture) and draws it. 1 when drawn. */
uint32_t aladdin_panels_right(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t s, uint32_t layer);
#endif
