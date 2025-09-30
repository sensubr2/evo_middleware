/* minigzip.c -- simulate gzip using the zlib compression library
 * Copyright (C) 1995-2005 Jean-loup Gailly.
 * For conditions of distribution and use, see copyright notice in zlib.h
 */

/*
 * minigzip is a minimal implementation of the gzip utility. This is
 * only an example of using zlib and isn't meant to replace the
 * full-featured gzip. No attempt is made to deal with file systems
 * limiting names to 14 or 8+3 characters, etc... Error checking is
 * very limited. So use minigzip only for testing; use gzip for the
 * real thing. On MSDOS, use only on file names without extension
 * or in pipe mode.
 */

/* @(#) $Id$ */

#include <stdio.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <errno.h>

#include "zutil.h"
#include "zlib.h"

#ifdef STDC
#  include <string.h>
#  include <stdlib.h>
#endif

#ifdef USE_MMAP
#  include <sys/mman.h>
#endif


#define DELETE_SRC 1
#define RW_ALL (S_IRUSR|S_IWUSR|S_IRGRP|S_IWGRP|S_IROTH|S_IWOTH)

#if defined(MSDOS) || defined(OS2) || defined(WIN32) || defined(__CYGWIN__)
#if 0
#  include <io.h>
#endif
#  define SET_BINARY_MODE(file) setmode(fileno(file), O_BINARY)
#else
#  define SET_BINARY_MODE(file)
#endif

#ifdef VMS
#  define unlink delete
#  define GZ_SUFFIX "-gz"
#endif
#ifdef RISCOS
#  define unlink remove
#  define GZ_SUFFIX "-gz"
#  define fileno(file) file->__file
#endif
#if defined(__MWERKS__) && __dest_os != __be_os && __dest_os != __win32_os
#  include <unix.h> /* for fileno */
#endif

#if !defined(Z_HAVE_UNISTD_H) && !defined(_LARGEFILE64_SOURCE)
#ifndef WIN32 /* unlink already in stdio.h for WIN32 */
  extern int unlink OF((const char *));
#endif
#endif

#if defined(UNDER_CE)
#  include <windows.h>
#  define perror(s) pwinerror(s)

/* Map the Windows error number in ERROR to a locale-dependent error
   message string and return a pointer to it.  Typically, the values
   for ERROR come from GetLastError.

   The string pointed to shall not be modified by the application,
   but may be overwritten by a subsequent call to strwinerror

   The strwinerror function does not change the current setting
   of GetLastError.  */

static char *strwinerror (error)
     DWORD error;
{
    static char buf[1024];

    wchar_t *msgbuf;
    DWORD lasterr = GetLastError();
    DWORD chars = FormatMessage(FORMAT_MESSAGE_FROM_SYSTEM
        | FORMAT_MESSAGE_ALLOCATE_BUFFER,
        NULL,
        error,
        0, /* Default language */
        (LPVOID)&msgbuf,
        0,
        NULL);
    if (chars != 0) {
        /* If there is an \r\n appended, zap it.  */
        if (chars >= 2
            && msgbuf[chars - 2] == '\r' && msgbuf[chars - 1] == '\n') {
            chars -= 2;
            msgbuf[chars] = 0;
        }

        if (chars > sizeof (buf) - 1) {
            chars = sizeof (buf) - 1;
            msgbuf[chars] = 0;
        }

        wcstombs(buf, msgbuf, chars + 1);
        LocalFree(msgbuf);
    }
    else {
        sprintf(buf, "unknown win32 error (%ld)", error);
    }

    SetLastError(lasterr);
    return buf;
}

static void pwinerror (s)
    const char *s;
{
    if (s && *s)
        fprintf(stderr, "%s: %s\n", s, strwinerror(GetLastError ()));
    else
        fprintf(stderr, "%s\n", strwinerror(GetLastError ()));
}

#endif /* UNDER_CE */

#ifndef GZ_SUFFIX
#  define GZ_SUFFIX ".gz"
#endif
#define SUFFIX_LEN (sizeof(GZ_SUFFIX)-1)

#define BUFLEN      16384
#define MAX_NAME_LEN 1024

#if 0                                                    /* inside Zutil.h*/
#ifdef MAXSEG_64K
#  define local static
   /* Needed for systems with limitation on stack size. */
#else
#  define local
#endif
#endif
char *prog;

void error            OF((const char *msg));
int  gz_compress      OF((int in, gzFile out));
#ifdef USE_MMAP
int  gz_compress_mmap OF((int in, gzFile out));
#endif
int  gz_uncompress    OF((gzFile in, int out));
int  file_compress    OF((char  *file, char *mode));
int  file_uncompress  OF((char  *file));
int  main             OF((int argc, char *argv[]));

