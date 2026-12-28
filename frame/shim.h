// Lets the program draw its own title bar. X11 only, one window.
#pragma once
#include <stdint.h>

// Takes the desktop's title bar off this process's window and makes its top bar and edges move and resize it. The
// bar ends `bar_right` pixels from the right side. 0 if there is no such window, as on Wayland. Call it before the
// window is shown, or the old title bar is seen for a moment.
int32_t blood_frame_open(uint32_t bar_height, uint32_t bar_right, uint32_t edge);
void blood_frame_minimize(void);
void blood_frame_maximize(void);
