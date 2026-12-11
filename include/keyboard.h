#ifndef KEYBOARD_H
#define KEYBOARD_H

#include <stdbool.h>

#define KEYBOARD_NO_KEY (-1)
#define KEYBOARD_CLOSED (-2)

bool keyboard_is_interactive(void);
bool keyboard_init(void);
int keyboard_poll(int timeout_ms);
void keyboard_close(void);

#endif
