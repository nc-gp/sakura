#ifndef _WINDOW_
#define _WINDOW_

void DrawFullScreenWindow();
bool WorldToScreen(const float* pflOrigin, float* pflVecScreen);
void ScreenToWorld(float* screen, float* world);

#endif