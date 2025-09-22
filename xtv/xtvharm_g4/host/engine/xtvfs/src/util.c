#define PC_COMPATIBILITY_MODE 1


/*
* EBS - RTFS (Real Time File Manager)
*
* Copyright EBS Inc. 1996
* All rights reserved.
* This code may not be redistributed in source or linkable object form
* without the consent of its author.
*/
/* UTIL.C - Contains string manipulation and byte order conversion routines */


#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
#endif
extern KS_CONSTANT char char_backslash;

static int _illegal_alias_char(char ch);
static int _illegal_lfn_char(char ch);
static int name_is_reserved(char *filename);

extern KS_CONSTANT char KS_FAR _bad_alias_chars[17];
extern KS_CONSTANT char KS_FAR _bad_lfn_chars[10];
extern KS_CONSTANT char KS_FAR * _reserved_names[13];


RTFS_FILE(allspace.c, pc_allspace)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
#endif

/*****************************************************************************
        PC_ALLSPACE - Test if size characters in a string are spaces

Description
        Test if the first size spaces of string are ' ' characters.
Returns
        TRUE if all spaces.
*****************************************************************************/
/* Return TRUE if n bytes of p are spaces  */
int pc_allspace(char *p, int i)                                                             /* __fn__*/
{
        while (i--)
        if (*p++ != ' ')
                return (FALSE);
        return (TRUE);
}
RTFS_FILE(copybuf.c, pc_copybuf)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
#endif

/****************************************************************************
        COPYBUF  - Copy one buffer to another

 Description
        Essentially strncpy. Copy size BYTES from from to to.
 Returns
        Nothing


****************************************************************************/
void copybuff(void *vto, void *vfrom, int size)                                 /* __fn__*/
{
        byte *to = (byte *) vto;
        byte *from = (byte *) vfrom;
        while (size--)
                *to++ = *from++;
}

RTFS_FILE(cppad.c, pc_cppad)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
#endif
 
/******************************************************************************
        PC_CPPAD  - Copy one buffer to another and right fill with spaces

Description
        Copy up to size characters from "from" to "to". If less than size
        characters are transferred before reaching \0 fill "to" with ' '
        characters until its length reaches size. 

        Note: "to" is NOT ! Null terminated.

Returns
        Nothing

*****************************************************************************/
void pc_cppad(char *to, const char *from, int size)                                       /* __fn__*/
{
        while (size--)
        {
                if (*from)
                        *to++ = *from++;
                else
                        *to++ = ' ';
        }
}
/***************************************************************************
        PC_ISDOT  - Test if a filename is exactly '.'

Description
        Test to see if fname is exactly '.' followed by seven spaces and fext is
        exactly three spaces.
Returns
        TRUE if file:ext == '.'

***************************************************************************/
/* Return TRUE if File is exactly '.'  */
int pc_isdot(char *fname, char *fext)                                               /* __fn__*/
{
    ARGSUSED_PVOID((PFVOID)fext);


    return (int)((*fname == '.') &&
            ((*(fname+1) == '\0') || (pc_allspace((fname+1),10))) );
}

RTFS_FILE(isdotdot.c, pc_isdotdot)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
#endif

/******************************************************************************
        PC_ISDOTDOT  - Test if a filename is exactly {'.','.'};

Description
        Test to see if fname is exactly '..' followed by six spaces and fext is
        exactly three spaces.
Returns
        TRUE if file:ext == {'.','.'}
****************************************************************************/
/* Return TRUE if File is exactly '..'  */
int pc_isdotdot(char *fname, char *fext)                                            /* __fn__*/
{
    ARGSUSED_PVOID((PFVOID)fext);
    return (int)( (*fname == '.') && (*(fname+1) == '.') && 
                ((*(fname+2) == '\0') || (pc_allspace((fname+2),9)) ) );
}

RTFS_FILE(memfill.c, pc_memfill)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
#endif
 
/****************************************************************************
        PC_MEMFILL  - Fill a buffer with a character

 Description
        Fill to with size instances of c

 Returns
        Nothing

*****************************************************************************/

/* Fill a string */
void pc_memfill(void *vto, int size, byte c)                                            /* __fn__*/
{
        byte *to = (byte *) vto;
 
        while (size--)
                *to++ = c;
}

