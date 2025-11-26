#include <varargs.h>
#include "curses.h"

/* implemenatation of the wprintw curses function */

void ow_printw(va_alist)
	va_dcl
{
    char *fmt;
    WINDOW *win;
    va_list args;
    char tmpbuf[512];

    va_start(args);
	win = va_arg(args, char *);
	fmt = va_arg(args, char *);
	vsprintf(tmpbuf, fmt, args);
    va_end(args);
    waddstr(win, tmpbuf);
    return;
}
