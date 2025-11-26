%
% elvis_cps.cps
%
#define GET_DIMEN_TAG 10

% include the tags such that both cps code inthis file and c code
% eleswhere can use them

cdef ps_RunFile(string file_name)
     file_name run

cdef ps_RegisterTag(string tag_name, tag_value)
    tag_name cvn tag_value def

cdef ps_ST(cstring str)
    str /ST C S

cdef ps_scroll_down(int lines)
    lines /SR C S

cdef ps_pswrite(cpostscript source_code)
    source_code

cdef ps_Cr()
    /Cr C S

cdef ps_Nl()
    /Nl C S

cdef ps_CrNl()
    /CrNl C S

cdef ps_beep()
    beep pause

cdef ps_enable_cursor()
    /ve C S

cdef ps_disable_cursor()
    /vi C S

cdef ps_rendermsg(string msg)
    msg null /setfooter win send

cdef ps_appendmsg(string old, string new)
    old new append null /setfooter win send

cdef ps_set_title(string title)
    title /setlabel win send
    %% so you can recognize the postscript half of elvis via 'psps'
    currentprocess cvx /ProcessName (Elvis-) title append put
    title /setlabel /Icon /sendsubframe win send

cdef ps_get_lines_and_cols(int lines, int cols) => GET_DIMEN_TAG(lines, cols)
    {
	GET_DIMEN_TAG tagprint
	Height typedprint
	Width  typedprint
	flush
    } C send