RTFS_FILE(mfile.c, pc_mfile)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
#endif

/***************************************************************************
        PC_MFILE  - Build a file spec (xxx.yyy) from a file name and extension

 Description
        Fill in to with a concatenation of file and ext. File and ext are
        not assumed to be null terminated but must be blank filled to [8,3]
        chars respectively. 'to' will be a null terminated string file.ext.

 Returns
        A pointer to 'to'.

****************************************************************************/
char *pc_mfile(char *to, char *filename, char *ext)                         /* __fn__*/
{
        char *p;
        int i;
        char *retval = to;

        p = filename;
        i = 0;
        while(*p)
        {
                if (*p == ' ')
                        break;
                else
                {
                        *to++ = *p++;
                        i++;
                }
                if (i == 8)
                        break;
        }
        if (p != filename)
        {
                *to++ = '.';
                p = ext;
                i = 0;
                while(*p)
                {
                        if (*p == ' ')
                                break;
                        else
                        {
                                *to++ = *p++;
                                i++;
                        }
                        if (i == 3)
                                break;
                }
        }
        /* Get rid of trailing '.' s */
        if ( (to > retval) && *(to-1) == '.')
                to--;
        *to = '\0';
        return (retval);
}

RTFS_FILE(mpath.c, pc_mpath)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
#endif

/***************************************************************************
        PC_MPATH  - Build a path sppec from a filename and pathname

 Description
        Fill in "to" with a concatenation of path and filename. If path 
        does not end with a path separator, one will be placed between
        path and filename.

        "TO" will be null terminated.

 Returns
        A pointer to 'to'.

*****************************************************************************/

char *pc_mpath(char *to, char *path, char *filename)                                /* __fn__*/
{
        char *retval = to;
        char *p;
        char c = '\0';

        p = path;
        while(*p)
            if (*p == ' ')
                break;
            else
                *to++ = (c =  *p++);

// TBD - 10-27-98                       
        if (c && (c != char_backslash))
                *to++ = char_backslash;

        p = filename;
        while(*p)
            *to++ = *p++;

        *to = '\0';
        
        return (retval);
}

RTFS_FILE(prsedrv.c, pc_parsedrive)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
#endif

/******************************************************************************
        PC_PARSEDRIVE -  Get a drive number from a path specifier
                                            
Description
        Take a path specifier in path and extract the drive number from it.
        If the second character in path is ':' then the first char is assumed
        to be a drive specifier and 'A' is subtracted from it to give the
        drive number. If the drive number is valid, driveno is updated and 
        a pointer to the text just beyond ':' is returned. Otherwise null
        is returned.
        If the second character in path is not ':' then the default drive number
        is put in driveno and path is returned.

Returns
        Returns NULL on a bad drive number otherwise a pointer to the first
        character in the rest of the path specifier.
***************************************************************************/

/* Extract drive no from D: or use defualt. return the rest of the string
    or NULL if a bad drive no is requested */
char *pc_parsedrive(int *driveno, char  *path)                              /* __fn__*/
{
        char *p = path;
        int dno;

        /* get drive no */
        if ( *p && (*(p+1) == ':'))
        {
                dno = (int) (pc_byte2upper(*p) - 'A');
                p += 2;
        }
        else
                dno = pc_getdfltdrvno();

        if (!pc_validate_driveno(dno))
                return (0);
        else
        {
                *driveno = dno;
                return (p);
        }
}

RTFS_FILE(fileprse.c, pc_fileparse)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
#endif

/***************************************************************************
        PC_FILEPARSE -  Parse a file xxx.yyy into filename/pathname
                                            

 Description
        Take a file named "XXX.YY" and return SPACE padded NULL terminated 
        filename "XXX       " and fileext "YY " components. If the name or ext are
        less than [8,3] characters the name/ext is space filled and null termed.
        If the name/ext is greater  than [8,3] the name/ext is truncated. '.'
        is used to seperate file from ext, the special cases of "." and ".." are
        also handled.

 Returns
        Returns TRUE

****************************************************************************/

