/* The cars, sculpted from fine blocks: profiles along the car, a cross-section over them, then the details. z = 0 is the tail. */
#ifndef VOXEL_DRIVE_CARS_H
#define VOXEL_DRIVE_CARS_H
#include "src/voxel.h"
void car_wreck(void); /* the player's, with nothing where its three lids were */
enum { LID_BONNET, LID_ENGINE, LID_DOOR, LIDS };
void car_lid(int lid, int inside); /* one of them, flat: white outside, to be painted, or its inside. Its hinge is at the near end */
#define HERO_UNIT 0.75f
#define HERO_REAR 34   /* the axles, in blocks from the tail */
#define HERO_FRONT 178 /* the car is 224 long */
#define TRAFFIC_UNIT 1.02f
void car_hero(void);
void car_crew(void);                    /* the two in it, in the same place */
void car_figure(int woman, int sits); /* and out of it; FIGURE_UNIT */
#define FIGURE_UNIT 1.15f
void car_wheel(void); /* 38 blocks across, its middle on the axle */
void car_hair(int k);
void car_coupe(void);
void car_roadster(void);
void car_beetle(void);
void car_flatsix(void);
#endif
