#if OPENWINDOWS
#include <stdio.h>
#include <sys/time.h>
#include <signal.h>
#include <assert.h>

#include "config.h"
#include "vi.h"
#include "curses.h"
#include "elvis_cps.h"

#define PS_ESC '\200'
#define TTY 1 /* conditional for compiling in dumb tty support */

#ifndef RUNFILE
#define RUNFILE "/usr/local/lib/elvis.ps" /* server side PostScript code */
#endif

/* openwindows related elvis stuff */
/* author: mike hoegeman , mh@wlv.imsd.contel.com*/

struct ow_data Ow;

int     ElvisDestroyTag;
extern void destroyProc();

int     ElvisKeyTag;
extern void keyProc();

int     ElvisMiscTag;
extern void miscProc();

int     ElvisResizeTag;
extern void resizeProc();

int     ElvisDamageTag;
extern void damageProc();

int    *NewsTags[] =
{
    &ElvisDestroyTag,
    &ElvisKeyTag,
    &ElvisMiscTag,
    &ElvisResizeTag,
    &ElvisDamageTag,
    (int *) 0
};

void
destroyProc(tag, data)
    int     tag;
    caddr_t *data;
{
    ow_beep();
    wire_ReadTag();
    return;
}

void
damageProc(tag, data)
    int     tag;
    caddr_t *data;
{
    int     i;
    if (tag >= 0)
	i = wire_ReadTag();
    redraw(MARK_UNSET, FALSE);
    redraw(cursor, 1);
    refresh();
    return;
}

void
resizeProc(tag, data)
    int     tag;
    caddr_t *data;
{
    int     i;
    i = wire_ReadTag();
    LINES = Ow.wLINES = wire_ReadInt();
    COLS = Ow.wCOLS = wire_ReadInt();
    return;
}

void
keyProc(tag, data)
    int     tag;
    caddr_t *data;
{
    int     t;
    t = wire_ReadTag();
    Ow.keyFromNews = wire_ReadInt();
    wire_ExitNotifier();
    return;
}

int
ow_tmpstart(fname)
    char   *fname;
{
    int     x;
    x = tmpstart(fname);
    if (!Ow.tty)
    {
	ps_set_title(*fname == '\0' ? "Elvis" : fname);
	ps_flush_PostScript();
    }
    return x;
}

int
ow_beep()
{
#ifdef TTY
    if (Ow.tty)
    {
	beep();
	return 0;
    }
#   endif
    ps_beep();
    return 0;
}

int ow_rendermsg(msgtxt)
	char *msgtxt;
{
#ifdef TTY
	if (Ow.tty) return(rendermsg(msgtxt));
#endif
	ps_rendermsg(msgtxt);
	return 0;
}

int ow_appendmsg(old, new)
	char *old, *new;
{
	/* we could get 'old' from the window but since it's handy
	here on the c side we might as well use it */

#ifdef TTY
	if (Ow.tty) return(appendmsg(old, new));
#endif
	ps_appendmsg(old, new);
	return 0;
}

#define DBG
#ifdef DBG
static int SHOW_OUTPUT = -1;
sh(o, s, l, c)
    int     o;
    char   *s;
    int     l, c;
{
    putchar(o);
    while (l > 0)
    {
	putchar(*s++);
	l--;
    }
    putchar(c);
    return (0);
}

#define Print if (SHOW_OUTPUT) printf
#define SH if (SHOW_OUTPUT) sh
#else
#define Print
#define SH
#endif

int
ttywrite(buf, len)
    register char *buf;
    register int len;
{

#define binc() buf++,len--
#define flushstr() {\
    if (string) {\
	SH('(', string, buf-string, ')');\
	ps_ST(string, buf-string);\
	string = (char *)0;\
    }\
}

#ifdef DBG
    if (SHOW_OUTPUT < 0)
    {
	extern char *getenv();
	SHOW_OUTPUT = (getenv("SHOW_OUTPUT") == (char *) 0) ? 0 : 1;
    }