/* Take a string "xxx[.yy]" and put it into filename and fileext */
/* Note: add a check legal later */
int pc_fileparse(char *filename, char *fileext, char *p)                    /* __fn__*/
{
        int i;

        /* Defaults */
        pc_memfill(filename, 8, ' ');
        filename[8] = '\0';
        pc_memfill(fileext, 3, ' ');
        fileext[3] = '\0';

        /* Special cases of . and .. */
        if (*p == '.')
        {
                *filename = '.';
                if (*(p+1) == '.')
                {
                        *(++filename) = '.';
                        return (TRUE);
                }
                else if (*(p + 1) == '\0')
                        return (TRUE);
                else
                        return (FALSE);
        }
                        
        i = 0;
        while (*p) 
        {
                if (*p == '.')
                {
                        p++;
                        break;
                }
                else
                        if (i++ < 8)
                                *filename++ = *p;
                p++;
        }

        i = 0;
        while (*p)
        {
                if (i++ < 3)
                        *fileext++ = *p;
                p++;
        }
        return (TRUE);
}

RTFS_FILE(nibbprs.c, pc_nibbleparse)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
#endif
 
/****************************************************************************
        PC_NIBBLEPARSE -  Nibble off the left most part of a pathspec

 Description
        Take a pathspec (no leading D:). and parse the left most element into
        filename and files ext. (SPACE right filled.).

 Returns
        Returns a pointer to the rest of the path specifier beyond file.ext
****************************************************************************/

/* Parse a path. Return NULL if problems or a pointer to the "next" */
char *pc_nibbleparse(char *filename, char *fileext, char *path)     /* __fn__*/
{
    char *p;
    char *t = filename;
    p = path;

    if (!p)  /* Path must exist */
        return (0);
    while (*p) 
    {
        if (*p == char_backslash)
        {
            p++;
            break;
        }
        else
            *t++ = *p++;
    }
    *t = '\0';

    ARGSUSED_PVOID((PFVOID)fileext);
    return (p);
}

RTFS_FILE(prspath.c, pc_parsepath)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
#endif

/****************************************************************************
        PC_PARSEPATH -  Parse a path specifier into path,file,ext

 Description
        Take a path specifier in path and break it into three null terminated
        strings topath,filename and file ext.
        The result pointers must contain enough storage to hold the results.
        Filename and fileext are BLANK filled to [8,3] spaces.

        Rules:
        
        SPEC                                        PATH            FILE                EXT
        B:JOE                                       B:              'JOE        '   '   '
        B:\JOE                                  B:\             'JOE        '   '   '
        B:\DIR\JOE                          B:\DIR      'JOE        '   '   '
        B:DIR\JOE                               B:DIR           'JOE        '   '   '
 Returns
        Returns TRUE.


****************************************************************************/


int pc_parsepath(char *topath, char *filename, char *fileext, char *path) /*__fn__*/
{
    int n,i,c;  
    ARGSUSED_PVOID((PFVOID)fileext);

    for(i=0,n=0,c=0; path[n]!=0; n++)
    {
        if (path[n]==char_backslash ||  path[n]==':') 
        {
            i=n+1;
            if (path[n]==char_backslash) c++;
        }
    }

    if (c>1) c=1; 
        else c=0;

    for(n=0;n<i-c;n++,topath++)
        *topath = path[n];

    for(path+=i; *path!=0; filename++,path++)
        *filename = *path;

    *filename = 0;
    *topath = 0;
    
    return(TRUE);
}

RTFS_FILE(patcmp.c, pc_patcmp)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
#endif


/******************************************************************************
        PC_PATCMP  - Compare a pattern with a string

 Description
        Compare size bytes of p against pattern. Applying the following rules.
                If size == 8. 
                        (To handle the way dos handles deleted files)
                        if p[0] = DELETED, never match
                        if pattern[0] == DELETED, match with 0x5 

                '?' in pattern always matches the current char in p.
                '*' in pattern always matches the rest of p.
 Returns
        Returns TRUE if they match

****************************************************************************/

