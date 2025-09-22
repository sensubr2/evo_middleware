/* pc_enumerate - List select all directory entries that match rules and
*                  allow a callback  routine to process each on.
*
*  Description - This routine traverses a subdirectory tree. It tests each
*  directory entry to see if it matches user supplied selection criteria.
*  if it does match the criteria a user supplied callback function is
*  called with the full path name of the directory entry and a pointer
*  to a DSTAT structure that contains detailed information about the
*  directory entry. (see the manual page for a detailed description of the
*  DSTAT structure.
*
*  Selection criteria - Two arguments are used to determine the selection
*  criteria. On is a flags word that specifies attributes the other is
*  a pattern that specifies a wild card pattern.
*  The flags argument contains a bitwise or of one or more of the following:
*    MATCH_DIR      - Select directory entries
*    MATCH_VOL      - Select volume labels
*    MATCH_FILES    - Select files
*    MATCH_DOT      - Select the '.'  entry MATH_DIR must be true also
*    MATCH_DOTDOT   - Select the '..' entry MATCH_DIR must be true also
*
*  The selection pattern is a standard wildcard pattern such as '*.*' or
*  *.txt.
*  Note: Patterns don't work the same for VFAT and DOS 8.3. If VFAT is
*  enable the pattern *.* will return any file name that has a '.' in it
*  in 8.3 systems it returns all files.
*
*  Note: pc_enumerate() requires a fair amount of buffer space to function.
*  Instead of allocating the space internally we require that the application
*  pass two buffers of size EMAXPATH in to the function. See below.
*
*  Se
*  Summary:
*
* int pc_enumerate(
*   char * from_pattern_buffer - pointer to a scratch buffer of size EMAXPATH
*   char * spath_buffer        - pointer to a scratch buffer of size EMAXPATH
*   char * dpath_buffer        - pointer to a scratch buffer of size EMAXPATH
*   char * root_search         - Root of the search IE C:\ or C:\USR etc.
*   word match_flags           - Selection flags (see above)
*   char match_pattern         - Match pattern (see above)
*   int     maxdepth           - Maximum depth of the traversal.
*                                Note: to scan only one level set this to
*                                1. For all levels set it to 99
*   PENUMCALLBACK pcallback    - User callback function. (see below)
*
*  Return value
*   pc_enumerate() returns 0 unless the callback function returns a non-
*   zero value at any point. If the callback returns a non-zero value the
*   scan terminates imediately and returns the returned value to the
*   application.
*
*  About the callback.
*
*  The callback function is a function that returns an integer and is passed
*  the fully qualified path to the current directory entry and a DSTAT
*  structure. The callback fuction must return 0 if it wishes the scan to
*  continue or any other integer value to stop the scan and return the
*  callback's return value to the application layer.
*
* Examples
*
* The next two function implement a multilevel directory scan.
* int rdir_callback(char *path, DSTAT *d) {printf("%s\n", path);return(0);}
*
* rdir(char *path, char *pattern)
* {
*   pc_enumerate(from_path,from_pattern,spath,dpath,path,
*   (MATCH_DIR|MATCH_VOL|MATCH_FILES), pattern, 99, rdir_callback);
* }
*
* Poor mans deltree package
* int delfile_callback(char *path, DSTAT *d) {
*     pc_unlink(path);  return(0);
* }
* int deldir_callback(char *path, DSTAT *d) {
*     pc_rmdir(path); return(0);
* }
*
*
* deltree(char *path)
* {
* int i;
*  ==> First delete all of the files
*   pc_enumerate(from_path,from_pattern,spath,dpath,path,
*   (MATCH_FILES), "*",99, delfile_callback);
*   i = 0;
*   ==> Now delete all of the dirs.. deleting path won't  work until the
*   ==> tree is empty
*   while(!pc_rmdir(path) && i++ < 50)
*       pc_enumerate(from_path,from_pattern,spath,dpath,path,
*       (MATCH_DIR), "*", 99, deldir_callback);
* }
*
*/

#include <pcdisk.h>
#include <string.h>

#define MATCH_DIR       0x01
#define MATCH_VOL       0x02
#define MATCH_FILES     0x04
#define MATCH_DOT       0x08
#define MATCH_DOTDOT    0x10

int pc_enumerate(
    char    * from_path_buffer,
    char    * from_pattern_buffer,
    char    * spath_buffer,
    char    * dpath_buffer,
    char    * root_search,
    word    match_flags,
    char    * match_pattern,
    int     maxdepth,
    PENUMCALLBACK pcallback);


#define ALL_FILES "*"