#endif

    /* this is where we bury all the smarts for display */
    if (!Ow.tty)
    {

#define Return(x) {\
	    if (cursor_disabled)\
	    {\
		ps_enable_cursor();\
		Print("{{true /EC C S }}\n");\
	    }\
	    ps_flush_PostScript();\
	    Print("------------------------------------------\n");\
	    return(x);\
	}

#define ErrReturn(x) {\
	    msg("Garbled output, is this a binary file?");\
	    Print("Garbled output, is this a binary file?");\
	    Return(x);\
	}

	char   *string = (char *) 0;
	int     rval = len;
	int     cursor_disabled = 0;

	wire_SetCurrent(Ow.mainWire);

	/*
	   if we have a fair chunk of stuff in our buffer, then just turn off
	   the cursor completely till we are all done then turn it back on at
	   the end. The turning on is done in 'Return'
	*/

	if (len > 30)
	{
	    cursor_disabled++;
	    Print("{{false /EC C S }}\n");
	    ps_disable_cursor();
	}

	while (len > 0)
	{
	    switch (*buf)
	    {
	    case PS_ESC:
		flushstr();
		{
		    register char *p;
		    binc();
		    p = buf;
		    while (*buf != PS_ESC)
		    {
			if (!*buf)
			    ErrReturn(rval);
			binc();
		    }
		    ps_pswrite(p, buf - p);
		    Print("\n");
		    SH('{', p, buf - p, '}');
		    Print("\n");
		}
		binc();
		break;

	    default:
		switch (*buf)
		{
		case '\r':
		    flushstr();
		    if (*(buf + 1) == '\n')
		    {
			Print("<crnl>\n");
			ps_CrNl();
			binc();
		    }
		    else
		    {
			Print("<cr>");
			ps_Cr();
		    }
		    break;
		case '\n':
		    flushstr();
		    if (*(buf + 1) == '\r')
		    {
			Print("<crnl>\n");
			ps_CrNl();
			binc();
		    }
		    else
		    {
			Print("<nl>\n");
			ps_Nl();
		    }
		    break;

		    /* move up one line */
		case '\0':
		    /* some binary file ?? , punt */
		    ErrReturn(rval);

		default:
		    if (!string)
			string = buf;
		    break;
		}
		binc();
		break;
	    }
	}
	flushstr();
	Return(rval);

#undef Return
#undef ErrReturn
    }
#ifdef TTY
    return (write(1, buf, len));
#else
    return -1;
#endif
}

int
ttyread(buf, len)
    char   *buf;
    int     len;
{
    int     rlen = 0;

#ifdef TTY
    if (Ow.tty) return read(0, buf, len);
#endif

    Ow.keyFromNews = -1;
    wire_EnterNotifier();
    if (Ow.keyFromNews < 0)
	return -1;
    else
    {
	*buf++ = Ow.keyFromNews;
	rlen++;
    }
    return rlen;
}

void
miscProc(tag, data)
    int     tag;
    caddr_t *data;
{
    return;
}

ow_vi()
{
    extern char *getenv();
    if (Ow.tty)
    {
	vi();
	return 0;
    }
    if (getenv("ELVIS_DEBUG") == (char *) 0 && Ow.background)
	background();
    vi();
    return;
}

ow_ex()
{
    ex();
    return 0;
}

int
ow_suspend_curses()
{
#ifdef TTY
    if (Ow.tty)
    {
	suspend_curses();
	return 0;
    }
#endif
#ifndef NO_CURSORSHAPE
    if (has_CQ)
    {
	do_CQ();
    }
#endif
    return 0;
}

int
ow_resume_curses(quietly)
    int     quietly;
{
    /* If we're supposed to quit quietly, then we're done */
    void    (*proc) ();

# ifdef TTY
    if (Ow.tty)
    {
	resume_curses(quietly);
	return 0;
    }
# endif

    if (quietly)
	return;
    proc = signal(SIGINT, SIG_IGN);
    {
	move(LINES - 1, 0);
	do_SO();
	qaddstr("[Press <RETURN> to continue]");
	do_SE();
	refresh();
	ttyread(kbuf, 20);	/* in RAW mode, so <20 is very likely */
	if (kbuf[0] == ':')
	{
	    mode = MODE_COLON;
	    addch('\n');
	    refresh();
	}
	else
	{
	    mode = MODE_VI;
	    redraw(MARK_UNSET, FALSE);
	}
	exwrote = FALSE;
    }
    signal(SIGINT, proc);
    return 0;
}