int pc_patcmp(char *pat, const char *name, int dowildcard)    /*__fn__*/
{
    int p,n,i;
    int res = FALSE;

    if (pat[0] == '*' && pat[1] == '.' && pat[2] == '*' && pat[3] == 0)
        pat[1] = 0;

    if (*name == (char)PCDELETE)
        return (FALSE);

    for(p=0,n=0;pat[p]!=0;p++,n++)
    {
        if(pat[p]=='*' && dowildcard)
        {
            for(i=n; name[i]!=0; i++)
                res = (int)((int)res | (int)pc_patcmp(&(pat[p+1]),&(name[i]),dowildcard));            
            res = (int)((int)res | (int)pc_patcmp(&(pat[p+1]),&(name[i]),dowildcard));
            return(res);
        }

        if(name[n]==0)
        {
            /* Match * with end of string */
            if(pat[p]=='*' && pat[p+1] == 0 && dowildcard)
                return(TRUE);
            else
                return(FALSE);
        }

        if((pat[p]!='?' || !dowildcard) && pc_byte2upper(pat[p])!=pc_byte2upper(name[n]))
                return(FALSE);
                
    }
    if(name[n]==0)
        return(TRUE);
    else
        return(FALSE);
}

RTFS_FILE(str2uppr.c, pc_str2upper)

#ifndef __PCDISK__  /* This allows us to build the lib with subroutines split */
#include <pcdisk.h>
#endif
 
/******************************************************************************
        PC_STR2UPPER  - Copy a string and make sure the dest is in Upper case

 Description
        Copy a null termed string. Change all lower case chars to upper case

 Returns
        Nothing

****************************************************************************/

char pc_byte2upper(char c)  /* __fn__*/
{
        if  ((c >= 'a') && (c <= 'z'))
                c = (char) ('A' + c - 'a');
        return(c);
}

void pc_str2upper(char *to, char *from)  /* __fn__*/
{
        char c;
        while(*from)
        {
                c = *from++;
                if  ((c >= 'a') && (c <= 'z'))
                        c = (char) ('A' + c - 'a');
                *to++ = c;          
        }
        *to = '\0';
}


void pc_strn2upper(char *to, char *from, int n)  /* __fn__*/
{
    int i;
    char c;
    for (i = 0; i < n; i++)
    {
            c = *from++;
            if  ((c >= 'a') && (c <= 'z'))
                    c = (char) ('A' + c - 'a');
            *to++ = c;          
    }
}

int validate_filename(PFCHAR name, int len) /*__fn__*/
{
    int i;
	if(!len){
		XDBG_Printf(" \n SZ@NDS: validate_filename: len = 0\n");
         return(FALSE);
	}
    for (i = 0; i < len; i++)
    {
        /* If we hit a space make sure the rest of the string is spaces */
        if (name[i] == ' ')
        {
            /* LFN. Can't start with space */
            if (name[0] == ' ')
                return(FALSE);
            break;
        }
        else
        {
            if (_illegal_lfn_char(name[i]))
                return(FALSE);
        }
    }
    return(TRUE);
} 


int name_is_reserved(char *filename)    /* __fn__*/
{
    int n,i,s;
    int b;
    
    for(n=0; _reserved_names[n]!=0; n++)
    {
        b = TRUE;
        for(i=0; _reserved_names[n][i]!=0 && filename[i]!=0; i++)
        {
            if( (_reserved_names[n][i] != filename[i]) &&
                 (_reserved_names[n][i]+('a'-'A') != filename[i]) )
                b = FALSE;
        }
        if (b)
        {
            if(_reserved_names[n][i]==0)
            {
                for(s=i; filename[s]==' '; s++);
                if(filename[s]==0) return(TRUE);
            }
        }
    }   
    return(FALSE);
}


/*****************************************************************************
    PC_VALID_SFN - See if filename is a valid short file name

Description
    Determines validity of a short file name based on the following criteria:
        - the file name must be between 0 and 8 characters
        - the file extension must be between 0 and 3 characters
        - the file name must not begin with a period
        - it must not be a reserved DOS file name
        - it must not contain any characters that are illegal within sfn's  
Returns
    TRUE if filename is a valid sfn, FALSE otherwise
*****************************************************************************/

