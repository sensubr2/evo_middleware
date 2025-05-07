/* zpipe.c: example of proper use of zlib's inflate() and deflate()
   Not copyrighted -- provided to the public domain
   Version 1.4  11 December 2005  Mark Adler */

/* Version history:
   1.0  30 Oct 2004  First version
   1.1   8 Nov 2004  Add void casting for unused return values
                     Use switch statement for inflate() return values
   1.2   9 Nov 2004  Add assertions to document zlib guarantees
   1.3   6 Apr 2005  Remove incorrect assertion in inf()
   1.4  11 Dec 2005  Add hack to avoid MSDOS end-of-line conversions
                     Avoid some compiler warnings for input and output buffers
 */

#if defined(ZLIB_MULTI_FS_SUPPORT) || defined(ZLIB_OFS_SUPPORT) || defined(BFS_USED) || defined(TEMPFS_USED)

#if defined(ZLIB_MULTI_FS_SUPPORT)

/* ANSI includes */
#include <stdio.h>
#include <string.h>
/* General includes */
#include <assert.h>

/* HDI includes */
#include "type.h"
#include "ucos.h"

/* API includes */
#include "apixdbg.h"

/* Intermodules includes */
#include "bfs.h"
#include "zlib_fs_port.h"
#include "coredbg.h"
#include "zlib.h"

#undef    fopen
#undef    fclose
#undef    ftell
#undef    fseek
#undef    fread
#undef    fwrite
#undef    feof
#undef    ferror

#define fopen         ZLIB_PORT_Open
#define fclose        ZLIB_PORT_Close
#define fseek         ZLIB_PORT_Seek
#define ftell         ZLIB_PORT_Tell
#define fread         ZLIB_PORT_Read
#define fwrite        ZLIB_PORT_Write
#define fflush        ZLIB_PORT_Flush
#define remove        ZLIB_PORT_Delete
#define feof          ZLIB_PORT_Feof
#define m_rewind      ZLIB_PORT_Rewind
#define ferror        ferror_stub
#define FILE          void


#elif defined(ZLIB_OFS_SUPPORT) 

/* ANSI includes */
#include <stdio.h>
#include <string.h>
/* General includes */
#include <assert.h>

/* HDI includes */
#include "type.h"
#include "ucos.h"

/* API includes */
#include "apixdbg.h"

/* Intermodules includes */
#include "bfs.h"
#include "zlib_ofs_port.h"
#include "coredbg.h"
#include "zlib.h"

#undef	fopen
#undef	fclose
#undef	ftell
#undef	fseek
#undef	fread
#undef	fwrite
#undef  feof
#undef	ferror

#define fopen		OFS_WRAP_Open
#define fclose  	OFS_WRAP_Close
#define fseek   	OFS_WRAP_Seek
#define ftell   	OFS_WRAP_Tell
#define fread   	OFS_WRAP_Read
#define fwrite  	OFS_WRAP_Write
#define fflush  	OFS_WRAP_Flush
#define remove  	OFS_WRAP_Delete
#define feof	 	OFS_WRAP_Feof
#define m_rewind 	OFS_WRAP_Rewind
#define ferror		ferror_stub
#define FILE    	void


#elif defined(BFS_USED) 

/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* General includes */
#include <assert.h>

/* HDI includes */
#include "type.h"
#include "ucos.h"

/* API includes */
#include "apixdbg.h"

/* Intermodules includes */
#include "bfs.h"
#include "coredbg.h"

/* Intramodules includes */
#include "zlib.h"

#undef	fopen
#undef	fclose
#undef	ftell
#undef	fseek
#undef	fread
#undef	fwrite
#undef  feof
#undef	ferror

#define fopen   BFS_API_Open
#define fclose  BFS_API_Close
#define fseek   BFS_API_Seek
#define ftell   BFS_API_Tell
#define fread   BFS_API_Read
#define fwrite  BFS_API_Write
#define fflush  BFS_API_Flush
#define remove  BFS_API_Delete
#define feof	 BFS_API_Feof
#define m_rewind BFS_API_Rewind
#define ferror	ferror_stub
#define FILE    void

#elif defined(TEMPFS_USED)

#include <stdio.h>
#include <string.h>

