
#ifndef SURVIVOR_H
#define SURVIVOR_H

int loadSurvivor(const char *path);
int loadSurvivorAnimation(const char *path);
void setSurvivorMoving(int moving);
void updateSurvivorAnimation(void);
void drawSurvivor(void);
void unloadSurvivor(void);

#endif