int pc_valid_sfn(char *filename)    /* __fn__ */
{
    int len,period_count,ext_start;
    int badchar;
    
    if(name_is_reserved(filename)) return(FALSE);

    for(len=0,badchar=FALSE,period_count=0,ext_start=0; filename[len]!=0; len++)
    {
        if(_illegal_alias_char(filename[len])) badchar = TRUE;
        if(filename[len] == '.') 
        {
            ext_start = len+1;
            period_count++;
        }
    }

    if( (filename[0] == ' ') ||                  /* 1st char is a space */
        (len == 0) ||                            /* no name */
        badchar ||                               /* contains illegal chars */
        (period_count > 1) ||                    /* contains more than one extension */
        ((len-ext_start)>3 && period_count>0) || /* extension is longer than 3 chars */
        (period_count==0 && len > 8) ||          /* name is longer than 8 chars */
        (ext_start > 9) ||                       /* name is longer than 8 chars */
        (ext_start==1) ) return(FALSE);          /* no name; 1st char is a period */
    
    return(TRUE);
}


/*****************************************************************************
    PC_VALID_LFN - See if filename is a valid long file name

Description
    Determines validity of a long file name based on the following criteria:
        - the file must be between 0 and 256 characters in length
        - it must not be a reserved DOS file name
        - it must not contain any characters that are illegal within lfn's  
Returns
    TRUE if filename is a valid lfn, FALSE otherwise
*****************************************************************************/

int pc_valid_lfn(char *filename)        /*__fn__*/
{
    int len,n;
    int badchar;

    if(name_is_reserved(filename)) return(FALSE);

    for(n=0; filename[n]==' ' || filename[n]=='.'; n++);
    
    for(len=0,badchar=FALSE; filename[n]!=0; len++,n++)
    {
        if(_illegal_lfn_char(filename[n])) badchar = TRUE;
    }

    if( (len == 0) ||
         (len > 255) ||
         badchar ) return(FALSE);

    return(TRUE);   
}

int _illegal_alias_char(char ch)        /*__fn__*/
{
    int n;
    for(n=0; _bad_alias_chars[n]!=0; n++)
    {
        if(ch == _bad_alias_chars[n]) return(TRUE);
    }
    return(FALSE);
}

int _illegal_lfn_char(char ch)          /*__fn__*/
{
    int n;
    for(n=0; _bad_lfn_chars[n]!=0; n++)
    {
        if(ch == _bad_lfn_chars[n]) return(TRUE);
    }
    return(FALSE);
}


/*****************************************************************************
    PC_MALIAS - Create a unique alias for input_file

Description
    Fills fname and fext with a valid short file name alias that is unique
    in the destination directory (dest).  Not to be confused with pc_galias,
    which finds the currently used short file name alias for an existing
    file.
Returns
    TRUE if a unique alias could be found, FALSE otherwise
*****************************************************************************/

int pc_malias(char *fname, char *fext, char *input_file, DROBJ *dest) /*__fn__*/
{
    int n,i,s;
    DROBJ *pobj;
    int aliasunique;
    char filename[9],fileext[4],alias[13];

    if(!pc_valid_lfn((char *)input_file))   return(FALSE);

    if(pc_valid_sfn((char *)input_file)) /* No change necessary! */
    {
        pc_fileparse(fname,fext,(char *)input_file);
        pc_str2upper(fname,fname);
        pc_str2upper(fext,fext);
        return(TRUE); 
    }

    while(*input_file=='.' || *input_file==' ') input_file++;

    /* find extension start */
    for(n=0,i=0; input_file[n]!=0; n++) /* i holds the position right */
    {                                               /* after the last period      */
        if(input_file[n]=='.') i=n+1;
    }                    

    if(i>0 && input_file[i]!=0){
    /* copy extension to fileext[] */
    for(n=i,s=0; input_file[n]!='\0' && s<3; n++)
    {
        if(input_file[n]!=' ')
        {
        if(_illegal_alias_char(input_file[n]))
            {
                fileext[s++] = '_';
            }
            else
                fileext[s++] = input_file[n];
        }
    }
    fileext[s]=0;} else { i=512; fileext[0]=0; } /* null terminate */

    /* copy file name to filename[], filtering out spaces, periods and
        replacing characters illegal in alias names with '_' */
    for(n=0,s=0; n<i && input_file[n]!=0 && s<6; n++)
    {
        if(input_file[n]!=' ' && input_file[n]!='.')
        {
        if(_illegal_alias_char(input_file[n]) || input_file[n]>127)
            {
                filename[s++] = '_';
            }
            else
                filename[s++] = input_file[n];
        }
    }
    for(;s<8;s++) /* pad with spaces */
    {
        filename[s] = ' ';
    }   
    filename[8]=0; /* null terminate filename[] */

    pc_str2upper(filename,filename);
    pc_str2upper(fileext,fileext);

    i-=i; /* i=0; i is the alias index */
    do
    {
        i++; 
        
        /* append (TEXT[])i to filename[] */
        for(n=7,s=i; s>0 && n>0; s/=10,n--) 
        {
            filename[n] = (char)(((char)s%10)+'0');
        }
        if(n==0 && s>0)
            return(FALSE);
        else
            filename[n]='~'; 

        /* copy filename[] to alias[], filtering out spaces */
        for(n=0,s=0; s<8; s++)
        {
            if(filename[s]!=' ')
                alias[n++]=filename[s];
        }
        if(fileext[0] != 0) 
        { 
            alias[n++]='.'; /* insert separating period */
            /* copy fileext[] to alias[] */ 
            for(s=0; fileext[s]!=0; s++,n++)
            {
                alias[n]=fileext[s];
            }   
        }
        alias[n]=0; /* null terminate alias[] */

        pobj = pc_get_inode(0,dest,(char*)alias,0,FALSE);

        if(pobj)
        {
            aliasunique = FALSE;
            pc_freeobj(pobj);
        }
        else
            aliasunique = TRUE;
    }
    while(!aliasunique);

    pc_fileparse(fname,fext,alias);

    return(TRUE);
}

