#include "keyboard.h"
#include <errno.h>
#include <poll.h>
#include <stdio.h>
#include <termios.h>
#include <unistd.h>

static struct termios original_mode;
static bool mode_changed = false;
static int escape_state = 0;

bool keyboard_is_interactive(void)
{
    return isatty(STDIN_FILENO) == 1;
}

bool keyboard_init(void)
{
    if (mode_changed) return true;
    if (!keyboard_is_interactive()) return false;
    if (tcgetattr(STDIN_FILENO, &original_mode) == -1) return false;

    struct termios mode = original_mode;
    mode.c_lflag &= ~(ICANON | ECHO);
    mode.c_lflag |= ISIG;
    mode.c_cc[VMIN] = 1;
    mode.c_cc[VTIME] = 0;
    if (tcsetattr(STDIN_FILENO, TCSANOW, &mode) == -1) return false;
    mode_changed = true;
    return true;
}

int keyboard_poll(int timeout_ms)
{
    if (!mode_changed) return KEYBOARD_CLOSED;
    struct pollfd input = { .fd = STDIN_FILENO, .events = POLLIN };
    int result = poll(&input, 1, timeout_ms);
    if (result == 0)
    {
        escape_state = 0;
        return KEYBOARD_NO_KEY;
    }
    if (result < 0) return errno == EINTR ? KEYBOARD_NO_KEY : KEYBOARD_CLOSED;
    if (input.revents & POLLIN)
    {
        unsigned char key;
        ssize_t count = read(STDIN_FILENO, &key, 1);
        if (count == 1)
        {
            if (key == 27)
            {
                escape_state = 1;
                return KEYBOARD_NO_KEY;
            }
            if (escape_state == 1)
            {
                escape_state = (key == '[' || key == 'O') ? 2 : 0;
                if (escape_state == 2) return KEYBOARD_NO_KEY;
            }
            else if (escape_state == 2)
            {
                if (key >= 0x40 && key <= 0x7e) escape_state = 0;
                return KEYBOARD_NO_KEY;
            }
            return key;
        }
        if (count < 0 && errno == EINTR) return KEYBOARD_NO_KEY;
    }
    return KEYBOARD_CLOSED;
}

void keyboard_close(void)
{
    if (!mode_changed) return;
    int result;
    do
    {
        result = tcsetattr(STDIN_FILENO, TCSANOW, &original_mode);
    } while(result == -1 && errno == EINTR);
    if (result == -1) perror("[WARNING] Cannot restore terminal settings");
    else mode_changed = false;
}
