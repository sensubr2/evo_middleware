/* Zlib_Util.c: example of proper use of zlib's inflate() and deflate()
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

#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <fcntl.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#include "zutil.h"
#include "ioapi.h"
#include "iofusion.h"
#include "zlib_util.h"
#include "zlib.h"
#include "system_common.h"




#if defined(MSDOS) || defined(OS2) || defined(WIN32) || defined(__CYGWIN__)
#  include <fcntl.h>

#  define SET_BINARY_MODE(file) setmode(fileno(file), O_BINARY)
#else
#  define SET_BINARY_MODE(file)
#endif

#define CHUNK 16384

#define ZLIB_FILEFUNC_MODE_READ      (1)
#define ZLIB_FILEFUNC_MODE_WRITE     (2)
#define ZLIB_FILEFUNC_MODE_CREATE    (8)



/* Compress from file source to file dest until EOF on source.
   def() returns ZLIB_STATUS_OK on success, ZLIB_STATUS_ERROR if memory could not be
   allocated for processing,if an invalid compression
   level is supplied, if the version of zlib.h and the
   version of the library linked do not match, or if there is
   an error reading or writing the files. */
SYSTEM_STATUS ZLIB_API_CompressFile(uint8_t *source, uint8_t *dest, ZLIB_COMPRESS_MODE compress_mode)
{
    int flush,i=0;
    unsigned have;
    z_stream strm;
    char *in;
    char* out;
    SYSTEM_STATUS ret = ZLIB_STATUS_OK,call_status = ZLIB_STATUS_OK;
    voidpf inputFile;
    voidpf outFile;

    if((NULL == source) ||
       (NULL == dest))
    {
        ret = ZLIB_STATUS_ERROR;
    }
    else
    {
        /* map the compression level */
        switch (compress_mode)
        {
            case ZLIB_COMPRESS_MODE_NO_COMPRESSION:
               compress_mode = Z_NO_COMPRESSION;
               break;
            case ZLIB_COMPRESS_MODE_BEST_SPEED:
               compress_mode = Z_BEST_SPEED;
               break;
            case ZLIB_COMPRESS_MODE_BEST_COMPRESSION:
               compress_mode = Z_BEST_COMPRESSION;
               break;
            case ZLIB_COMPRESS_MODE_DEFAULT:
               compress_mode = Z_DEFAULT_COMPRESSION;
               break;
            default :
              ret = ZLIB_STATUS_ERROR;  /* unexpected compression level */
              break;
        }

        if(ZLIB_STATUS_OK == ret)
        {
            /* initialise deflate state */
            strm.zalloc = Z_NULL;
            strm.zfree = Z_NULL;
            strm.opaque = Z_NULL;
            call_status = deflateInit(&strm, compress_mode);
            if (call_status != Z_OK)
            {
                ret = ZLIB_STATUS_ERROR;
            }
            else
            {
                /* Open the file */
                inputFile = fusion_open_file_func(NULL,(const char*)source,ZLIB_FILEFUNC_MODE_READ);
                outFile   = fusion_open_file_func(NULL,(const char*)dest,ZLIB_FILEFUNC_MODE_CREATE|ZLIB_FILEFUNC_MODE_WRITE);

                if((NULL != inputFile) &&
                   (NULL != outFile))
                {
                    in = (char*) malloc(CHUNK);
                    out = (char*) malloc(CHUNK);

                    if((NULL != in) &&
                       (NULL != out))
                    {
                        /* compress until end of file */
                        do
                        {
                            i++;
                            strm.avail_in = fusion_read_file_func(NULL, inputFile,in,CHUNK);
                            if (fusion_error_file_func(NULL,inputFile))
                            {
                                ret = ZLIB_STATUS_ERROR; /* Error in reading the file */
                                break;
                            }
                            else
                            {
                                /* signal FINISH when no more data is available */
                                /* flush = feof(inputFile) ? Z_FINISH : Z_NO_FLUSH;*/ /* Need to change this in future */
                                flush = (strm.avail_in == 0)? Z_FINISH : Z_NO_FLUSH;
                                strm.next_in = in;

                                /* run deflate() on input until output buffer not full, finish
                                 compression if all of source has been read in */
                                do
                                {
                                    strm.avail_out = CHUNK;
                                    strm.next_out = out;
                                    call_status = deflate(&strm, flush);    /* no bad return value */
                                    if((call_status != Z_OK) &&
                                       (call_status != Z_STREAM_END))
                                    {
                                        ret = ZLIB_STATUS_ERROR;  /* Invlaid compress mode*/
                                        break;
                                    }
                                    else
                                    {

                                        have = CHUNK - strm.avail_out;
                                        if (fusion_write_file_func(NULL,outFile,out,have) != have || fusion_error_file_func(NULL,outFile))
                                        {
                                            ret = ZLIB_STATUS_ERROR; /* Error in writing into the file */
                                            break;
                                        }
                                    }
                                } while (strm.avail_out == 0);
                            }
                        /* done when last data in file processed */
                        } while ((flush != Z_FINISH) &&
                                 (ret == ZLIB_STATUS_OK));

                    }

                    /* clean up */
                    if(NULL != in)
                    {
                        free(in);
                    }
                    if(NULL != out)
                    {
                        free(out);
                    }
                }

                /* close the files */
                (void)fusion_close_file_func(NULL,inputFile);
                (void)fusion_close_file_func(NULL,outFile);

                (void)deflateEnd(&strm);
            }
        }
    }
    return ret;
}