RTFS_FILE(cksum.c, pc_cksum)


/*****************************************************************************
    PC_CKSUM - Compute checksum on string

Description
    Computes a single UTINY checksum based on the first 11 characters in 
    the input string (test).  This value is used to link LFNINODE's on the
    disk directory table.
Returns
    The value of the checksum
*****************************************************************************/

byte pc_cksum(byte *test)   /*__fn__*/
{
    byte  sum,i;
    
    for (sum = i = 0; i < 11; i++) 
    {
       sum = (byte)((((sum & 0x01)<<7)|((sum & 0xFE)>>1)) + test[i]);
    }
    
    return(sum);
}





/*****************************************************************************
    PC_CNVRT -  Convert intel byte order to native byte order.

                        
Summary
    #include <pcdisk.h>

    dword to_DWORD (from)  Convert intel style 32 bit to native 32 bit
        byte *from;

    word to_WORD (from)  Convert intel style 16 bit to native 16 bit
        byte *from;

    void fr_WORD (to,from) Convert native 16 bit to 16 bit intel
        byte *to;
        word from;

    void fr_DWORD (to,from) Convert native 32 bit to 32 bit intel
        byte *to;
        dword from;

 Description
    This code is known to work on 68K and 808x machines. It has been left
    as generic as possible. You may wish to hardwire it for your CPU/Code
    generator to shave off a few bytes and microseconds, be careful though
        the addresses are not guaranteed to be word aligned in fact to_WORD AND
        fr_WORD's arguments are definately NOT word alligned when working on odd
        number indeces in 12 bit fats. (see pc_faxx and pc_pfaxx().

    Note: Optimize at your own peril, and after everything else is debugged.
    
    Bit shift operators are used to convert intel ordered storage
    to native. The host byte ordering should not matter.

Returns

Example:
    See other sources.

*****************************************************************************
*/


/* Convert a 32 bit intel item to a portable 32 bit */
dword to_DWORD ( byte *from)                                                                        /*__fn__*/
{
    dword res;
/*
#if (KS_LITTLE_ENDIAN)
    res = ((dword) *((dword *)from));
#else
#if 1
	res = *from;
	res <<= 8;

	res |= *(from+1);
	res <<= 8;

	res |= *(from+2);
	res <<= 8;

	res |= *(from+3);
#else
    dword t;
    t = ((dword) *(from + 3)) & 0xff;
    res = (t << 24);
    t = ((dword) *(from + 2)) & 0xff;
    res |= (t << 16);
    t = ((dword) *(from + 1)) & 0xff;
    res |= (t << 8);
    t = ((dword) *from) & 0xff;
    res |= t;
#endif
#endif
*/   
#if PC_COMPATIBILITY_MODE
	res =   ( *(from  + 0) );
	res |= (( *(from  + 1) ) << 8);
	res |= (( *(from  + 2) ) << 16);
	res |= (( *(from  + 3) ) << 24);
#else
	res =   ( *(from  + 3) );
	res |= (( *(from  + 2) ) << 8);
	res |= (( *(from  + 1) ) << 16);
	res |= (( *(from  + 0) ) << 24);
#endif
    return(res);
}

