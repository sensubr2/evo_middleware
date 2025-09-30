

/*****************************************************************************
 * *  Copyright (c) 2020  : SYNAMEDIA
 * *
 * *  P R O P R I E T A R Y        C O N F I D E N T I A L
 * *
 * *  The copyright of this document is vested in SYNAMEDIA Limited without
 * *  whose prior written permission its contents must not be published,adapted
 * *  or reproduced in any form or disclosed or issued to any third party.
 * ******************************************************************************
 * *
 * *  Task/Module Name    :  dai-mwif-and-cdi-mock
 * *  File Name           :  iris-mw-ffs-api-mock.c
 * *
 * *  Description         : mock Interface for MW storage FFS module
 * *                      :
 * ******************************************************************************/

/* ANSI includes */
#include <string.h>
#include <stdio.h>
#include <stdint.h>
#include <inttypes.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include <stdlib.h>
#include <utime.h>
#include <errno.h>

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
/* General Includes */
#include "type.h"
#include "device.h"
#include "xtvtypes.h"

/* XTV Includes */
#include "x37_ctlg.h"

/* API Includes */
#include "apitype.h"
#include "apisvm.h"

#undef S_IRUSR 
#undef S_IWUSR 
#undef S_IXUSR 
#undef S_IRWXU 

#include "api_ffs.h"

/* Storage Includes */
#include "nvcfg.h"
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#else
#include "type.h"
#endif /*FEATURE_EPGE_NVRAM_TLV_FORMAT*/
#include <fcntl.h>

/*****************************************************************************
 *  *  Local Definitions
 *   *****************************************************************************/
#define TEST_FILE_NAME_LENTGH 255

/*****************************************************************************
 *  *  Local variables
 *   *****************************************************************************/

/*****************************************************************************
 *  *  Local function declarations
 *   *****************************************************************************/
static  int iris_mpl_ffs_CreateAbsolutePath ( _in_ char* actualPath ,_out_ char* AbsPath );
/*****************************************************************************
 *  *  API implementation
 *   *****************************************************************************/

FFS_ERROR  STORAGE_API_CreateDirectory(_in_ UBYTE *directory_name)
{
    int ret = 0;
    char AbsPath[TEST_FILE_NAME_LENTGH] ={0} ;
    if (0 == (ret=iris_mpl_ffs_CreateAbsolutePath((char*)directory_name,AbsPath)))
    {
        mkdir(AbsPath, 0777);
    }
    return ret;
}

FFS_ERROR  STORAGE_API_DeleteDirectory(_in_ UBYTE *directory_name)
{
    int ret = 0;
    char AbsPath[TEST_FILE_NAME_LENTGH] ={0} ;
    char Deltedir[TEST_FILE_NAME_LENTGH] ={0} ;


    if (0 == (ret=iris_mpl_ffs_CreateAbsolutePath((char*)directory_name,AbsPath)))
    {
       (void) snprintf(Deltedir,TEST_FILE_NAME_LENTGH, "rm -rf  %s",AbsPath);
        printf (" %s",Deltedir);
        system(Deltedir);
    }
    return ret;
}

FFS_ERROR STORAGE_API_GetFile(_in_ UBYTE *file_name, _in_ OPEN_MODE open_mode, _in_ ULONG file_size,
                              _in_ BOOLEAN create, _out_ ULONG* file_id)
{
    int ret = 0;
    char AbsPath[TEST_FILE_NAME_LENTGH] ={0} ;

    if(file_id)
    {
         iris_mpl_ffs_CreateAbsolutePath((char*)file_name,AbsPath);

         if(create && file_size == 0)
         {
             *file_id = open(AbsPath,(O_CREAT | O_WRONLY | O_TRUNC), (mode_t )(S_IRUSR + S_IWUSR));
         }
         else
         {
             *file_id = (ULONG)open((char*)AbsPath, open_mode, 0666);
         }

         if(*file_id == -1)
         {
             ret = 5;
             printf (" OPEN Error[%s] [%s] [%d] [%d] [%d]\n",AbsPath,strerror(errno),create,*file_id,ret);
         }
    }
    else
    {
        ret = 1;
    }

    return ret;

}

FFS_ERROR STORAGE_API_CloseFile(_in_ ULONG file_id)
{
    int ret = 0;
    if(file_id != -1)
    {
        close(file_id);
    }
    else
    {
        ret =1;
    }
    return ret;
}

FFS_ERROR STORAGE_API_WriteFile(_in_ ULONG file_id, _in_ ULONG offset, _in_ UBYTE *data, _in_ ULONG size)
{
    int ret = 0;
    if ( file_id != -1 )
    {
        write(file_id,data,size);
    }
    else
    {
        ret = 1;
    }
    return ret;
}

FFS_ERROR STORAGE_API_ReadFile(_in_ ULONG file_id, _in_ ULONG offset, _out_ UBYTE *data, _in_ ULONG* size)
{
    int ret = 0;

    if ( file_id != -1 && size)
    {
        *size = read(file_id,data,*size);
    }
    else
    {
        ret = 1;
        *size = 0;
    }
    return ret;
}

static  int iris_mpl_ffs_CreateAbsolutePath ( _in_ char* actualPath ,_out_ char* AbsPath )
{
    int ret = 0;
    if( actualPath && AbsPath )
    {
        const char *path = realpath("./", NULL);
       (void) snprintf(AbsPath,TEST_FILE_NAME_LENTGH, "%s%s",path,actualPath);
    }
    else
    {
        ret = 1;
    }
    return ret;
}