/* Decompress from file source to file dest until stream ends or EOF.
   inf() returns ZLIB_STATUS_OK on success, ZLIB_STATUS_ERROR if memory could not be
   allocated for processing,  if the deflate data is
   invalid or incomplete,  if the version of zlib.h and
   the version of the library linked do not match, or  if there
   is an error reading or writing the files. */
SYSTEM_STATUS  ZLIB_API_UncompressFile(uint8_t* source, uint8_t * dest)
{
    SYSTEM_STATUS ret = ZLIB_STATUS_ERROR,call_status;
    unsigned have;
    z_stream strm;
    /*unsigned char in[CHUNK];
    unsigned char out[CHUNK];*/
    char *in;
    char *out;
    voidpf inputFile;
    voidpf outFile;

    if((NULL != source) &&
       (NULL != dest))
    {
        ret = ZLIB_STATUS_OK;

        /* Open the file */
        inputFile = fusion_open_file_func(NULL,(const char*)source,ZLIB_FILEFUNC_MODE_READ);
        outFile   = fusion_open_file_func(NULL,(const char*)dest,ZLIB_FILEFUNC_MODE_CREATE | ZLIB_FILEFUNC_MODE_WRITE);

        if((NULL != inputFile) &&
           (NULL != outFile))
        {
            /* allocate inflate state */
            strm.zalloc = Z_NULL;
            strm.zfree = Z_NULL;
            strm.opaque = Z_NULL;
            strm.avail_in = 0;
            strm.next_in = Z_NULL;
            call_status = inflateInit(&strm);
            if (call_status != Z_OK)
            {
                ret = ZLIB_STATUS_ERROR;
            }
            else
            {
                in = (char*)malloc(CHUNK);
                out = (char*)malloc(CHUNK);

                if((NULL != in) &&
                   (NULL != out))
                {
                    /* decompress until deflate stream ends or end of file */
                    do
                    {
                        strm.avail_in = fusion_read_file_func(NULL, inputFile,in,CHUNK);
                        if (fusion_error_file_func(NULL,inputFile))
                        {
                            ret = ZLIB_STATUS_ERROR;  /* Error in reading the file */
                        }
                        else
                        {
                            if (strm.avail_in == 0)
                            {
                                ret = ZLIB_STATUS_OK;
                                break;
                            }

                            strm.next_in = in;

                            /* run inflate() on input until output buffer not full */
                            do
                            {
                                strm.avail_out = CHUNK;
                                strm.next_out = out;
                                call_status = inflate(&strm, Z_NO_FLUSH);

                               /* assert(ret != Z_STREAM_ERROR);  state not clobbered */
                                switch (call_status)
                                {
                                    case Z_NEED_DICT:
                                        call_status = Z_DATA_ERROR;     /* and fall through */
                                    case Z_DATA_ERROR:
                                    case Z_MEM_ERROR:
                                        ret = ZLIB_STATUS_ERROR;
                                    default:
                                        break;
                                }
                                have = CHUNK - strm.avail_out;

                                if ((fusion_write_file_func(NULL,outFile,out,have) != have) ||
                                    (fusion_error_file_func(NULL,outFile)))
                                {
                                    ret = ZLIB_STATUS_ERROR; /* error in writing into file */
                                }
                            } while ((strm.avail_out == 0) &&
                                     (ret == ZLIB_STATUS_OK));
                        }
                    /* done when inflate() says it's done */
                    } while ((call_status != Z_STREAM_END) &&
                             (ret == ZLIB_STATUS_OK));
                }

                /* clean up and return */
                if(NULL != in)
                {
                    free(in);
                }
                if(NULL != out)
                {
                    free(out);
                }
                (void)inflateEnd(&strm);
            }
        }
        (void)fusion_close_file_func(NULL,inputFile);
        (void)fusion_close_file_func(NULL,outFile);
    }
    return ret;
}

