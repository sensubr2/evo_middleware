/*****************************************************************************
*  Copyright (c) 2014  : NDS
*
*  P R O P R I E T A R Y    &     C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : XTV Core
*  Task/Module Name    : Zlib
*  File Name           : ofs_port.c
*  Author              : Satish A
*  Creation Date       : 04/Aug/2014
*
*  Description         : OFS File system port implementation. This file has all
*                        the calls regarding the File System(FS) support for Zlib
*
******************************************************************************/

/* ANSI Standard Includes */
#include "stdio.h"
#include "string.h"

/* General Includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* API Includes */
#include "apitype.h"
#include "apixdbg.h"
#include "apiofs.h"
#include "apirtc.h"

/* Intermodule includes */
#include "coredbg.h"
#include "bfs.h"
#include "rtc.h"
#include "ofs.h"
#include "zlib_ofs_port.h"

#define SAM_STORAGE_QUOTA_MASK				(0xffffffff)
#define INVALID_OFS_OBJECT_TAG      		0
#define FILE    							void
/* Max Active number of file support. So at any given instance 2 clients can be supported */
#define OFS_PORT_MAX_NO_OF_FILE_SUPPORT		4

/* Holds the active file information */
static OFS_FILE_INFO	 f_ofs_port_file_info[OFS_PORT_MAX_NO_OF_FILE_SUPPORT] = {{0}};

extern STATUS OfsSeekfsObject(OBJ_TAG objtag, OFS_SEEK_MODE whence, MW_LONG64 *poffset);

/********************** FUNCTIONS Definition *******************/

/*******************************************************************************
 *  Function Name : OFS_WRAP_Open
 ******************************************************************************/
 /*!
 *  \brief          1. This function must be called to open a file with
 *                     appropriate mode by giving the filename. \n
 *                  2. To create a file, open file with OFS.
 *
 *  \param[in]      char                     *fname
 *  \param[in]      BFS_FILE_MODE_SUPPORTED  requested_mode
 *
 *  \return         Success Case: File Handler ( OFS_FILE_INFO* ) \n
 *                  Failure Case: NULL
 *
 ******************************************************************************/
FILE* OFS_WRAP_Open(const UBYTE *fname, 
                    BFS_FILE_MODE_SUPPORTED requested_mode)
{
    UBYTE			*open_mode  = NULL;
    STATUS			ofs_status = OK;
    OBJ_TAG			object_tag = INVALID_OFS_OBJECT_TAG;
    ULONG 			arr_indx = 0;

    if (fname == NULL)
    {
        return NULL;
    }

    if (requested_mode == READONLY)
    {
        open_mode = (UBYTE *)"r";
    }
    else
    {
        open_mode = (UBYTE *)"w+";
    }

    /* Open the given file with ofs */
    ofs_status =  OFSOpen(fname,open_mode,0,&object_tag,(OS_EVENT*) NULL);
    if (OK == ofs_status)
    {
        OFS_MSG(( CORE_SEVERITY_NONE, INS_FILE_LINE, 
            "OFS_PORT: OFSOpen ofs_status:%d & object_tag %ld ", ofs_status, object_tag)); 

        for (arr_indx = 0; arr_indx < OFS_PORT_MAX_NO_OF_FILE_SUPPORT; arr_indx++)
        {
            if (f_ofs_port_file_info[arr_indx].p_object_tag == INVALID_OFS_OBJECT_TAG)
            {
                f_ofs_port_file_info[arr_indx].created_time = OSTimeGet();
                f_ofs_port_file_info[arr_indx].size = 0; /* Truncate the file in this mode */
                f_ofs_port_file_info[arr_indx].mode = requested_mode;
                f_ofs_port_file_info[arr_indx].p_object_tag = object_tag;
                return ((FILE*)&f_ofs_port_file_info[arr_indx]);
            }
        }
    }

    if (INVALID_OFS_OBJECT_TAG != object_tag)
    {
       OFSClose(object_tag);
    }

    return (NULL);
}

/*******************************************************************************
 *  Function Name : OFS_WRAP_Close
 ******************************************************************************/
 /*!
 *
 * \brief           1. This function will close the file for which the handler
 *                     has been given.
 *
 *  \param[in]      OFS_FILE_INFO *file_pointer
 *
 *  \return         Success Case: 0(zero) \n
 *                  Failure Case: 1(NOT_OK)
 *
 ******************************************************************************/
