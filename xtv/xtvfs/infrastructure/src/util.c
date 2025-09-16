/*****************************************************************************\
   Copyright (c) Cisco Systems, Inc. 2014- 
  P R O P R I E T A R Y & C O N F I D E N T I A L
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco.
  Use of this material without an express licence from Cisco
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  ===========================================================================

	File: 	UTIL.C - Contains string manipulation and byte order conversion routines
  	Module: XTVFS
  	
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/

#ifndef __KERNEL__
#include <string.h>
#else
#include <linux/string.h>
#endif /*__KERNEL__*/

#include <xtvdisk.h>

XDEBUG_DEFINE_FILE("util.c",XFS)

#define MAX_DIVIDEND_64BIT 0xFFFFFFFFFFFULL

extern KS_CONSTANT char char_backslash;
extern KS_CONSTANT char  _bad_alias_chars[17];
extern KS_CONSTANT char  _bad_lfn_chars[10];
extern KS_CONSTANT char  * _reserved_names[13];

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static int _illegal_alias_char(char ch);
static int _illegal_lfn_char(char ch);
static int name_is_reserved(char *filename);
#ifdef XTVSER_FEATURE_SUPPORT_DISK_BIGGER_THAN_2TB
void XTVFS_dummy_3TB (void);  /* so compiler wont complain */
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
		if (*p++ != ' ') {
			return (FALSE);
		}
	return (TRUE);
}

/****************************************************************************
        COPYBUF  - Copy one buffer to another
 
 Description
        Essentially strncpy. Copy size BYTES from from to to.
 Returns
        Nothing
 
 
****************************************************************************/
/*
void copybuff(void *vto, void *vfrom, int size)                                
{
        byte *to = (byte *) vto;
        byte *from = (byte *) vfrom;
        while (size--)
                *to++ = *from++;
}
*/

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
	while (size--) {
		if (*from) {
			*to++ = *from++;
		} else {
			*to++ = ' ';
		}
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

/***************************************************************************
        PC_MFILE  - Build a file spec (xxx.yyy) from a file name and extension
 
 Description
        Fill in to with a concatenation of file and ext. File and ext are
        not assumed to be null terminated but must be blank filled to [8,3]
        chars respectively. 'to' will be a null terminated string file.ext.
 
 
****************************************************************************/
void pc_mfile(char *to, char *filename, char *ext)                         /* __fn__*/
{
	char *p;
	int i;
	char *retval = to;

	p = filename;
	i = 0;
	while(*p) {
		if (*p == ' ') {
			break;
		} else {
			*to++ = *p++;
			i++;
		}
		if (i == 8) {
			break;
		}
	}
	if (p != filename) {
		*to++ = '.';
		p = ext;
		i = 0;
		while(*p) {
			if (*p == ' ') {
				break;
			} else {
				*to++ = *p++;
				i++;
			}
			if (i == 3) {
				break;
			}
		}
	}
	/* Get rid of trailing '.' s */
	if ( (to > retval) && *(to-1) == '.') {
		to--;
	}
	*to = '\0';
}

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
		if (*p == ' ') {
			break;
		} else {
			*to++ = (c =  *p++);
		}

/* TBD - 10-27-98*/
	if (c && (c != char_backslash)) {
		*to++ = char_backslash;
	}
	p = filename;
	while(*p)
		*to++ = *p++;

	*to = '\0';

	return (retval);
}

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
	if (*p == '.') {
		*filename = '.';
		if (*(p+1) == '.') {
			*(++filename) = '.';
			return (TRUE);
		} else if (*(p + 1) == '\0') {
			return (TRUE);
		} else {
			return (FALSE);
		}
	}

	i = 0;
	while (*p) {
		if (*p == '.') {
			p++;
			break;
		} else
			if (i++ < 8) {
				*filename++ = *p;
			}
		p++;
	}

	i = 0;
	while (*p) {
		if (i++ < 3) {
			*fileext++ = *p;
		}
		p++;
	}
	return (TRUE);
}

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

	if (!p) {  /* Path must exist */
		return (0);
	}
	while (*p) {
		if (*p == char_backslash) {
			p++;
			break;
		} else {
			*t++ = *p++;
		}
	}
	*t = '\0';

	ARGSUSED_PVOID((PFVOID)fileext);
	return (p);
}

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

	for(i=0,n=0,c=0; path[n]!=0; n++) {
		if (path[n]==char_backslash ||  path[n]==':') {
			i=n+1;
			if (path[n]==char_backslash) {
				c++;
			}
		}
	}

	if (c>1) {
		c=1;
	} else {
		c=0;
	}
	for(n=0;n<i-c;n++,topath++)
		*topath = path[n];

	for(path+=i; *path!=0; filename++,path++)
		*filename = *path;

	*filename = 0;
	*topath = 0;

	return(TRUE);
}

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
	char* star = "*";

	if (*name == (char)PCDELETE) {
		return (FALSE);
	}
	if (0 == strcmp(pat, "*.*")) {
		pat = star;
	}
	if(pat[0]=='*' && pat[1] == 0){
		return TRUE;
	}
  
	for(p=0,n=0;pat[p]!=0;p++,n++) {
		if(pat[p]=='*' && dowildcard) {
			for(i=n; name[i]!=0; i++){
				res = (int)((int)res | (int)pc_patcmp(&(pat[p+1]),&(name[i]),dowildcard));
			}
			res = (int)((int)res | (int)pc_patcmp(&(pat[p+1]),&(name[i]),dowildcard));
			return(res);
		}
		
		if(name[n]==0) {
			/* Match * with end of string */
			if(pat[p]=='*' && pat[p+1] == 0 && dowildcard) {
				return(TRUE);
			} else {
				return(FALSE);
			}
		}
		if((pat[p]!='?' || !dowildcard) && ((BYTE_TO_UPPER(pat[p]))!=(BYTE_TO_UPPER(name[n])))) {
			return(FALSE);
		}
	}
	if(name[n]==0) {
		return(TRUE);
	} else {
		return(FALSE);
	}
}