int get_parent_path(char *parent, char *path);
int dirscan_isdot(DSTAT *statobj);
int dirscan_isdotdot(DSTAT *statobj);


int CheckCallBack(word match_flags, byte fattribute, int isDot, int isDotDot)
{
    /* Don't report directories if not requested */
    if ((fattribute & ADIRENT) &&
        !(match_flags & MATCH_DIR) )
        return 0;

    /* Don't report volumes if not requested */
    if ((fattribute & AVOLUME) && !(match_flags & MATCH_VOL) )
        return 0;

    /* Don't report plain files if not requested */
    if (!(fattribute & (AVOLUME|ADIRENT)) && !(match_flags & MATCH_FILES) )
        return 0;

    /* Don't report DOT if not requested */
    if (isDot && !(match_flags & MATCH_DOT))
        return 0;

    /* Don't report DOTDOT if not requested */
    if (isDotDot && !(match_flags & MATCH_DOTDOT))
        return 0;

	return 1;
}

int CheckFile(DSTAT*  pstatobj, word match_flags, char* match_pattern,
			  char* from_path_buffer, char* dpath_buffer, PENUMCALLBACK pcallback)
{
int ret_val = 0;
int	call_back = CheckCallBack(match_flags, pstatobj->fattribute, 
		dirscan_isdot(pstatobj), dirscan_isdotdot(pstatobj));
    if (call_back){
        /* Take it if the pattern match work */
/* Under VFAT do a pattern match on the long file name */
        if (pstatobj->lfname[0])
            call_back = pc_patcmp(match_pattern, pstatobj->lfname, TRUE);
        else
            call_back = pc_patcmp(match_pattern, (pstatobj->filename), TRUE);
    }
    /* Construct the full path */
    pc_mpath(dpath_buffer, from_path_buffer, pstatobj->filename);
    if (call_back && pcallback)
    {
        /* If the callback returns non zero he says quit */
		Out();
        ret_val = pcallback(dpath_buffer, pstatobj);
		In();
	}
	return ret_val;
}


int pc_enumerate(
    char    * from_path_buffer,
    char    * from_pattern_buffer,
    char    * spath_buffer,
    char    * dpath_buffer,
    char    * root_search,
    word    match_flags,
    char    * match_pattern,
    int     maxdepth,
    PENUMCALLBACK pcallback)
{
int     dir_index[30];
dword   dir_block[30];
int depth;
DSTAT statobj;
int dodone;
int ret_val;
    ret_val = 0;
    pc_str2upper((char *)from_path_buffer, (char *) root_search);
    depth = 0;
    pc_mpath(from_pattern_buffer, from_path_buffer, ALL_FILES);
    dir_index[0] = 0;
    dir_block[0] = 0;

    do
    {
        step_into_dir:
        dodone = 0;
        if (pc_gfirst(&statobj, (char *)from_pattern_buffer)){
            dodone = 1;
            do{
				DROBJ *pobj = ((DROBJ *) (statobj.pobj));
                if (dir_block[depth] && ((dir_block[depth] != pobj->blkinfo.my_block ) ||
                     (dir_index[depth] != pobj->blkinfo.my_index )))
					 continue;
				ret_val = CheckFile(&statobj, match_flags, match_pattern, from_path_buffer, dpath_buffer, pcallback);
                if (ret_val){
                    pc_gdone(&statobj);
                    return (ret_val);
                }
				if ( (depth >= maxdepth) || dirscan_isdot(&statobj) || dirscan_isdotdot(&statobj))					
					continue;
				/* Construct the full path */
				pc_mpath(spath_buffer, from_path_buffer, statobj.filename);

				if (!(statobj.fattribute & (/*AVOLUME |*/ ADIRENT))){
					dir_block[depth] = 0;
					dir_index[depth] = 0;
					continue;
				}
				if (pc_gnext(&statobj))
				{
					/* If path is a dir, mark our place and step in */
					dir_block[depth] = ((DROBJ *) (statobj.pobj))->blkinfo.my_block;
					dir_index[depth] = ((DROBJ *) (statobj.pobj))->blkinfo.my_index;
					dodone = 0;
					pc_gdone(&statobj);
				} 
				else {
					dodone = 0;
					pc_gdone(&statobj);
					dir_index[depth] = -1;
				}

				depth += 1;
				dir_block[depth] = 0;
				dir_index[depth] = 0;

				strcpy((char *)from_path_buffer, (char *)spath_buffer);
				pc_mpath(from_pattern_buffer, from_path_buffer, ALL_FILES);

				goto step_into_dir;
                /* If it is a subdirectory and we are still in our depth range
                   then process the subdirectory */
                
            } while (pc_gnext(&statobj));   /* Get the next file in dir */

            if (dodone)
                pc_gdone(&statobj);
        }

        if (!get_parent_path(from_path_buffer, from_path_buffer))
            break;
        pc_mpath(from_pattern_buffer, from_path_buffer, ALL_FILES);
        depth--;
        while (depth >= 0 && dir_index[depth] == -1)
        {
             depth--;
           if (!get_parent_path(from_path_buffer, from_path_buffer))
                break;
            pc_mpath(from_pattern_buffer, from_path_buffer, ALL_FILES);
        }
    } while (depth >= 0);
    return (ret_val);
}