/* General includes */
#include <assert.h>

/* HDI includes */
#include "type.h"
#include "ucos.h"

/* API includes */
#include "apixdbg.h"

/* Intermodules includes */
#include "coredbg.h"

/* Intramodules includes */
#include "zlib.h"


#undef	fopen
#undef	fclose
#undef	ftell
#undef	fseek
#undef	fread
#undef	fwrite
#undef  feof
#undef	ferror

#define fopen   fopen
#define fclose  fclose
#define fseek   fseek
#define ftell   ftell
#define fread(a,b,c)   fread(a,1,b,c)
#define fwrite(a,b,c)   fwrite(a,1,b,c)
#define fflush  fflush
#define remove  delete
#define feof	 feof
#define m_rewind rewind
#define ferror	ferror_stub
#define FILE    void
#endif

#if defined(MSDOS) || defined(OS2) || defined(WIN32) || defined(__CYGWIN__)
#  include <fcntl.h>
#  include <io.h>
#  define SET_BINARY_MODE(file) setmode(fileno(file), O_BINARY)
#else
#  define SET_BINARY_MODE(file)
#endif

#undef CHUNK
#define CHUNK (32*1024)

/*Local Function Prototypes*/
int ferror_stub(FILE *fp);
int def(FILE *source, FILE *dest, int level);
int inf(FILE *source, FILE *dest);
void zerr(int ret);
int ZLibCompressFile(FILE *source, FILE *dest);
int ZLibUncompressFile(FILE *source, FILE *dest);


int ferror_stub(FILE *fp)
{
    return Z_OK;
}


/* Compress from file source to file dest until EOF on source.
   def() returns Z_OK on success, Z_MEM_ERROR if memory could not be
   allocated for processing, Z_STREAM_ERROR if an invalid compression
   level is supplied, Z_VERSION_ERROR if the version of zlib.h and the
   version of the library linked do not match, or Z_ERRNO if there is
   an error reading or writing the files. */
int def(FILE *source, FILE *dest, int level)
{
    int ret, flush;
    unsigned have;
    z_stream strm;
    static unsigned char in[CHUNK];			/* Static to avoid Stack Overflow */
    static unsigned char out[CHUNK];

    /* allocate deflate state */
    strm.zalloc = Z_NULL;
    strm.zfree = Z_NULL;
    strm.opaque = Z_NULL;
    ret = deflateInit(&strm, level);
    if (ret != Z_OK)
        return ret;

    /* compress until end of file */
    do {
        strm.avail_in = fread(in, CHUNK, source);
        if (ferror(source)) {
            (void)deflateEnd(&strm);
            return Z_ERRNO;
        }
        flush = feof(source) ? Z_FINISH : Z_NO_FLUSH;
        strm.next_in = in;

        /* run deflate() on input until output buffer not full, finish
           compression if all of source has been read in */
        do {
            strm.avail_out = CHUNK;
            strm.next_out = out;
            ret = deflate(&strm, flush);    /* no bad return value */
            assert(ret != Z_STREAM_ERROR);  /* state not clobbered */
            have = CHUNK - strm.avail_out;
            if (fwrite(out, have, dest) != have || ferror(dest)) {
                (void)deflateEnd(&strm);
                return Z_ERRNO;
            }
        } while (strm.avail_out == 0);
        assert(strm.avail_in == 0);     /* all input will be used */

        /* done when last data in file processed */
    } while (flush != Z_FINISH);
    assert(ret == Z_STREAM_END);        /* stream will be complete */

    /* clean up and return */
    (void)deflateEnd(&strm);
    return Z_OK;
}

/* Decompress from file source to file dest until stream ends or EOF.
   inf() returns Z_OK on success, Z_MEM_ERROR if memory could not be
   allocated for processing, Z_DATA_ERROR if the deflate data is
   invalid or incomplete, Z_VERSION_ERROR if the version of zlib.h and
   the version of the library linked do not match, or Z_ERRNO if there
   is an error reading or writing the files. */