int OFS_WRAP_Close(FILE *ofs_file_pointer)
{
    int				return_value = NOT_OK;
    OFS_FILE_INFO	*file_pointer = (OFS_FILE_INFO *)ofs_file_pointer;
    ULONG 			arr_indx = 0;

    if ( (file_pointer != NULL) && (file_pointer->p_object_tag != INVALID_OFS_OBJECT_TAG) )
    {
        OFSClose(file_pointer->p_object_tag);
        for (arr_indx = 0; arr_indx < OFS_PORT_MAX_NO_OF_FILE_SUPPORT; arr_indx++)
        {
            if (f_ofs_port_file_info[arr_indx].p_object_tag == file_pointer->p_object_tag)
            {
                memset(&f_ofs_port_file_info[arr_indx], 0, sizeof(OFS_FILE_INFO));
                break;
            }
        }
        return_value = OK;
    }
    else
    {
        OFS_MSG(( CORE_SEVERITY_NONE, INS_FILE_LINE, 
            "OFS_WRAP_Close: SUSPICIOUS!!!  file_pointer is NULL : return_value:%d",return_value ));
    }

    return (return_value);
}

/*******************************************************************************
 *  Function Name : OFS_WRAP_Write
 ******************************************************************************/
 /*!
 *
 *  \brief          1. This function must be called to write data to a file.
 *
 *  \param[in]      UBYTE*      buf  - This is the pointer to the data buffer.
 *  \param[in]      int         size - This is the size of the buffer.
 *  \param[in]      OFS_FILE_INFO*   file_pointer
 *
 *  \return         int   Number of bytes written.
 *
 ******************************************************************************/
int OFS_WRAP_Write(UBYTE *buf, 
                   int size, 
                   FILE *ofs_file_pointer)
{
    ULONG			bytes_written = 0;
    OFS_FILE_INFO	*file_pointer = (OFS_FILE_INFO *)ofs_file_pointer;
    STATUS          ofs_status = OK;

    if ((NULL != buf) && (NULL != file_pointer) )
    {
        ofs_status = OFSWrite(file_pointer->p_object_tag,(void *)buf,size,
            &bytes_written,(BOOLEAN)TRUE);  /* for synchronous write operation */
        if (OK == ofs_status)
        {
            /*
               Currently seek() is not used while writing data into a file, so what ever we write 
               will always be appended and also file size will have proper value. 
               if this function is used along with seek(), then update the implementation 
               properly so that file size hold the proper value.
            */
            file_pointer->size += bytes_written;
        }

        OFS_MSG(( CORE_SEVERITY_NONE, INS_FILE_LINE, 
            "OFS_PORT: OFS_WRAP_Write ofs_status:%d,bytes_written:%d,object_tag:%ld ", 
            ofs_status, bytes_written,file_pointer->p_object_tag)); 
        
    }
    else
    {
        OFS_MSG(( CORE_SEVERITY_NONE, INS_FILE_LINE,
            "OFS_WRAP_Write: File_pointer and partition pointers are NULL: return_value:%d",bytes_written ));
    }

    return ( bytes_written );
}

/*******************************************************************************
 *  Function Name : OFS_WRAP_Read
 ******************************************************************************/
 /*!
 *
 * \brief         1. This function reads the requested amount of data from the
 *                   current offset.
 *
 *  \param[in]    int        size  - The amount of data to be read from file.
 *  \param[in]    OFS_FILE_INFO*  file_pointer
 *
 *  \parma[out]   UBYTE*     buf   - The data is written to this buffer. This
 *                                   must be allocated by the caller.
 *
 *  \return       Success Case: number of bytes of data that is read. \n
 *                Failure Case: 0(zero)
 *
 ******************************************************************************/
int OFS_WRAP_Read(UBYTE* buf, 
                  int size, 
                  FILE *ofs_file_pointer)
{
    ULONG			bytes_read = 0;
    OFS_FILE_INFO	*file_pointer = (OFS_FILE_INFO *)ofs_file_pointer;
    STATUS          ofs_status = OK;

    if ( (NULL != file_pointer) && (NULL != buf) )
    {
        /* Read data into the pbuffer from the file */
        ofs_status = OFSReadObject(file_pointer->p_object_tag,buf,
            size,(ULONG *)&bytes_read,(BOOLEAN)TRUE);		/* for synchronous read operation */        
        
        OFS_MSG(( CORE_SEVERITY_NONE, INS_FILE_LINE, 
            "OFS_PORT: OFSReadObject ofs_status:%d,p_object_tag:%ld ", 
            ofs_status,file_pointer->p_object_tag)); 

    }
    else
    {
        OFS_MSG(( CORE_SEVERITY_NONE, INS_FILE_LINE,
            "OFS_WRAP_Read","File_pointer is NULL : return_value:%d",bytes_read ));
    }

    return bytes_read;
}

/*******************************************************************************
 *  Function Name : OFS_WRAP_Seek
 ******************************************************************************/
 /*!
 *
 * \brief         1. This function will seek the file, i.e., the offset of the
 *                   file will be updated. It does not check for the file mode.
 *
 *
 *  \param[in]    OFS_FILE_INFO*  file_pointer
 *  \param[in]    ULONG      offset   - The offset to which the seek has to be
 *                                      performed.
 *  \param[in]    SEEK_TYPE  origin    - The position from where the seek has to
 *                                       be performed, i.e., from the beginning,
 *                                       current offset or end of file.
 *
 *  \parma[out]    None.
 *
 *  \return        Success Case: 0(zero)  \n
 *                 Failure Case: 1(NOT_OK)
 *
 ******************************************************************************/