#define register_tag(tag_name, tag_value, tag_proc, proc_data)\
    wire_RegisterTag(tag_value, tag_proc, proc_data);\
    ps_RegisterTag(tag_name, tag_value);

int
ow_initscr()
{
    extern char *getenv();
    extern void starttcap();
    char *server;

#ifdef TTY
    if (Ow.tty)
    {
	initscr();
	return 0;
    }
#endif

    if (!(server = getenv("NEWSSERVER")))
    {
	server = getenv("DISPLAY");
	if (!server ||
	    !strncmp(server, "unix", strlen("unix")) ||
	    !strncmp(server, "unix", strlen("UNIX")))
	    server = "localhost";
    }

    Ow.mainWire = wire_Open(server);
    if (Ow.mainWire == wire_INVALID_WIRE)
    {
	/* wire_Perror("elvis"); */
	Ow.tty = 1;
	initscr();
	return 0;
    }
    else
    {
	static int firstime = 1;
	if (firstime)
	{
	    wire_ReserveTags(100);
	    wire_AllocateNamedTags(NewsTags);
	    register_tag("ElvisDestroyTag", ElvisDestroyTag, destroyProc, NULL);
	    register_tag("ElvisKeyTag", ElvisKeyTag, keyProc, NULL);
	    register_tag("ElvisMiscTag", ElvisMiscTag, miscProc, NULL);
	    register_tag("ElvisResizeTag", ElvisResizeTag, resizeProc, NULL);
	    register_tag("ElvisDamageTag", ElvisDamageTag, damageProc, NULL);

	    wire_SetCurrent(Ow.mainWire);
	    ps_RunFile(RUNFILE);
	    ps_flush_PostScript();

#ifdef USE_XV_SELECTION
	    /* so we can paste from the Xview shelf selection */
	    ow_xv_seln_init();
#endif
	}
	else
	    firstime = !firstime;
	stdscr = kbuf;
	starttcap();
	return 0;
    }
}

int
ow_getsize(sig)
    int     sig;
{
    extern char o_columns[], o_lines[];

#ifdef TTY
    if (Ow.tty)
	return getsize(sig);
#endif

    /* copy the new values into Elvis' options */
    *o_columns = COLS = Ow.wCOLS;
    *o_lines = LINES = Ow.wLINES;
    return 0;
}

/* termcap */

/*ARGSUSED*/
int
ow_tgetent(bp, name)
    char   *bp;	/* buffer for entry */
    char   *name;	/* name of the entry */
{
#ifdef TTY
    if (Ow.tty) return(tgetent(bp,name));
#endif

    *bp = '\0';
    return 1;
}

#define CAP(str) CAP2((str)[0], (str)[1])
#define CAP2(a,b) (((a) << 8) + ((b) & 0xff))

int
ow_tgetnum(id)
    char   *id;
{
#ifdef TTY
    if (Ow.tty) return(tgetnum(id));
#endif

    switch (CAP(id))
    {
	/* # lines of lines on screen or page */
    case CAP2('l', 'i'):
	return 44;
	/* # of columns in a line */
    case CAP2('c', 'o'):
	return 80;
	/* # of garbage chars left by so or se */
    case CAP2('s', 'g'):
	return 0;
	/* # of garbage chars left by us or ue */
    case CAP2('u', 'g'):
	return 0;
    default:
	return -1;
    }
}

int
ow_tgetflag(id)
    char   *id;
{
#ifdef TTY
    if (Ow.tty) return(tgetflag(id));
#endif

    switch (CAP(id))
    {
	/* terminal has **no** automatic margins */
    case CAP2('a', 'm'):
	return 0;
	/* terminal has backspace capability */
    case CAP2('b', 's'):
	return 1;
	/* safe to move while in insert mode */
    case CAP2('m', 'i'):
	return 1;
    default:
	return 0;
    }
}

#define VAL2(v,a)      (a)
#define VAL3(a,b,c) (a)