/******************************************************************************
        PC_STR2UPPER  - Copy a string and make sure the dest is in Upper case
 
 Description
        Copy a null termed string. Change all lower case chars to upper case
 
 Returns
        Nothing
 
****************************************************************************/

char pc_byte2upper(char c)  /* __fn__*/
{
	if  ((c >= 'a') && (c <= 'z')) {
		c = (char) ('A' + c - 'a');
	}
	return(c);
}

void pc_str2upper(char *to, char *from)  /* __fn__*/
{
	char c;
	while(*from) {
		c = *from++;
		if  ((c >= 'a') && (c <= 'z')) {
			c = (char) ('A' + c - 'a');
		}
		*to++ = c;
	}
	*to = '\0';
}


void pc_strn2upper(char *to, char *from, int n)  /* __fn__*/
{
	int i;
	char c;
	for (i = 0; i < n; i++) {
		c = *from++;
		if  ((c >= 'a') && (c <= 'z')) {
			c = (char) ('A' + c - 'a');
		}
		*to++ = c;
	}
}

int validate_filename(PFCHAR name, int len) /*__fn__*/
{
	int i;
	if(!len) {
		XDBG_Printf(" \n SZ@NDS: validate_filename: len = 0\n");
		return(FALSE);
	}
	for (i = 0; i < len; i++) {
		/* If we hit a space make sure the rest of the string is spaces */
		if (name[i] == ' ') {
			/* LFN. Can't start with space */
			if (name[0] == ' ') {
				return(FALSE);
			}
			break;
		} else {
			if (_illegal_lfn_char(name[i])) {
				return(FALSE);
			}
		}
	}
	return(TRUE);
}