int inf(FILE *source, FILE *dest)
{
    int ret;
    unsigned have;
    z_stream strm;
    static unsigned char in[CHUNK];
    static unsigned char out[CHUNK];

    /* allocate inflate state */
    strm.zalloc = Z_NULL;
    strm.zfree = Z_NULL;
    strm.opaque = Z_NULL;
    strm.avail_in = 0;
    strm.next_in = Z_NULL;
    ret = inflateInit(&strm);
    if (ret != Z_OK)
        return ret;

    /* decompress until deflate stream ends or end of file */
    do {
        strm.avail_in = fread(in, CHUNK, source);
        if (ferror(source)) {
            (void)inflateEnd(&strm);
            return Z_ERRNO;
        }
        if (strm.avail_in == 0)
            break;
        strm.next_in = in;

        /* run inflate() on input until output buffer not full */
        do {
            strm.avail_out = CHUNK;
            strm.next_out = out;
            ret = inflate(&strm, Z_NO_FLUSH);
            assert(ret != Z_STREAM_ERROR);  /* state not clobbered */
            switch (ret) {
            case Z_NEED_DICT:
                ret = Z_DATA_ERROR;     /* and fall through */
            case Z_DATA_ERROR:
            case Z_MEM_ERROR:
                (void)inflateEnd(&strm);
                return ret;
            }
            have = CHUNK - strm.avail_out;
            if (fwrite(out, have, dest) != have || ferror(dest)) {
                (void)inflateEnd(&strm);
                return Z_ERRNO;
            }
        } while (strm.avail_out == 0);

        /* done when inflate() says it's done */
    } while (ret != Z_STREAM_END);

    /* clean up and return */
    (void)inflateEnd(&strm);
    return ret == Z_STREAM_END ? Z_OK : Z_DATA_ERROR;
}

/* report a zlib or i/o error */
void zerr(int ret)
{
    /*fputs("zpipe: ", stderr);*/
    switch (ret) {
    case Z_ERRNO:
        CDB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,  "zerr",
            "error reading/writing\n"));
        /*if (ferror(stdin))
            fputs("error reading stdin\n", stderr);
        if (ferror(stdout))
            fputs("error writing stdout\n", stderr);*/
        break;
    case Z_STREAM_ERROR:
        CDB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,  "zerr",
            "invalid compression level\n"));
        /*fputs("invalid compression level\n", stderr);*/
        break;
    case Z_DATA_ERROR:
        CDB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,  "zerr",
            "invalid or incomplete deflate data\n"));
        /*fputs("invalid or incomplete deflate data\n", stderr);*/
        break;
    case Z_MEM_ERROR:
        CDB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,  "zerr",
            "out of memory\n"));
        /*fputs("out of memory\n", stderr);*/
        break;
    case Z_VERSION_ERROR:
        CDB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,  "zerr",
            "zlib version mismatch!\n"));
        /*fputs("zlib version mismatch!\n", stderr);*/
    }
}

int ZLibCompressFile(FILE *source, FILE *dest)
{
	m_rewind(source);
	m_rewind(dest);

    return def(source, dest, Z_BEST_SPEED);
    /*return def(source, dest, Z_BEST_COMPRESSION);*/
}

int ZLibUncompressFile(FILE *source, FILE *dest)
{
	m_rewind(source);
	m_rewind(dest);
    return inf(source, dest);
}


/* Test Example */
#ifdef DISABLE
/* compress or decompress from stdin to stdout */
int main(int argc, char **argv)
{
    int ret;
	FILE *fp,*to;

	fp = fopen("D:\\fdump1.dbc",READONLY);
	to = fopen("D:\\fdump_pipe.dbc",READWRITE_WRITE_FROM_BEGINNING);

    /* avoid end-of-line conversions */
    SET_BINARY_MODE(stdin);
    SET_BINARY_MODE(stdout);

    /* do compression if no arguments */
    if (argc == 1) {
        ret = def(stdin, stdout, Z_DEFAULT_COMPRESSION);
        if (ret != Z_OK)
            zerr(ret);
        return ret;
    }

    /* do decompression if -d specified */
    else if (argc == 2 && strcmp(argv[1], "-d") == 0) {
        ret = inf(fp, to);
        if (ret != Z_OK)
            zerr(ret);
        return ret;
    }

    /* otherwise, report usage */
    else {
        fputs("zpipe usage: zpipe [-d] < source > dest\n", stderr);
        return 1;
    }
}
#endif

#endif