char   *
ow_tgetstr(id, bp)
    char   *id;
    char  **bp;	/* pointer to pointer to buffer - ignored */
{
#ifdef TTY
    extern char *tgetstr();
    if (Ow.tty) return(tgetstr(id,bp));
#endif

/* send method id to 'C', 'S' is a shorthand for 'send' */
#define RETURN(FIRSTLETTER,SECONDLETTER) {\
    static char tp[] = {\
	PS_ESC,\
	    '/', FIRSTLETTER, SECONDLETTER, ' ',\
	    'C',' ','S',' ',\
	PS_ESC\
    };\
    return tp;\
}

    switch (CAP(id))
    {
	/* clear to end of line */
    case CAP2('c', 'e'):
	RETURN('c', 'e');

	/* clear to end of screen and home cursor */
    case CAP2('c', 'l'):
	RETURN('c', 'l');

	/* scroll text down */
    case CAP2('s', 'r'):
	RETURN('s', 'r');

	/* cursor invisible */
    case CAP2('v', 'i'):
	RETURN('v', 'i');

	/* cursor visible */
    case CAP2('v', 'e'):
	RETURN('v', 'e');

/*-
    case CAP2('a', 'l'):
	RETURN('a', 'l');
    case CAP2('d', 'l'):
       RETURN('d', 'l');
*/
	/* start bold */
    case CAP2('s', 'o'):
	RETURN('s', 'o');

	/* end bold */
    case CAP2('s', 'e'):
	RETURN('s', 'e');

	/* start underline */
    case CAP2('u', 's'):
	RETURN('u', 's');
	/* end underline */
    case CAP2('u', 'e'):
	RETURN('u', 'e');

    /* ------ cursor style change commands --------*/
    /* change to normal cursor */
    case CAP2('c', 'Q'):
	RETURN('c', 'Q');
    /* change to ex command entry cursor */
    case CAP2('c', 'X'):
	RETURN('c', 'X');
    /* change to vi command mode cursor */
    case CAP2('c', 'V'):
	RETURN('c', 'V');
    /* change to vi input mode cursor */
    case CAP2('c', 'I'):
	RETURN('c', 'I');
    /* change to vi replace mode cursor */
    case CAP2('c', 'R'):
	RETURN('c', 'R');

#if 0
    case CAP2('V', 'B'):
	RETURN('V', 'B');
    case CAP2('V', 'b'):
	RETURN('V', 'b');

    case CAP2('d', 'o'):
	RETURN('d', 'o');
    case CAP2('n', 'd'):
	RETURN('n', 'd');

    case CAP2('t', 'i'):
	RETURN('t', 'i');
    case CAP2('t', 'e'):
	return "";

    case CAP2('k', 'u'):
	return "#H";
    case CAP2('k', 'd'):
	return "#P";
    case CAP2('k', 'l'):
	return "#K";
    case CAP2('k', 'r'):
	return "#M";
    case CAP2('H', 'M'):
	return "#G";
    case CAP2('E', 'N'):
	return "#O";
    case CAP2('P', 'U'):
	return "#I";
    case CAP2('P', 'D'):
#endif

	/* move up one line */
    case CAP2('u', 'p'):
	RETURN('u', 'p');

	/* backspace */
    case CAP2('b', 'c'):
	RETURN('b', 'c');

	/* cursor motion */
    case CAP2('c', 'm'):
	{
	    static char *tp = "\200%d %d /cm C S \200";
	    return tp;
	}

    default:
	return (char *) 0;
    }
}

/*ARGSUSED*/
char   *
ow_tgoto(cm, destcol, destrow)
    char   *cm;	/* cursor movement string -- ignored */
    int     destcol;	/* destination column, 0 - 79 */
    int     destrow;	/* destination row, 0 - 24 */
{
    static char buf[30];
#ifdef TTY
    extern char *tgoto();
    if (Ow.tty) return (tgoto(cm, destcol, destrow));
#endif

    sprintf(buf, "\200%d %d /cm C S \200", destcol, destrow);
    return buf;
}

    /* declaring cp a register makes gcc blow up ?? ! ?? */