/* ===========================================================================
 * Display error message and exit
 */
void error(msg)
    const char *msg;
{                  
    printf("%s: %s\n", prog, msg);                                                                           
}

/* ===========================================================================
 * Compress input to output then close both files.
 */

int gz_compress(in, out)
    int in;
    gzFile out;
{
    local char buf[BUFLEN];
    int len;
    int err;
    
#ifdef USE_MMAP
    /* Try first compressing with mmap. If mmap fails (minigzip used in a
     * pipe), use the normal fread loop.
     */
   
    if (gz_compress_mmap(in, out) == Z_OK)
    {
      return Z_OK;;
    }
#endif
    for (;;)
    {
      len=read(in,buf,sizeof(buf));
      if((-1)==len)
      {       
        return Z_ERRNO;                                                                                                                              
      }
      
      if (len == 0)
      {
        break;
      }
      
      if (gzwrite(out, buf, (unsigned)len) != len)
      {          
        error(gzerror(out, &err));
        return Z_ERRNO;                                                                                  
      }
    }
    (void)close(in);
    if (gzclose(out) != Z_OK) 
    {
      return Z_ERRNO;
    }

    return Z_OK;
}

#ifdef USE_MMAP /* MMAP version, Miguel Albrecht <malbrech@eso.org> */

/* Try compressing the input file at once using mmap. Return Z_OK if
 * if success, Z_ERRNO otherwise.
 */
int gz_compress_mmap(in, out)
    int in;
    gzFile out;
{
    int len;
    int err;
    int ifd = fileno(in);
    caddr_t buf;    /* mmap'ed buffer for the entire input file */
    off_t buf_len;  /* length of the input file */
    struct stat sb;
  
    /* Determine the size of the file, needed for mmap: */
    if (fstat(ifd, &sb) < 0)
    {
      return Z_ERRNO;
    }
    buf_len = sb.st_size;

    if (buf_len <= 0)
    {
      return Z_ERRNO;
    }

    /* Now do the actual mmap: */
    buf = mmap((caddr_t) 0, buf_len, PROT_READ, MAP_SHARED, ifd, (off_t)0);
    if (buf == (caddr_t)(-1))
    {
      return Z_ERRNO;
    }

    /* Compress the whole file at once: */
    len = gzwrite(out, (char *)buf, (unsigned)buf_len);

    if (len != (int)buf_len) 
    {     
     error(gzerror(out, &err)); 
     return Z_ERRNO;                                                                         
    }
    
    munmap(buf, buf_len);
    (void)close(in);
    if (gzclose(out) != Z_OK)
    {                                                          
      return Z_ERRNO;
    }

    return Z_OK;
  
}
#endif /* USE_MMAP */

/* ===========================================================================
 * Uncompress input to output then close both files.
 */
int gz_uncompress(in, out)
    gzFile in;
    int out;
{
    local char buf[BUFLEN];
    int len;
    int err;

    
    for (;;) 
    {
        len = gzread(in, buf, sizeof(buf));
        if (len < 0) 
        {
          error (gzerror(in, &err));                                                            
          return Z_ERRNO;
        }
        if (len == 0)
        {
          break;
        }

        if ((int)write( out,buf, (unsigned)len) != len) 
        {                                                                     
          return Z_ERRNO;
        }
    }
    if (close(out)) 
    {
      return Z_ERRNO;                                                            
    }

    if (gzclose(in) != Z_OK)
    {
      return Z_ERRNO;                                                  
    }

  return Z_OK;
}

#define USE_GZDOPEN_COMPRESS 1
/* ===========================================================================
 * Compress the given file: create a corresponding .gz file and remove the
 * original.
 */
int file_compress(file, mode)
    char  *file;
    char  *mode;
{
    local char outfile[MAX_NAME_LEN];
    int in;                                                                    
    gzFile out;

    if (strlen(file) + strlen(GZ_SUFFIX) >= sizeof(outfile)) {
        fprintf(stderr, "%s: filename too long\n", prog);
        exit(1);
    }

    strcpy(outfile, file);
    strcat(outfile, GZ_SUFFIX);

    in=open(file,O_RDONLY,RW_ALL);
    if((-1)==in)
    {
      return Z_ERRNO;                                                                        
    }

    /* to make sure gzdopen() works*/
    #if USE_GZDOPEN_COMPRESS
    {
      int fd=(-1);
      
       fd=open(outfile,O_RDWR|O_CREAT,RW_ALL);
        if((-1)==fd)
        {
          char msg[50];
			(void)strerror_r(errno, msg, (size_t)50);
			printf("\n %s", msg);         
        }
        else
        {
          out=gzdopen(fd, mode);
        }
    }        
    #else     
    out = gzopen(outfile, mode);
    #endif
    
    if (out == NULL) 
    {
      return Z_ERRNO;                                                                    
    }

    gz_compress(in, out);

 #if DELETE_SRC
    unlink(file);
#endif                                                          

return Z_OK;
 
}

