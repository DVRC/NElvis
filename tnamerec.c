#include "config.h"

# if SUNOS || UNIXV /* systems using X/OPEN type directory routines */
#  define USING_DIRENT 1
#  define USING_DIRECT 0
#  include <dirent.h>
# endif

/* not implemented yet, should be real easy to do though just
hack the X/OPEN style version */
# if 0 /* put systems using struct direct here, 4.2 etc.. */
#  define USING_DIRENT 0
#  define USING_DIRECT 1 # endif
# endif

#if MSDOS || TOS

# define NO_PID_IN_TMP_NAME 1
# define USING_DIRENT 0
# define USING_DIRECT 0

#endif

/* int tnamerec(template)
 *     char *template;
 * ====
 * Find the true name of a temp file given a template which has nonsense
 * in the pid portion (the part after the dash)
 * This is mainly for use by virec program
 * ====
 * -2 indicates the argument supplied is malformed
 * -1 indicates tmp file with the supplied template was not found
 * 0 indicates the argument has been converted properly
 * >0 indicates an argument has been converted OK but there is more
 * than one tmp file which matches the template
 * ====
 * As a side effect , template is modified to contain the last filename
 * that matched template.
 * ====
 * note: this module is highly dependent on TMPNAME #define in config.h
 */

#ifdef NO_PID_IN_TMPNAME
int tnamerec(template)
char *template;
{
	return 0;
}
#endif

#if USING_DIRENT || USING_DIRECT

int tnamerec(template)
    char *template;
{
# if USING_DIRECT
    {{{{{{{{ to be done
# endif
# if USING_DIRENT
    DIR *dirp;
    struct dirent *entry;
# endif

    extern char *strrchr();
    int c;
    char *p;
    char *suff;
    int count = -1;
    int cmplen;
    if ( !(p = strrchr(template, '/')))
	return -2;
    if (!(suff = strrchr(p, '-')))
	return -2;
    cmplen = suff - p;

    c = *p; *p = '\0'; /* temporarily truncate off the filename */
    if (!(dirp = opendir(template)))
    {
	*p = c;
	return -1;
    }
    *p++ = c; /* put filename back on */

    /* scan the directory looking for a file which matches 'template'
    if the two are the same length and the stuff up to the dash is the
    same and the suffix is a number it's a match */

# if USING_DIRECT
    {{{{{to_be_done{{{{
# endif

# if USING_DIRENT
    for (entry = readdir(dirp); entry; entry = readdir(dirp))
    {
	if (  !strncmp(entry->d_name, p, cmplen) &&
	      (strlen(p) == strlen(entry->d_name)) )
	{
	    char *ext_suff = strchr(entry->d_name, '-');
	    if (ext_suff && atoi((ext_suff+1)) > 0)
	    {
		strcpy(p, entry->d_name);
		count++;
	    }
	}
    }
    return count;
# endif
}

#endif