void
ow_tputs(cp, affcnt, outfn)
    char *cp;
    int     affcnt;	/* number of affected lines -- ignored */
    int     (*outfn) ();	/* the output function */
{
#ifdef TTY
    if (Ow.tty) { tputs(cp,affcnt,outfn); return; };
#endif

    while (*cp != '\0')
    {
	(*outfn)(*cp);
	cp++;
    }
    return;
}


int
ow_scrolldown(l, y, x)
    long    l;
    int     y, x;
{
    extern void drawtext();
    REG char *text;
    char    buf[80];

#ifdef TTY
    if (Ow.tty) return(scrolldown(l, y, x));
#endif

    /*-
	do ...
	    - a move(y, x)
	    - topline-l do_SR()'s
	    - a move(topline-l-1, 0);
    */
    sprintf( buf, "\200 %d %d /cm C S %d /SR C S %d %d /cm C S \200",
	     y, x,
	     (topline-l),
	     (topline-1)-1, 0 );

    qaddstr(buf);

    move((topline - l) - 1, 0);
    while (l < topline)
    {
	topline--;
	text = fetchline(topline);
	drawtext(text, FALSE);
	do_UP();
	do_UP();
    }
    move(LINES - 1, 0);
    clrtoeol();
    return 0;
}

int
ow_scrollup(l, y, x)
    long l;
    int y,x;
{
	REG char *text;
	char buf[80];

#ifdef TTY
	if (Ow.tty) return(scrollup(l, y, x));
#endif

	move(y,x);
	clrtoeol();
	sprintf(buf, "\200 %d /RSR C S \200", l-(botline));
	qaddstr(buf);
	move(y - (l-botline), 0);
	while (l > botline)
	{
		topline++; /* <-- also adjusts botline */
		text = fetchline(botline);
		drawtext(text, FALSE);
	}
	return 0;
}


/*+
    X11/NeWS specific flags:

    -tty

	Force elvis to use the plain termcap interface and not the
	window interface. elvis will revert to the termcap interface
	automatically if it cannot connect to the X11/NeWS server.

    -bkg

	Have elvis run in the background, disassociated from the parent
	process. If "elvis" is the name of this program this is the
	default.

    +bkg

	Force elvis to run in the forground process. If the name of the
	program is not elvis ("vi" for example). then this is the default.

-*/


int
ow_customflags(argv, argc_p)
    char *argv[];
    int *argc_p;
{
    int x, e;
#   if MALLOC_DEBUG
     malloc_debug(MALLOC_DEBUG);
#   endif

#   define eq(a,b) (!strcmp(a,b))
#   define skip() x++
#   define shift() \
    {\
	int i;\
	for (e = *argc_p, i=x; i<e; i++)\
	    argv[i] = argv[i+1];\
	(*argc_p)--;\
    }
    ow_data_init(&Ow);

#   ifndef NO_AUTO_BACKGROUND
    {
	extern char *strrchr();
	char *p  = strchr(argv[0], '/');
	p = p ? p : argv[0];
	if (eq(argv[0], "elvis"))
	    Ow.background = 1;
    }
#   endif


    for(x=1; x<*argc_p;)
    {
	if (*argv[x] != '-' && *argv[x] != '+')
	    skip();
	else
	{
	    if (eq(argv[x], "-bkg"))
	    {
		Ow.background = 1;
		shift();
	    }
	    else if (eq(argv[x], "+bkg"))
	    {
		Ow.background = 0;
		shift();
	    }
	    else if (eq(argv[x], "-tty"))
	    {
		Ow.tty = 1;
		shift();
	    }
	    else
	    {
		skip();
	    }
	}
    }
    return 0;

#   undef eq
#   undef skip
#   undef shift
}

#endif

#if BSD
#include <sys/file.h>
#include <sgtty.h>
int background()
{
    int     fd, p;
    p = fork();
    switch (p)
    {
    case -1:
	perror("fork");
	exit(1);
    default:
	exit(0);
    case 0:
	break;
    }
    (void) setpgrp(0, getpid());
    if ((fd = open("/dev/tty", O_RDWR)) >= 0)
    {
	ioctl(fd, TIOCNOTTY, 0);
	close(fd);
    }
    return 0;
}
#endif
