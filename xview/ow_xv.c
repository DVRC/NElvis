/* xview stuff for X11/NeWS version of elvis */
#include "wconfig.h"
#include "vi.h"

#undef WINDOW /* yuck, curses.h has a WINDOW too */
#include <xview/xview.h>
#include <xview/seln.h>

#ifdef USE_XV_SELECTION

/* xview selection support for elvis */


#define FIRST_BUFFER 0
#define NOT_FIRST_BUFFER 1
static Xv_Server server;
static Seln_rank seln_type = SELN_SHELF;
static char *selnbuf = (char *)0;

static Seln_result
ow_xv_seln_read_proc(response)
Seln_request *response;
{
    char *reply; /* pointer to the data in the response recv'd */
    long len; /* total number of bytes in the seln */
    static long have_bytes;

    if (*response->requester.context == FIRST_BUFFER)
    {
	reply = (response->data) + sizeof(SELN_REQ_BYTESIZE);

	/* extract length of seln */
	len = *(long *)reply;
	reply += sizeof(long);

	/* malloc up buf to throw seln into */
	if (selnbuf)
	    free(selnbuf);
	selnbuf = (char *)malloc(len+1);
	if (!selnbuf)
	{
	    perror("malloc failed");
	    return(SELN_FAILED);
	}
	*selnbuf = '\0';
	have_bytes = 0;

	/* move past attribute */
	reply += sizeof(SELN_REQ_CONTENTS_ASCII);

	*response->requester.context = NOT_FIRST_BUFFER;
    }
    else
	reply = response->data;

    /* copy data to selnbuf from tmp buffer */
    len = strlen(reply);
    bcopy(reply, &selnbuf[have_bytes], len+1);
    have_bytes += len;

    return SELN_SUCCESS;
}

int
ow_xv_seln_init(display_str)
    char *display_str;
{
    server = (Xv_Server)xv_create(NULL, SERVER,  XV_NAME, display_str, NULL);
    return 0;
}

int
ow_get_xv_seln()
{
    Seln_holder holder;
    Seln_result result;
    Seln_request *response;
    char context = FIRST_BUFFER;
    if (Ow.tty)
	result = SELN_FAILED;
    else
    {
	holder = selection_inquire(server, seln_type);
	result = selection_query(
		    server,
		    &holder,
		    ow_xv_seln_read_proc,
		    &context,
		    SELN_REQ_BYTESIZE,		NULL,
		    SELN_REQ_CONTENTS_ASCII,	NULL,
    		NULL);
    }
    if (result == SELN_FAILED)
    {
	msg("could not get xview shelf selection");
	return -1;
    }
    return 0;
}

int
ow_xv_windowpaste(cb_name, at)
    char cb_name;
    MARK at;
{
    switch((int)cb_name)
    {
    case 'x':
	if (ow_get_xv_seln() == 0)
	{
	    ChangeText
	    {
		add(at, selnbuf);
	    }
	    free(selnbuf);
	    selnbuf = (char *)0;
	}
	return 0;
    default:
	return -1;
    }
}

#endif