int get_parent_path(char *parent, char *path)                                   /*__fn__*/
{
char *last_backslash;
int  size, starting = 1;

    last_backslash = parent;

    size = 0;
    while (*path != '\0')
    {
        size++;
        if (*path == '\\')
        {
            last_backslash = parent + starting;
			starting = 0;
        }
        *(parent++) = *(path++);
    }
    /* This is to prevent catastrophie if caller ignores failure */
    *parent = '\0';

//    if (size < 3)
//        return (0);

//    if (last_backslash)
        *last_backslash = '\0';
    return (1);
}


/************************************************************************
 *                                                                      *
 * File system abstraction layer                                        *
 *                                                                      *
 ************************************************************************/


int dirscan_isdot(DSTAT *statobj)
{
    return(strcmp(".", statobj->filename)==0);
}

int dirscan_isdotdot(DSTAT *statobj)
{
    return(strcmp("..", statobj->filename)==0);
}

#ifdef NOTDEF
/* The section from here to the bottom of the file contains code that
   shows via example how to use the enumerate function.
*/


#include <conio.h>
#include <ctype.h>
#include <direct.h>
#include <dos.h>
#include <fcntl.h>
#include <io.h>
#include <sys\types.h>
#include <stdlib.h>
#include <stdio.h>


void usage(char *progname)
{
    printf("Usage:  %s [options] <source_path> <dest_path_1> [<dest_path_2> ...]\n",progname);
}


rdir(char *path, char *pattern);
deltree(char *path, char *pattern);




#define FILTER ALL_FILES        /* Default filter */

int main(int argc,char **argv)
{
char src_path[EMAXPATH];
char filter[20];
char op;
    ks_kernel_init();

    argc--;
    argv++;

    if (argc < 2)
    {
        goto usage;
    }
    op = *argv[0];
    strcpy((char *)filter,FILTER);

    argc--; argv++;
    /* Process user options */
    strcpy(src_path,*argv);

    argc--; argv++;
    if (argc)
    {
        strcpy(filter,*argv);
    }
    else
    {
        strcpy((char *)filter,FILTER);
    }

    if (op=='R')
    {
        rdir(src_path, filter);
    }
    else if (op == 'D')
    {
        deltree(src_path, filter);
    }
    else
    {
usage:
        printf("(R)dir or (D)eltree PATH [pattern]\n");
    }



//  treeprintnew (src_path, filter, be_verbose);
}

/* Examples */
char    from_path[EMAXPATH];
char    from_pattern[EMAXPATH];
char    spath[EMAXPATH];
char    dpath[EMAXPATH];
/* Recursive DIR function */
int rdir_callback(char *path, DSTAT *d)
{
    printf("%s\n", path);
    return(0);
}

rdir(char *path, char *pattern)
{
    pc_enumerate(from_path,from_pattern,spath,dpath,path,
    (MATCH_DIR|MATCH_VOL|MATCH_FILES), pattern, 99, rdir_callback);
}

/* Poor mans deltree package */
int delfile_callback(char *path, DSTAT *d)
{
    printf("Deleting file %s\n", path);
    pc_unlink(path);
    return(0);
}
int deldir_callback(char *path, DSTAT *d)
{
    printf("Deleting directory %s\n", path);
    pc_rmdir(path);
    return(0);
}


deltree(char *path)
{
int i;
    /* First delete all of the files */
    pc_enumerate(from_path,from_pattern,spath,dpath,path,
    (MATCH_FILES), "*",99, delfile_callback);
    i = 0;
    /* Now delete all of the dirs.. deleting the root of the path won't
       work until the tree is empty */
    while(!pc_rmdir(path) && i++ < 50)
    {
        pc_enumerate(from_path,from_pattern,spath,dpath,path,
        (MATCH_DIR), "*", 99, deldir_callback);

    }
}

#endif


