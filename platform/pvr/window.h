/* What shows the picture: on Linux a window (window.cpp), on the Dreamcast the television (platform/dreamcast/console.cpp). */
#ifndef WINDOW_H
#define WINDOW_H
bool WindowOpen();
void WindowShot(const char * name);   // saves the last picture
#endif
