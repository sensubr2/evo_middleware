/* jsmin.c
   2008-08-03

Copyright (c) 2002 Douglas Crockford  (www.crockford.com)

Permission is hereby granted, free of charge, to any person obtaining a copy of
this software and associated documentation files (the "Software"), to deal in
the Software without restriction, including without limitation the rights to
use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies
of the Software, and to permit persons to whom the Software is furnished to do
so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

The Software shall be used for Good, not Evil.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
*/

#include <stdlib.h>
#include <stdio.h>


#ifndef WIN32
#define _MAX_FNAME  (255)
#define _MAX_PATH   (1024)
#define _MAX_DIR    (1024)
#define _MAX_DRIVE  (255)
#define _MAX_EXT    (255)
#endif


static int   theA;
static int   theB;
static int   theLookahead = EOF;

static FILE *fin, *fout;


/* isAlphanum -- return true if the character is a letter, digit, underscore,
        dollar sign, or non-ASCII character.
*/


static int
getFileChar(void)
{
    char c = EOF;

    fscanf(fin, "%c", &c);

    return (int)c;
}


void
putFileChar(int c)
{
    fprintf(fout, "%c", (char)c);
}


static void StripRootPath(char *rootpath, char *filename)
{
    static char fname[_MAX_FNAME];   
    static char ext[_MAX_EXT];
    static char dir[_MAX_DIR];
    static char drive[_MAX_DRIVE];
    static char path[_MAX_PATH];

    _splitpath( filename, drive, dir, fname, ext );

    strcpy(path, drive);
    strcat(path, dir);

    if (strlen(path)>strlen(rootpath))
    {
        /* truncate the file path to the same length as the root path */
        path[strlen(rootpath)]='\0';
    }

    if (!stricmp(rootpath, path))
    {
        char tmpfilename[_MAX_PATH];
        /* strip the rootpath from the start of the filename */
        strcpy( tmpfilename, filename+strlen(rootpath));
        strcpy(filename, tmpfilename);
    }
}

static void GetFilePath(char *filename)
{
    static char fname[_MAX_FNAME];   
    static char ext[_MAX_EXT];
    static char dir[_MAX_DIR];
    static char drive[_MAX_DRIVE];
    static char path[_MAX_PATH];

    _splitpath( filename, drive, dir, fname, ext );

    strcpy(filename, fname);
    strcat(filename, ext);
}


#ifndef WIN32

long filelength(int fhandle)
{
 long oldval;
 long retval;

 oldval=lseek(fhandle,0,SEEK_CUR);
 if (oldval==-1L) return -1L;
 retval=lseek(fhandle,0,SEEK_END);
 if (retval==-1L) return -1L;
 if (lseek(fhandle,oldval,SEEK_SET)==-1L) return -1L;
 return retval;
}


int stricmp(const char * cs,const char * ct)
{
  register signed char __res;

  while (1) {
    if ((__res = toupper( *cs ) - toupper( *ct++ )) != 0 || !*cs++)
      break;
  }

  return __res;
}

/** small helper function, copies only a part of a string into another
 * (we append a 0 in contrary to strncpy)
 */
static inline void strcpypart(char* dest, const char* src, size_t size)
{
    memcpy((void*)dest, (const void*)src, size);
    dest[size] = 0;
}

/** Unix version of the _splitpath functions which breaks a path into it's
 * components. (Warning: Don't use in your own code, you're asking for security
 * problems (buffer overflow)
 */
void _splitpath(const char* path, char* drive, char* dir,
                char* fname, char* ext)
{
    const char* lastslash = 0;
    const char* lastdot = 0;
    const char* begin = 0;
    const char* p =0;
    // Step1: Fill in driver ("" on unix systems since we don't have drives)
    if(drive)
        strcpy(drive, "");

    // Step1: find the last slash in the path
    for(p = path; *p != '\0'; p++) {
        if(*p == '/')
            lastslash = p;
    }
    // now fill in directory
    if(dir) {
        if(lastslash == 0)
            strcpy(dir, "");
        else
            strcpypart(dir, path, lastslash - path + 1);
    }

    // Step2: Get the (last) dot in the filename
    begin = (lastslash != 0) ? lastslash+1 : path;
    for( p = begin; *p != '\0'; p++) {
        if(*p == '.')
            lastdot = p;
    }
    // now we can fill in filename and extension
    if(lastdot==0) {
        if(fname)
            strcpy(fname, begin);
        if(ext)
            strcpy(ext, "");
    } else {
        if(fname)
            strcpypart(fname, begin, lastdot - begin);
        if(ext)
            strcpy(ext, lastdot);
    }

    //printf ("Splitted Path : %s => %s - %s - %s - %s.\n", path,
    //      drive, dir, fname, ext);
}


#endif


static int
isAlphanum(int c)
{
    return ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
        (c >= 'A' && c <= 'Z') || c == '_' || c == '$' || c == '\\' ||
        c > 126);
}


/* get -- return the next character from stdin. Watch out for lookahead. If
        the character is a control character, translate it to a space or
        linefeed.
*/

static int
get()
{
    int c = theLookahead;
    theLookahead = EOF;
    if (c == EOF) {
        c = getFileChar();
    }
    if (c >= ' ' || c == '\n' || c == EOF) {
        return c;
    }
    if (c == '\r') {
        return '\n';
    }
    return ' ';
}


/* peek -- get the next character without getting it.
*/

static int
peek()
{
    theLookahead = get();
    return theLookahead;
}


/* next -- get the next character, excluding comments. peek() is used to see
        if a '/' is followed by a '/' or '*'.
*/

