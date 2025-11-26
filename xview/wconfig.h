/* wconfig.h , window related configuration header file */

/*
   defining macros in this way allows us to fall back on using the dumb
   terminal functions if no window system is available at runtime

   the convention used is to make the macro the same name as the
   original dumb terminal name with the leading letter 'capped

   -MCH
*/

#ifndef _elvis_w_macs_
#define _elvis_w_macs_ 1

#include "config.h"
#include <NeWS/wire.h>

#if OPENWINDOWS /* || SomeOtherWindowSys || ... */ /* using a window system */

#if OPENWINDOWS

#define USE_XV_SELECTION 1

/* keep all the flags in a single structure to make it easier to
convert to threads later */

struct ow_data {
    /* flags */
    int background;
    int tty;
    int wLINES;
    int wCOLS;

    /* */
    wire_Wire mainWire;
    int keyFromNews;
};
#define ow_data_init(op) {\
    (op)->background 		= 0;\
    (op)->tty 			= 0;\
    (op)->wLINES		= 44;\
    (op)->wCOLS			= 80;\
    (op)->mainWire 		= (wire_Wire) NULL;\
    (op)->keyFromNews		= -1;\
}
extern struct ow_data Ow;

/* termcap stuff */
#define Tgetent ow_tgetent
#define Tputs   ow_tputs
#define Tgetnum ow_tgetnum
#define Tgoto   ow_tgoto
#define Tgetstr ow_tgetstr
#define Tgetflag ow_tgetflag

#define Customflags(av, ac_p)	ow_customflags(av, ac_p)
#define Vi()			ow_vi()
#define Ex()			ow_ex()
#define Initscr()		ow_initscr()
#define Beep()			ow_beep()
#define Rendermsg(msg)		ow_rendermsg(msg);
#define Appendmsg(old,new)	ow_appendmsg(old,new);
#define FlushDisplay()		ow_flushdisplay();
#define Getsize			ow_getsize
#define Resume_curses(quietly)  ow_resume_curses((quietly))
#define Suspend_curses()        ow_suspend_curses()
#define Tmpstart(fname)		ow_tmpstart(fname)
#define Scrolldown(l,y,x)	ow_scrolldown(l,y,x)
#define Scrollup(l,y,x)		ow_scrollup(l,y,x)
#if USE_XV_SELECTION
# define Iswindowpastebuf(cb)	(cb == 'x')
# define Windowpaste(cb,at)	ow_xv_windowpaste(cb,at)
#else
# define Iswindowpastebuf(cb)	(0)
# define Windowpaste(cb,at)	(msg("No window mgr paste available"), -1)
#endif
#endif

#else

/* no window system , just use the dumb terminal functions */

/* termcap stuff */
#define Tgetent tgetent
#define Tputs   tputs
#define Tgetnum tgetnum
#define Tgoto   tgoto
#define Tgetstr tgetstr
#define Tgetflag tgetflag

#define Customflags(av, ac_p)	/* no-op */
#define Vi()			vi()
#define Ex()			ex()
#define Initscr()		initscr()
#define Beep()			beep()
#define Rendermsg(msg)		rendermsg(msg);
#define Appendmsg(old,new)	appendmsg(old,new);
#define FlushDisplay()
#define Getsize			getsize
#define Resume_curses(quietly)  resume_curses((quietly))
#define Suspend_curses()        suspend_curses()
#define Tmpstart(fname)		tmpstart(fname)
#define Scrolldown(l,y,x)	scrolldown(l,y,x)
#define Scrollup(l,y,x)		scrollup(l,y,x)
#define Iswindowpastebuf(cb)	(0)
#define Windowpaste(cb,at)	(msg("No window mgr. to paste from"), -1)

#endif

#endif