int OFS_WRAP_Seek(FILE *ofs_file_pointer, 
                  ULONG offset, 
                  SEEK_TYPE origin)
{
    int				resultant_offset = NOT_OK;
    OFS_FILE_INFO	*file_pointer = (OFS_FILE_INFO *)ofs_file_pointer;
    MW_LONG64       mw_offset;
    STATUS          ofs_status = OK;

    if (file_pointer != NULL)
    {
        mw_offset.data[0] = (LONG)(offset & SAM_STORAGE_QUOTA_MASK);
        mw_offset.data[1] = 0;

        ofs_status = OfsSeekfsObject(file_pointer->p_object_tag, origin, &mw_offset);
        
        if(OK == ofs_status)
        {
            resultant_offset = OK;
        }
    }
    else
    {
        OFS_MSG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "OFS_WRAP_Seek",
            "File_pointer is NULL : resultant_offset:%d ",resultant_offset));
    }

    return ( resultant_offset );
}

/*******************************************************************************
 *  Function Name : OFS_WRAP_Delete
 ******************************************************************************/
 /*!
 *
 * \brief         1. This function will delete the file.
 *
 *
 *  \param[in]    char *fname - The name of the file to be deleted. This must be
 *                              same as that which was given during creation. \n
 *
 *  \parma[out]    None.
 *
 *  \return        Success Case: 0(zero) \n
 *                 Failure Case: 1(NOT_OK)
 *
 ******************************************************************************/
int OFS_WRAP_Delete(const UBYTE *fname)
{
    int return_value = NOT_OK;

    if ( fname != NULL )
    {
        /* Remove the file */
        OFSRemove(fname);
        return_value = OK;
    }
    return ( return_value );
}

/*******************************************************************************
 *  Function Name : OFS_WRAP_Rewind
 ******************************************************************************/
 /*!
 *
 * \brief        Refer OFS_WRAP_Seek() for explanation. The seek type will be from
 *               the beginning of file.
 *
 ******************************************************************************/
int OFS_WRAP_Rewind(FILE *file_pointer)
{
    int return_value = NOT_OK;

    if (file_pointer != NULL)
    {
        return_value = OFS_WRAP_Seek(file_pointer, 0, SEEK_FROM_FILE_BEGIN );
    }
    else
    {
        OFS_MSG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "OFS_WRAP_Feof",
              "SUSPICIOUS!!! file_pointer is NULL"));
    }
    return ( return_value );
}

/*******************************************************************************
 *  Function Name : OFS_WRAP_Feof
 ******************************************************************************/
 /*!
 *
 * \brief         1. This function will inform whether the end of file is
 *                   reached. \n
 *
 *  \param[in]    OFS_FILE_INFO    *file_pointer
 *
 *  \parma[out]    None.
 *
 *  \return        0(zero), 1(NOT_OK). See above for explanation
 *
 ******************************************************************************/
int OFS_WRAP_Feof(FILE *ofs_file_pointer)
{
    int				return_value = NOT_OK;
    OFS_FILE_INFO	*file_pointer = (OFS_FILE_INFO *)ofs_file_pointer;

    if (file_pointer != NULL)
    {

    }
    else
    {
        OFS_MSG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "OFS_WRAP_Feof",
              "SUSPICIOUS!!! Partition or/and File Pointers are NULL"));
    }
    return ( return_value );
}

/*******************************************************************************
 *  Function Name : OFS_WRAP_Flush
 ******************************************************************************/
 /*!
 *
 * \brief        this function just acts as a stub
 *
 ******************************************************************************/
int OFS_WRAP_Flush(const FILE *ofs_file_pointer)
{
    int				return_value = OK;
    OFS_FILE_INFO	*file_pointer = (OFS_FILE_INFO *)ofs_file_pointer;

    if (file_pointer != NULL)
    {

    }
    return ( return_value );
}

/*******************************************************************************
 *  Function Name : OFS_WRAP_Tell
 ******************************************************************************/
 /*!
 *
 * \brief        This function will return the current offset of the file.
 *
 ******************************************************************************/
int OFS_WRAP_Tell(FILE *ofs_file_pointer)
{
    OFS_FILE_INFO	*file_pointer = (OFS_FILE_INFO *)ofs_file_pointer;
    int				return_value = NOT_OK;

    if (file_pointer != NULL)
    {

    }
    else
    {
        OFS_MSG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "OFS_WRAP_Tell",
            "SUSPICIOUS!!! file pointer is NULL"));
    }
    return ( return_value );
}