static int
next()
{
    int c = get();
    if  (c == '/') {
        switch (peek()) {
        case '/':
            for (;;) {
                c = get();
                if (c <= '\n') {
                    return c;
                }
            }
        case '*':
            get();
            for (;;) {
                switch (get()) {
                case '*':
                    if (peek() == '/') {
                        get();
                        return ' ';
                    }
                    break;
                case EOF:
                    fprintf(stderr, "Error: JSMIN Unterminated comment.\n");
                    exit(1);
                }
            }
        default:
            return c;
        }
    }
    return c;
}


/* action -- do something! What you do is determined by the argument:
        1   Output A. Copy B to A. Get the next B.
        2   Copy B to A. Get the next B. (Delete A).
        3   Get the next B. (Delete B).
   action treats a string as a single character. Wow!
   action recognizes a regular expression if it is preceded by ( or , or =.
*/

static void
action(int d)
{
    switch (d) {
    case 1:
        putFileChar(theA);
    case 2:
        theA = theB;
        if (theA == '\'' || theA == '"') {
            for (;;) {
                putFileChar(theA);
                theA = get();
                if (theA == theB) {
                    break;
                }
                if (theA == '\\') {
                    putFileChar(theA);
                    theA = get();
                }
                if (theA == EOF) {
                    fprintf(stderr, "Error: JSMIN unterminated string literal.");
                    exit(1);
                }
            }
        }
    case 3:
        theB = next();
        if (theB == '/' && (theA == '(' || theA == ',' || theA == '=' ||
                            theA == ':' || theA == '[' || theA == '!' ||
                            theA == '&' || theA == '|' || theA == '?' ||
                            theA == '{' || theA == '}' || theA == ';' ||
                            theA == '\n')) {
            putFileChar(theA);
            putFileChar(theB);
            for (;;) {
                theA = get();
                if (theA == '/') {
                    break;
                }
                if (theA =='\\') {
                    putFileChar(theA);
                    theA = get();
                }
                if (theA == EOF) {
                    fprintf(stderr,
"Error: JSMIN unterminated Regular Expression literal.\n");
                    exit(1);
                }
                putFileChar(theA);
            }
            theB = next();
        }
    }
}


/* jsmin -- Copy the input to the output, deleting the characters which are
        insignificant to JavaScript. Comments will be removed. Tabs will be
        replaced with spaces. Carriage returns will be replaced with linefeeds.
        Most spaces and linefeeds will be removed.
*/

static void
jsmin()
{
    theA = '\n';
    action(3);
    while (theA != EOF) {
        switch (theA) {
        case ' ':
            if (isAlphanum(theB)) {
                action(1);
            } else {
                action(2);
            }
            break;
        case '\n':
            switch (theB) {
            case '{':
            case '[':
            case '(':
            case '+':
            case '-':
                action(1);
                break;
            case ' ':
                action(3);
                break;
            default:
                if (isAlphanum(theB)) {
                    action(1);
                } else {
                    action(2);
                }
            }
            break;
        default:
            switch (theB) {
            case ' ':
                if (isAlphanum(theA)) {
                    action(1);
                    break;
                }
                action(3);
                break;
            case '\n':
                switch (theA) {
                case '}':
                case ']':
                case ')':
                case '+':
                case '-':
                case '"':
                case '\'':
                    action(1);
                    break;
                default:
                    if (isAlphanum(theA)) {
                        action(1);
                    } else {
                        action(3);
                    }
                }
                break;
            default:
                action(1);
                break;
            }
        }
    }
}


#define MAX_FILES (1000)

/* main -- Output any command line arguments as comments
        and then minify the input.
*/
extern int
main(int argc, char* argv[])
{
    int i;
    int resource_path = 1;
    int flist_argc = 2;
    int ofldr_argc = 3;
    FILE *flist;
    int filecount = 0;
    char filename[_MAX_PATH];
    char printfilename[_MAX_PATH];
    char rootpath[_MAX_PATH];
    char destpath[_MAX_PATH];
    char srcpath[_MAX_PATH];
    char resourcepath[_MAX_PATH];

    /*printf("argv[0] = %s \n", argv[0]);
    printf("argv[1] = %s \n", argv[1]);
    printf("argv[2] = %s \n", argv[2]);*/

    if((flist = fopen(argv[flist_argc], "r")) == NULL)
    {
        printf("\nCan't open %s", argv[flist_argc]);
        exit(1);
    }    

    strcpy(rootpath,argv[ofldr_argc]);
    strcpy(resourcepath, argv[resource_path]);

    /*printf("rootpath[%s] \n", rootpath);*/

    filecount = 0;
    while(filecount < MAX_FILES)
    {
        /*printf("\nfilecount [%d] \n", filecount);*/
        if(fscanf(flist, "%s", filename) != EOF)
        {
             /* Make a copy of the filename without the root path */
            strcpy(printfilename, filename);
            GetFilePath(printfilename);

            strcpy(srcpath, resourcepath);
            strcat(srcpath, "/");
            strcat(srcpath, filename);

            strcpy(destpath, rootpath);
            strcat(destpath, "/");
            strcat(destpath, printfilename);

            /*printf("destpath[%s] \n", destpath);
            printf("srcpath[%s] \n", srcpath);*/

            if((fin = fopen(srcpath, "r")) == NULL)
            {
                printf("\nCan't open %s \n", srcpath);
                exit(1);
            }    

            if((fout = fopen(destpath, "wb")) == NULL)
            {
                printf("\nCan't open %s \n", destpath);
                exit(1);
            }    
            

            jsmin();


            fclose(fin);
            fclose(fout);

        }
        filecount++;
    }

    fclose(flist);
    
    return 0;
}