#define USE_GZDOPEN_DCOMPRESS 0
/* ===========================================================================
 * Uncompress the given file and remove the original.
 */
int file_uncompress(file)
    char  *file;
{
    local char buf[MAX_NAME_LEN];
    char *infile, *outfile;
    int out;
    gzFile in;
    uInt len = (uInt)strlen(file);

    if (len + strlen(GZ_SUFFIX) >= sizeof(buf)) {
        fprintf(stderr, "%s: filename too long\n", prog);
        exit(1);
    }

    strcpy(buf, file);

    if (len > SUFFIX_LEN && strcmp(file+len-SUFFIX_LEN, GZ_SUFFIX) == 0) 
    {    
        infile = file;
        outfile = buf;
        outfile[len-3] = '\0';
    }
    else
    {
        outfile = file;
        infile = buf;
        strcat(infile, GZ_SUFFIX);
    }

  /* to make sure gzdopen() works*/
    #if USE_GZDOPEN_DCOMPRESS
    {
      int fd=(-1);      

       fd=open(infile,O_RDONLY,RW_ALL);
        if((-1)==fd)
        {
          char msg[50];
			(void)strerror_r(errno, msg, (size_t)50);
			printf("\n %s", msg);  
        }          
        else
        {
          in=gzdopen(fd, "rb");
        }
    }
    #else
    in = gzopen(infile, "rb");
    #endif
    if (in == NULL) 
    {
        return Z_ERRNO;
    }
    
    out = open(outfile, O_WRONLY|O_CREAT,RW_ALL);
    if ((-1)==out )
    {
        return Z_ERRNO;
    }

    if(gz_uncompress(in, out))
    {
      return Z_ERRNO;
    }
    else
    {
#if DELETE_SRC
      unlink(infile);
#endif
      return Z_OK;
    }
  
}


/* ===========================================================================
 * Usage:  [-c] [-d] [-f] [-h] [-r] [-1 to -9] [files...]
 *   -c : write to standard output
 *   -d : decompress
 *   -f : compress with Z_FILTERED
 *   -h : compress with Z_HUFFMAN_ONLY 
 *   -r : compress with Z_RLE
 *   -1 to -9 : compression level
 */
/* see test.c for usage examples */       

int minigzip_main(argc, argv)
    int argc;
    char *argv[];
{
    int copyout = 0;
    int uncompr = 0,err=Z_OK;
    gzFile file;
    char *bname, outmode[20];
  
    strcpy(outmode, "wb6 ");

    /* no need to pass dummy argv[0] */

    while (argc > 0)
    {
      if (strcmp(*argv, "-c") == 0)
      {
        copyout = 1;    
      }   
      else if (strcmp(*argv, "-d") == 0)
      {
        uncompr = 1;
      }
      else if (strcmp(*argv, "-f") == 0)
      {
        outmode[3] = 'f';
      }
      else if (strcmp(*argv, "-h") == 0)
      {
          outmode[3] = 'h';
      }
      else if (strcmp(*argv, "-r") == 0)
      {
        outmode[3] = 'R';
      }
      else if ((*argv)[0] == '-' && (*argv)[1] >= '1' && (*argv)[1] <= '9' && (*argv)[2] == 0)
      {
        outmode[2] = (*argv)[1];
      }
      else
      {
        break;
      }
      argc--;
      argv++;
    }

    if (outmode[3] == ' ')
    {
       outmode[3] = 0;
    }
    
    if (argc == 0) 
    {

      printf("PLEASE ENTER ARGUMENTS\n");
      return Z_ERRNO;
#if 0
        SET_BINARY_MODE(stdin);
        SET_BINARY_MODE(stdout);
        if (uncompr)                                                                  
        {
            file = gzdopen(fileno(stdin), "rb");
            if (file == NULL) error("can't gzdopen stdin");
            gz_uncompress(file, stdout);
        }
        else 
        {
            file = gzdopen(fileno(stdout), outmode);
            if (file == NULL) error("can't gzdopen stdout");
            gz_compress(stdin, file);
        }
#endif        
    } 
    else 
    {
        do 
        {
            if (uncompr) 
            {            
              if(file_uncompress(*argv))
              {
                printf("\nFAILED TO DE-COMPRESS\n");
                err=Z_ERRNO;
              }
            }
            else 
            {                       
              if(file_compress(*argv, outmode))
              {
               printf("\nFAILED TO COMPRESS\n");
               err=Z_ERRNO;
              }
            }
        } while (argv++, --argc);
    }

    return err;
}