/* Convert a 16 bit intel item to a portable 16 bit */
word to_WORD ( byte *from)                                                                      /*__fn__*/
{
    word nres;
/*
#if (KS_LITTLE_ENDIAN)
    nres = ((word) *((word *)from));
#else

#if 1
	nres = *from;
	nres <<= 8;
	nres |= *(from+1);
#else
    word t;
    t = (word) (((word) *(from + 1)) & 0xff);
    nres = (word) (t << 8);
    t = (word) (((word) *from) & 0xff);
    nres |= t;
#endif
#endif
*/
#if PC_COMPATIBILITY_MODE
	nres = ( *(from  + 0) );
    nres |= (( *(from + 1 )) << 8 );
#else
	nres = ( *(from  + 1) );
    nres |= (( *(from + 0 )) << 8 );
#endif
    return(nres);
}


// ********************************************************************
// KEEP COMPILER HAPPY ROUTINES
// ********************************************************************

// Used to keep the compiler happy 
void ARGSUSED_PVOID(PFVOID p)  /*__fn__*/
{
    p = p;  
}

// Used to keep the compiler happy 
void ARGSUSED_INT(int i)       /*__fn__*/
{
    i = i;
}


/* Convert a portable 16 bit to a  16 bit intel item */ 
void fr_WORD ( byte *to,  word from)                                            /*__fn__*/
{
/*
#if (KS_LITTLE_ENDIAN)
    *((word *)to) = from;
#else 
#if 1
   *(to + 1)            =       (byte) (from & 0x00ff);
    *(to )   =   (byte) ((from >> 8) & 0x00ff);
#else
    *to             =       (byte) (from & 0x00ff);
    *(to + 1)   =   (byte) ((from >> 8) & 0x00ff);
#endif
#endif
*/
#if PC_COMPATIBILITY_MODE
    *(to + 0)   =   (byte) (from & 0x00ff);
    *(to + 1)   =   (byte) ((from >> 8) & 0x00ff);
#else
    *(to + 1)   =   (byte) (from & 0x00ff);
    *(to + 0)   =   (byte) ((from >> 8) & 0x00ff);
#endif

}

/* Convert a portable 32 bit to a  32 bit intel item */
void fr_DWORD ( byte *to,  dword from)                                          /*__fn__*/
{
/*
#if (KS_LITTLE_ENDIAN)
    *((dword *)to) = from;
#else

#if 1
    *(to + 3) = (byte) (from & 0xff);
    *(to + 2)   =  (byte) ((from >> 8) & 0xff);
    *(to + 1)   =  (byte) ((from >> 16) & 0xff);
    *(to + 0)   =  (byte) ((from >> 24) & 0xff);
#else
    *to = (byte) (from & 0xff);
    *(to + 1)   =  (byte) ((from >> 8) & 0xff);
    *(to + 2)   =  (byte) ((from >> 16) & 0xff);
    *(to + 3)   =  (byte) ((from >> 24) & 0xff);
#endif
#endif
*/
#if PC_COMPATIBILITY_MODE
    *(to + 0) = (byte) (from & 0x000000ff);
    *(to + 1)   =  (byte) ((from >> 8) & 0x000000ff);
    *(to + 2)   =  (byte) ((from >> 16) & 0x000000ff);
    *(to + 3)   =  (byte) ((from >> 24) & 0x000000ff);
#else
    *(to + 3) = (byte) (from & 0x000000ff);
    *(to + 2)   =  (byte) ((from >> 8) & 0x000000ff);
    *(to + 1)   =  (byte) ((from >> 16) & 0x000000ff);
    *(to + 0)   =  (byte) ((from >> 24) & 0x000000ff);
#endif
}