int name_is_reserved(char *filename)    /* __fn__*/
{
	int n,i,s;
	int b;

	for(n=0; _reserved_names[n]!=0; n++) {
		b = TRUE;
		for(i=0; _reserved_names[n][i]!=0 && filename[i]!=0; i++) {
			if( (_reserved_names[n][i] != filename[i]) &&
					(_reserved_names[n][i]+('a'-'A') != filename[i]) ) {
				b = FALSE;
			}
		}
		if (b) {
			if(_reserved_names[n][i]==0) {
				for(s=i; filename[s]==' '; s++)
					;
				if(filename[s]==0) {
					return(TRUE);
				}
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

	if(name_is_reserved(filename)) {
		return(FALSE);
	}
	for(len=0,badchar=FALSE,period_count=0,ext_start=0; filename[len]!=0; len++) {
		if(_illegal_alias_char(filename[len])) {
			badchar = TRUE;
		}
		if(filename[len] == '.') {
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
			(ext_start==1) ) {
		return(FALSE);          /* no name; 1st char is a period */
	}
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

	if(name_is_reserved(filename)) {
		return(FALSE);
	}
	for(n=0; filename[n]==' ' || filename[n]=='.'; n++)
		;

	for(len=0,badchar=FALSE; filename[n]!=0; len++,n++) {
		if(_illegal_lfn_char(filename[n])) {
			badchar = TRUE;
		}
	}

	if( (len == 0) ||
			(len > 255) ||
			badchar ) {
		return(FALSE);
	}
	return(TRUE);
}

int _illegal_alias_char(char ch)        /*__fn__*/
{
	int n;
	for(n=0; _bad_alias_chars[n]!=0; n++) {
		if(ch == _bad_alias_chars[n]) {
			return(TRUE);
		}
	}
	return(FALSE);
}

int _illegal_lfn_char(char ch)          /*__fn__*/
{
	int n;
	for(n=0; _bad_lfn_chars[n]!=0; n++) {
		if(ch == _bad_lfn_chars[n]) {
			return(TRUE);
		}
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

	if(!pc_valid_lfn((char *)input_file)) {
		return(FALSE);
	}
	if(pc_valid_sfn((char *)input_file)) /* No change necessary! */
	{
		pc_fileparse(fname,fext,(char *)input_file);
		pc_str2upper(fname,fname);
		pc_str2upper(fext,fext);
		return(TRUE);
	}

	while(*input_file=='.' || *input_file==' ')
		input_file++;

	/* find extension start */
	for(n=0,i=0; input_file[n]!=0; n++) /* i holds the position right */
	{                                               /* after the last period      */
		if(input_file[n]=='.') {
			i=n+1;
		}
	}

	if(i>0 && input_file[i]!=0) {
		/* copy extension to fileext[] */
		for(n=i,s=0; input_file[n]!='\0' && s<3; n++) {
			if(input_file[n]!=' ') {
				if(_illegal_alias_char(input_file[n])) {
					fileext[s++] = '_';
				} else {
					fileext[s++] = input_file[n];
				}
			}
		}
		fileext[s]=0;
	} else {
		i=512;
		fileext[0]=0;
	} /* null terminate */

	/* copy file name to filename[], filtering out spaces, periods and
	    replacing characters illegal in alias names with '_' */
	for(n=0,s=0; n<i && input_file[n]!=0 && s<6; n++) {
		if(input_file[n]!=' ' && input_file[n]!='.') {
			if(_illegal_alias_char(input_file[n]) || ((unsigned char)input_file[n])>127) {
				filename[s++] = '_';
			} else {
				filename[s++] = input_file[n];
			}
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
	do {
		i++;

		/* append (TEXT[])i to filename[] */
		for(n=7,s=i; s>0 && n>0; s/=10,n--) {
			filename[n] = (char)(((char)s%10)+'0');
		}
		if(n==0 && s>0) {
			return(FALSE);
		} else {
			filename[n]='~';
		}
		/* copy filename[] to alias[], filtering out spaces */
		n = 0;
		for(s = 0; s < 8; s++) {
			if(filename[s]!=' ') {
				alias[n++]=filename[s];
			}
		}
		if(fileext[0] != 0) {
			alias[n++]='.'; /* insert separating period */
			/* copy fileext[] to alias[] */
			for(s=0; fileext[s]!=0; s++,n++) {
				alias[n]=fileext[s];
			}
		}
		alias[n]=0; /* null terminate alias[] */

		pobj = pc_get_inode(0,dest,(char*)alias,0,FALSE);

		if(pobj) {
			aliasunique = FALSE;
			pc_freeobj(pobj);
		} else { 
			aliasunique = TRUE;
		}
	} while(!aliasunique);

	pc_fileparse(fname,fext,alias);

	return(TRUE);
}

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

	for (sum = i = 0; i < 11; i++) {
		sum = (byte)((((sum & 0x01)<<7)|((sum & 0xFE)>>1)) + test[i]);
	}

	return(sum);
}





/*****************************************************************************
    PC_CNVRT -  Convert intel byte order to native byte order.
 
 
Summary
    #include <xtvdisk.h>
 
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
	res =   ( *(from  + 0) );
	res |= ((dword)( *(from  + 1) ) << 8L);
	res |= ((dword)( *(from  + 2) ) << 16L);
	res |= ((dword)( *(from  + 3) ) << 24L);
	return(res);
}

/* Convert a 16 bit intel item to a portable 16 bit */
word to_WORD ( byte *from)                                                                      /*__fn__*/
{
	word nres;
	nres = ( *(from  + 0) );
	nres |= (( *(from + 1 )) << 8 );
	return(nres);
}

#ifdef XTVSER_FEATURE_SUPPORT_DISK_BIGGER_THAN_2TB

/* Convert a 64 bit intel item to a portable 64 bit */
XSECTOR to_QWORD ( byte *from)
{
	XSECTOR res;
	res =   ( *(from  + 0) );
	res |= ((XSECTOR)( *(from  + 1) ) << 8L);
	res |= ((XSECTOR)( *(from  + 2) ) << 16L);
	res |= ((XSECTOR)( *(from  + 3) ) << 24L);
	res |= ((XSECTOR)( *(from  + 4) ) << 32L);
	res |= ((XSECTOR)( *(from  + 5) ) << 40L);
	res |= ((XSECTOR)( *(from  + 6) ) << 48L);
	res |= ((XSECTOR)( *(from  + 7) ) << 56L);
	return(res);

}
#endif


/* *********************************************************************/
/* KEEP COMPILER HAPPY ROUTINES*/
/* *********************************************************************/

/* Used to keep the compiler happy*/
void ARGSUSED_PVOID(PFVOID p)  /*__fn__*/
{
	p = p;
}

/* Used to keep the compiler happy*/
void ARGSUSED_INT(int i)       /*__fn__*/
{
	i = i;
}


/* Convert a portable 16 bit to a  16 bit intel item */
void fr_WORD ( byte *to,  word from)                                            /*__fn__*/
{
	*(to + 0)   =   (byte) (from & 0x00ff);
	*(to + 1)   =   (byte) ((from >> 8) & 0x00ff);
}

/* Convert a portable 32 bit to a  32 bit intel item */
void fr_DWORD ( byte *to,  dword from)                                          /*__fn__*/
{

	*(to + 0) = (byte) (from & 0x000000ff);
	*(to + 1)   =  (byte) ((from >> 8) & 0x000000ff);
	*(to + 2)   =  (byte) ((from >> 16) & 0x000000ff);
	*(to + 3)   =  (byte) ((from >> 24) & 0x000000ff);
}

/* Convert a portable 64 bit to a  64 bit intel item */
#ifdef XTVSER_FEATURE_SUPPORT_DISK_BIGGER_THAN_2TB

void fr_QWORD ( byte *to,  XSECTOR from)
{
	*(to + 0) = (byte) (from & 0xffULL);
	*(to + 1)   =  (byte) ((from >> 8) & 0xffULL);
	*(to + 2)   =  (byte) ((from >> 16) & 0xffULL);
	*(to + 3)   =  (byte) ((from >> 24) & 0xffULL);


	*(to + 4)   =  (byte) ((from >> 32) & 0xffULL);
	*(to + 5)   =  (byte) ((from >> 40) & 0xffULL);
	*(to + 6)   =  (byte) ((from >> 48) & 0xffULL);
	*(to + 7)   =  (byte) ((from >> 56) & 0xffULL);
	}

/* NOTE: This function is used in a test for how was xtvfs.ko compiled, 
 * with 3TB flag or not. DO NOT CHANGE function name, or the fact that it 
 * is inside the #ifdef. This will cause the test in main() of XtvfsUnit.c to fail!!!
 */
void XTVFS_dummy_3TB (void) { 
; 
}
#endif


void stringCopyWithSize(char * destination, const char * source, int size)
{
	strncpy (destination, source, size);
	if((size > 0) && (size <= (int)strlen(source))){
		destination[ size - 1 ] = '\0';
	}
}

/*---------------------------------------------------------------------------*/ 
 /*!< 

 \Description: Divide a 64bit variable by a 32bit variable 
 \Parameters: 
         \- dividend         :dividend of the division 
         \- divisor           :divisor of the division 
  
 \Returns: the result of the division,
                if the dividend is bigger than MAX_DIVIDEND_64BIT  ( 2^44 ) returns 0
 \*---------------------------------------------------------------------------*/ 

XSECTOR Divide64BitBy32(XSECTOR dividend  , XULONG divisor)
{

#ifdef __KERNEL__
    XSECTOR     ret=0, partial;

    XDEBUG_DEFINE_FUNC(Divide64BitBy32);

#ifdef XTVSER_FEATURE_SUPPORT_DISK_BIGGER_THAN_2TB
    XERR_GO(dividend<=MAX_DIVIDEND_64BIT);
#endif /*XTVSER_FEATURE_SUPPORT_DISK_BIGGER_THAN_2TB*/

    partial = (((XULONG)(dividend >> 12))/divisor) << 12;
    ret = partial * divisor;
    ret = (((XULONG)(dividend - ret)) / divisor ) + partial;
        
#ifdef XTVSER_FEATURE_SUPPORT_DISK_BIGGER_THAN_2TB
XDEBUG_EXIT_POINT
#endif /*XTVSER_FEATURE_SUPPORT_DISK_BIGGER_THAN_2TB*/

    return ret;

#else

    return (dividend/divisor);

#endif /*__KERNEL__*/

}


