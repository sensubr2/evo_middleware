/*!******************************************************************************
*  Copyright (c) NDS Limited 2011-2012
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the license that you have entered into with NDS Limited.
*  Use of this material without an express license from NDS Limited
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
********************************************************************************
*
*  Project Name         : MDM
*  Task/Module Name     : Storage module
*  File Name            : mdm_storage.c
*  Author               : Shruthi  G M
*  Originated           : 26/3/13
*
*  Description          : This file will have all the internal MDM implementation
*                         for stroage request functionality.
*
*******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830*/
/* ANSI Includes */
#include <string.h>
#include <stdbool.h>
#include <nds/xstd.h>
#include <stdlib.h>

/* CMCF Includes */
#include "system_common.h"
#include "systemtime.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemitc_common.h"
#include "systemutil_thread.h"
#include "systemstring.h"
#include "systemalarm.h"
#include "systemlocator.h"
#include "diag_log.h"
#include "systemutil_xml.h"
#include "systemalarm.h"
#include "dbengine_api.h"

#include "type.h"
#include "apitype.h"
#include "apirtc.h"


/*lint -save -e760 -e309 -e547  -e762*/
#include "deviceman.h"
#include "apiofs.h"
#include "content_util.h"
#include "sam.h"
#include "ucos.h"
#include "ofsevent.h"
#include "rtc.h"
#include "ofs.h"
#include "cmi_cmm.h"
#include "file.h"
#include "dsmevent.h"
#include "ofs_int.h"
/*lint -restore */


/* MDM API Includes */
#include "apimdm.h"

/* Intermodule includes */
#include "mdm_internal.h"
#include "mdm_interface.h"
#include "mdm_mdxcim_interface.h"
#include "mdm_dbe_sqlite.h"
#include "mdm_cache_mgr.h"
#include "mdm_client_interface.h"
#include "mdm_mda_interface.h"
#include "mdm_mda_cmdc.h"
#include "mdm_mda_http.h"
#include "mdm_storage.h"
#include "mdm_storage_hdd.h"
#include "mdm_utils.h"
#include "mdm_tnl_cm_client.h"
#include "mdm_log.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e760*/

/*The quota mask */
#define MDM_STORAGE_QUOTA_MASK   (0xffffffff)
#define MDM_INVALID_OFS_TAG      (0)


/*****************************************************************************
 *  Function Name : MDM_SE_Initialize
 *****************************************************************************/
 /*!
 *  \brief          Storage Engine initializes the XTV or flash or persistance
 *                  store related to the feature.
 *                  it is avoids reinitializing if already initialized for a specific
 *                  storage type.
 *
 *  \param          None.
 *
 *  \return         MDM_INT_STATUS_OK
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_SE_Initialize(MDM_STORAGE_TYPE storage_type)
{
    MDM_INT_STATUS status = MDM_INT_STATUS_OK;
    static bool    hdd_init = false;

    MDM_DECLARE_FUNCTION("MDM_SE_Initialize");
    MDM_LOG_FN_ENTRY();

    if ((MDM_STORAGE_TYPE_HDD == storage_type) && (!hdd_init))
    {
        status = MDM_HDD_ComponentRegister();
        hdd_init = true;
    }

    MDM_LOG_FN_EXIT(status);
    return (status);
}

/*****************************************************************************
 *  Function Name : MDM_SE_Register
 *****************************************************************************/
 /*!
 *  \brief          Each of the feature registers itself the callback for
 *                  the relevant storage events
 *
 *  \param          None.
 *
 *  \return         MDM_INT_STATUS_OK
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_SE_Register(MDM_STORAGE_TYPE storage_type,
                                    MDM_STORAGE_CLBK storage_clblk)
{
    MDM_INT_STATUS status = MDM_INT_STATUS_OK;

    MDM_DECLARE_FUNCTION("MDM_SE_Register");
    MDM_LOG_FN_ENTRY();

    if (storage_type == MDM_STORAGE_TYPE_HDD)
    {
        status = MDM_HDD_InternalClientRegister(storage_clblk);
    }

    MDM_LOG_FN_EXIT(status);
    return (status);
}

/*****************************************************************************
 *  Function Name : MDM_SE_DeRegisterStorageCallback
 *****************************************************************************/
 /*!
 *  \brief          This function removes the client from the list of registered clients
 *                  HDD will be blocked on this client, if this client is left unattended
 *
 *  \param          None.
 *
 *  \return         MDM_INT_STATUS_OK
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_SE_DeRegisterStorageCallback(MDM_STORAGE_TYPE storage_type,
                                                              MDM_STORAGE_CLBK storage_clblk)
{
    MDM_INT_STATUS status = MDM_INT_STATUS_OK;

    MDM_DECLARE_FUNCTION("MDM_SE_DeRegisterStorageCallback");
    MDM_LOG_FN_ENTRY();

    if (storage_type == MDM_STORAGE_TYPE_HDD)
    {
        status = MDM_HDD_InternalClientDeRegister(storage_clblk);
    }

    MDM_LOG_FN_EXIT(status);
    return (status);
}


/*****************************************************************************
 *  Function Name : MDM_SE_GetStorageStatus
 *****************************************************************************/
 /*!
 *  \brief       The state of these persistance store at the requested point of time.
 *               Inactive and OK status will be returned.
 *
 *  \param       None.
 *
 *  \return      MDM_INT_STATUS_OK
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_SE_GetStorageStatus(uint8_t * filename)
{
    MDM_INT_STATUS     mdm_status = MDM_INT_STATUS_OK;
    MDM_STORAGE_STATE  storage_state = MDM_STORAGE_STATE_UNDEF;

    MDM_DECLARE_FUNCTION("MDM_SE_GetStorageStatus");
    MDM_LOG_FN_ENTRY();

    if (filename[0] == 'h')
    {
        MDM_HDD_GetStorageStatus(&storage_state);
        if (MDM_STORAGE_STATE_PVR != storage_state)
        {
            mdm_status = MDM_INT_STATUS_STORAGE_INACTIVE;
        }
    }
    else if( (filename[0] == 'f') ||
             (filename[0] == 'b') ||(filename[0] == 'l') )
    {
        /*always ffs/bfs storage status is OK */
        mdm_status = MDM_INT_STATUS_OK;
    }

    MDM_LOG_INFO1(("filename: %s storage_state:%d", filename,storage_state));

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_SE_CreateDirectory
 *****************************************************************************/
 /*!
 *  \brief           This function CREATES the MDM Directory for the specified storage path.
 *
 *  \param[in]
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_SE_CreateDirectory(uint8_t*  directory_path)
{
    MDM_INT_STATUS    mdm_status = MDM_INT_STATUS_OK;

    MDM_DECLARE_FUNCTION("MDM_SE_CreateDirectory");
    MDM_LOG_FN_ENTRY();

    mdm_status = MDM_SE_GetStorageStatus(directory_path);

    if (MDM_INT_STATUS_STORAGE_INACTIVE != mdm_status)
    {
        if (directory_path[0] == 'h')
        {
            mdm_status = MDM_HDD_CreateDirectory(directory_path);
        }
        else if (directory_path[0] == 'f' ||  directory_path[0] == 'l' )
        {
            if(OK != OfsCreateDirectory(directory_path))
            {
                MDM_LOG_ERROR(("failed to create a directory:%s", directory_path));
                mdm_status = MDM_INT_STATUS_NOT_OK;
            }
        }
    }
    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}



/*****************************************************************************
 *  Function Name : MDM_SE_DeleteDirectoryAsync
 *****************************************************************************/
 /*!
 *  \brief           This function delete the given MDM Directory storage path.
 *
 *  \param[in]
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_SE_DeleteDirectoryAsync(
                                            uint8_t *directory_path,
                                            MDM_STORAGE_CLBK storage_clbk)
{
    MDM_INT_STATUS            mdm_status = MDM_INT_STATUS_OK;
    MDM_STORAGE_EVENT         stroage_event;

    MDM_DECLARE_FUNCTION("MDM_SE_DeleteDirectoryAsync");
    MDM_LOG_FN_ENTRY();

    mdm_status = MDM_SE_GetStorageStatus(directory_path);

    MDM_LOG_INFO1(("Path: %s",directory_path));

    if (MDM_INT_STATUS_STORAGE_INACTIVE != mdm_status)
    {
        if (directory_path[0] == 'h')
        {
           mdm_status = MDM_HDD_DeleteDirectory(directory_path,storage_clbk);
        }
        else if ((directory_path[0] == 'f') || (directory_path[0] == 'l'))
        {
            /* delete directoy in flash */
            if(OK != OfsRemoveDirectory(directory_path))
            {
                MDM_LOG_ERROR(("failed to delete directory for:%s", directory_path));
            }

            stroage_event = MDM_STORAGE_EVENT_DELDIR_SUCCESS;

            /* in case of storage is flash, then post call this callback from here. Because
             * ofs is not supporting Async deletion for flash. But MDM can't handle code based
             * on Sync somewhere & Async some where. So, we are triggering this callback from
             * mdm itself to post a msg */
            if(directory_path[0] == 'f')
            {
                storage_clbk(MDM_STORAGE_TYPE_FLASH, MDM_STORAGE_STATE_ON, stroage_event);
            }
            else
            {
                storage_clbk(MDM_STORAGE_TYPE_TMPFS, MDM_STORAGE_STATE_ON, stroage_event);
            }
        }

    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/*****************************************************************************
 *  Function Name : MDM_SE_AnaylseStorage
 *****************************************************************************/
 /*!
 *  \brief          This function is used to check if the persistance is ready.
 *                  Returns inactive status if not ready else OK.
 *
 *  \param          storage_path: storage path.
 *
 *  \return         MDM_INT_STATUS_OK
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_SE_AnaylseStorage(uint8_t * storage_path)
{

    MDM_INT_STATUS mdm_status = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_SE_AnaylseStorage");
    MDM_LOG_FN_ENTRY();

    if (storage_path[0] == 'h')
    {
        mdm_status = MDM_HDD_GetStorageState();
    }
    else if ((storage_path[0] == 'f') || (storage_path[0] == 'l'))
    {
        mdm_status = MDM_INT_STATUS_OK;
    }


  MDM_LOG_FN_EXIT(mdm_status);
  return (mdm_status);
}


/*****************************************************************************
 *  Function Name : MDM_SE_Open
 *****************************************************************************/
 /*!
 * \brief      .
 *              As of current implementation based on schema sync read is
 *              supported for BFS://,FFS:// and FILE://.
 *
 * \param[in]     filename          : filename in which data to be written.
 *
 * \param[in]     object_tag           : pointer to buffer to write data into file.
 *

 *  \return     Returns the status of the request as MDM_INT_STATUS.
 *              possible values are
 *              MDM_INT_STATUS_OK - Request executed successfully.
 *              MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *              MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_SE_Open(UBYTE *  filename,
                            UBYTE  *    open_mode,
                            OBJ_TAG*    object_tag)
{
    MDM_INT_STATUS      mdm_status = MDM_INT_STATUS_OK;
    STATUS              ofs_status = OK;

    MDM_DECLARE_FUNCTION("MDM_SE_Open");
    MDM_LOG_FN_ENTRY();

    do
    {
        if(NULL == filename)
        {
            MDM_LOG_FATAL(("filename is NULL"));
            mdm_status = MDM_INT_STATUS_INVALID_PARAM;
            break;
        }

        MDM_LOG_PARAMS(("filename: %s", filename));

        /* Open the given file with ofs as "w" mode */
        ofs_status =  OFSOpen(
                            filename,
                            open_mode,
                            0,
                            object_tag,
                            (OS_EVENT*) NULL);
        if(OK != ofs_status)
        {
            if (MDM_INVALID_OFS_TAG != *object_tag)
            {
               OFSClose(*object_tag);
            }
            MDM_LOG_FATAL(("Failed to Open Object with OFS, Status: 0x%X",
                                    ofs_status));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }
    }while(false);

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/*****************************************************************************
 *  Function Name : MDM_SE_Seek
 *****************************************************************************/
 /*!
 * \brief      .
 *              As of current implementation based on schema sync read is
 *              supported for BFS://,FFS:// and FILE://.
 *
 * \param[in]     filename          : filename in which data to be written.
 *
 * \param[in]     object_tag           : pointer to buffer to write data into file.
 *

 *  \return     Returns the status of the request as MDM_INT_STATUS.
 *              possible values are
 *              MDM_INT_STATUS_OK - Request executed successfully.
 *              MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *              MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_SE_Seek(
                        OFS_SEEK_MODE   seek_mode,
                        uint32_t         offset,
                        OBJ_TAG         obj_tag)
{
    MDM_INT_STATUS      mdm_status = MDM_INT_STATUS_OK;
    STATUS              ofs_status = OK;
    MW_LONG64           mw_offset;

    MDM_DECLARE_FUNCTION("MDM_SE_Seek");
    MDM_LOG_FN_ENTRY();

    mw_offset.data[0] = (LONG)(offset & MDM_STORAGE_QUOTA_MASK);
    mw_offset.data[1] = 0;

    ofs_status = OfsSeekfsObject(obj_tag,seek_mode, &mw_offset);
    if(OK != ofs_status)
    {
        MDM_LOG_FATAL(("Failed to Seek Object with OFS, Status: 0x%X",
                            ofs_status));
        mdm_status = MDM_INT_STATUS_NOT_OK;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/*****************************************************************************
 *  Function Name : MDM_SE_WriteData
 *****************************************************************************/
 /*!
 * \brief      .This function is for writing data in an file.
 *              Obtains a file specified by the object_tag parameter, writes
 *              the block of data length (ULONG bytes_to_write) pointed by pbuffer
 *              to the current position in the file.
 *              In case of BFS:// or OFS:// schema the total bytes written successfully
 *              is returned as bytes_written (ULONG * bytes_written).
 *              If the sync_flag is true the synchronous write is done
 *              else it will be asynchronous.
 *
 *              As of current implementation based on schema sync read is
 *              supported for BFS://,FFS:// and FILE://.
 *
 * \param[in]     filename          : filename in which data to be written.
 *
 * \param[in]     pbuffer           : pointer to buffer to write data into file.
 *
 * \param[in]     size              : number of bytes to write to buffer
 *
 *  \return     Returns the status of the request as MDM_INT_STATUS.
 *              possible values are
 *              MDM_INT_STATUS_OK - Request executed successfully.
 *              MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *              MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_SE_WriteData(
                    uint8_t *         filename,
                    const uint8_t *   pbuffer,
                    uint32_t          size)
{
    MDM_INT_STATUS      mdm_status = MDM_INT_STATUS_OK;
    OBJ_TAG             object_tag = 0;
    ULONG               bytes_written;
    STATUS              ofs_status = OK;
    bool                bfile_open = false;

    MDM_DECLARE_FUNCTION("MDM_SE_WriteData");
    MDM_LOG_FN_ENTRY();

    do
    {
        if(NULL == filename)
        {
            MDM_LOG_FATAL(("filename is NULL"));
            mdm_status = MDM_INT_STATUS_INVALID_PARAM;
            break;
        }
        MDM_LOG_PARAMS(("filename: %s", filename));

        mdm_status = MDM_SE_GetStorageStatus(filename);

        if (MDM_INT_STATUS_STORAGE_INACTIVE == mdm_status)
        {
            break;
        }

        /* Open the given file with ofs as "w" mode */
        ofs_status = OFSOpen(
                            filename,
                            (UBYTE *)"w",
                            size,
                            &object_tag,
                            (OS_EVENT*) NULL);
        if(OK != ofs_status)
        {
            if (MDM_INVALID_OFS_TAG != object_tag)
            {
               OFSClose(object_tag);
            }
            MDM_LOG_FATAL(("Failed to Open Object with OFS, Status: 0x%X",
                                    ofs_status));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        bfile_open = true;

        /* Write data into the file by using pbuffer & object_tag */
        ofs_status = OFSWrite (
                            object_tag,
                           (void *) pbuffer,
                            size,
                            &bytes_written,
                            (BOOLEAN)true);  /* for synchronous write operation */
        if(OK != ofs_status)
        {
            MDM_LOG_FATAL(("Failed to write data with OFS, Status: 0x%X",
                                    ofs_status));

            if (MDM_INT_STATUS_OK != MDM_SE_DeleteData(filename))
            {
                MDM_LOG_FATAL(("Failed to clear data on write "
                      "file bytes mismatch, Status: 0x%X",ofs_status));
            }
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

    } while(false);

    if(bfile_open)
    {
        /* Close the file */
        ofs_status = OFSClose(object_tag);
        if (OK != ofs_status)
        {
            MDM_LOG_FATAL(("Failed to Close Object with OFS, Status: 0x%X",
                                ofs_status));
            mdm_status = MDM_INT_STATUS_NOT_OK;
        }
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/*****************************************************************************
 *  Function Name : MDM_SE_Write
 *****************************************************************************/
 /*!
 * \brief      .
 *              As of current implementation based on schema sync write is
 *              supported for BFS://,FFS:// and FILE://.
 *
 * \param[in]     filename          : filename in which data to be written.
 *
 * \param[in]     object_tag           : pointer to buffer to write data into file.
 *

 *  \return     Returns the status of the request as MDM_INT_STATUS.
 *              possible values are
 *              MDM_INT_STATUS_OK - Request executed successfully.
 *              MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *              MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_SE_Write(
                            uint8_t *         filename,
                            const uint8_t *   pbuffer,
                            uint32_t             size,
                            OBJ_TAG           obj_tag)
{
    MDM_INT_STATUS      mdm_status = MDM_INT_STATUS_OK;
    ULONG               bytes_written;
    STATUS              ofs_status = OK;

    MDM_DECLARE_FUNCTION("MDM_SE_Write");
    MDM_LOG_FN_ENTRY();

    /* To avoid PCLint Warning */
    filename = filename;

    ofs_status = OFSWrite(
                       obj_tag,
                       (void *)pbuffer,
                       size,
                       &bytes_written,
                       (BOOLEAN)true); /* for synchronous write operation */
    if((OK != ofs_status) || (size != bytes_written))
    {
        /* Close the file */
        ofs_status = OFSClose(obj_tag);
        if(OK != ofs_status)
        {
            MDM_LOG_FATAL(("Failed to Close Object with OFS, Status: 0x%X",
                                ofs_status));
            mdm_status = MDM_INT_STATUS_NOT_OK;
        }
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_SE_Read
 *****************************************************************************/
 /*!
 * \brief      .
 *              As of current implementation based on schema sync read is
 *              supported for BFS://,FFS:// and FILE://.
 *
 * \param[in]     filename          : filename in which data to be written.
 *
 * \param[in]     object_tag           : pointer to buffer to write data into file.
 *

 *  \return     Returns the status of the request as MDM_INT_STATUS.
 *              possible values are
 *              MDM_INT_STATUS_OK - Request executed successfully.
 *              MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *              MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_SE_Read(
                        OBJ_TAG     obj_tag,
                        uint8_t*    pbuffer,
                        uint32_t    size)
{
   MDM_INT_STATUS      mdm_status = MDM_INT_STATUS_OK;
   uint32_t            bytes_read;
   STATUS              ofs_status = OK;
   ULONG               temp_value = 0;

   MDM_DECLARE_FUNCTION("MDM_SE_Read");
   MDM_LOG_FN_ENTRY();


    MDM_LOG_INFO1(("APIOfsObjectReadData called 0x%X pbuffer 0x%X size %u",
                        obj_tag,
                        pbuffer,
                        size));

    /* Read data into the pbuffer from the file */
    ofs_status = OFSReadObject(
                        obj_tag,
                        pbuffer,
                        size,
                        &temp_value,
                        (BOOLEAN)true);/* for synchronous read operation */
    bytes_read = (uint32_t)temp_value;

    if((OK != ofs_status)  || (size != bytes_read))
    {
        MDM_LOG_FATAL(("Failed to Read data with OFS, Status: 0x%X bytes:%d size:%d",
                                ofs_status,bytes_read,size ));
        mdm_status = MDM_INT_STATUS_NOT_OK;
    }

    MDM_LOG_INFO1(("Read data with OFS, Status: 0x%X bytes:%d size:%d",
                                    ofs_status,bytes_read,size ));


   MDM_LOG_FN_EXIT(mdm_status);
   return (mdm_status);
}


/*****************************************************************************
 *  Function Name : MDM_SE_Close
 *****************************************************************************/
 /*!
 * \brief      .
 *              As of current implementation based on schema sync read is
 *              supported for BFS://,FFS:// and FILE://.
 *
 * \param[in]     filename          : filename in which data to be written.
 *
 * \param[in]     object_tag           : pointer to buffer to write data into file.
 *

 *  \return     Returns the status of the request as MDM_INT_STATUS.
 *              possible values are
 *              MDM_INT_STATUS_OK - Request executed successfully.
 *              MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *              MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_SE_Close(OBJ_TAG obj_tag)
{
    MDM_INT_STATUS      mdm_status = MDM_INT_STATUS_OK;
    STATUS              ofs_status = OK;

    MDM_DECLARE_FUNCTION("MDM_SE_Close");
    MDM_LOG_FN_ENTRY();

    ofs_status = OFSClose(obj_tag);
    if(OK != ofs_status)
    {
        MDM_LOG_FATAL(("Failed to Close Object with OFS, Status: 0x%X",
                            ofs_status));
        mdm_status = MDM_INT_STATUS_NOT_OK;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_SE_ReadData
 *****************************************************************************/
 /*!
 * \brief       This function is for reading file data. Obtains a file specified by
 *              the object_tag parameter, reads an array of bytes_to_read
 *              (ULONG * bytes_to_read) elements and stores them in the block
 *              of memory specified by buffer.
 *              In case of BFS:// or OFS:// schema the total bytes read successfully
 *              is returned as bytes_read (ULONG * bytes_read).
 *              If the sync_flag is true the synchronous read is done else it
 *              will be asynchronous.
 *
 *              As of current implementation based on schema sync read is
 *              supported for BFS://,FFS:// and FILE://.
 *
 * \param[in]     filename          : filename from which data to be read.
 *
 * \param[in]     pbuffer           : pointer to buffer in which data to be read.
 *
 * \param[in]     size              : number of bytes to be read.
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_SE_ReadData(
                    uint8_t *         filename,
                    uint8_t *         pbuffer,
                    uint32_t          size)
{
    MDM_INT_STATUS      mdm_status = MDM_INT_STATUS_OK;
    OBJ_TAG             object_tag = 0;
    STATUS              ofs_status = OK;
    ULONG               bytes_read;
    bool                bfile_open = false;

    MDM_DECLARE_FUNCTION("MDM_SE_ReadData");
    MDM_LOG_FN_ENTRY();

    do
    {
        if(NULL == filename)
        {
            MDM_LOG_FATAL(("filename is NULL"));
            mdm_status = MDM_INT_STATUS_INVALID_PARAM;
            break;
        }

        MDM_LOG_PARAMS(("filename:%s", filename));

        mdm_status = MDM_SE_GetStorageStatus(filename);

        if (MDM_INT_STATUS_STORAGE_INACTIVE == mdm_status)
        {
            break;
        }

        /* Open the given file with ofs as "r" mode */
        ofs_status = OFSOpen(
                            filename,
                            (UBYTE *)"r",
                            size,
                            &object_tag,NULL);
        if(OK != ofs_status)
        {
            if (MDM_INVALID_OFS_TAG != object_tag)
            {
               OFSClose(object_tag);
            }
            MDM_LOG_FATAL(("Failed to Open Object with OFS, Status: 0x%X",
                                    ofs_status));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        bfile_open = true;

        MDM_LOG_PARAMS(("APIOfsObjectReadData called"));

        /* Read data into the pbuffer from the file */
        ofs_status = OFSReadObject(
                            object_tag,
                            pbuffer,
                            size,
                            &bytes_read,
                            (BOOLEAN)true); /* for synchronous read operation */
        if((OK != ofs_status) || (size != bytes_read))
        {
            MDM_LOG_FATAL(("Failed to Read data with OFS, Status: 0x%X",
                                    ofs_status));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

    } while(false);


    if(bfile_open)
    {
        /* Close the file */
        ofs_status = OFSClose(object_tag);
        if(OK != ofs_status)
        {
            MDM_LOG_FATAL(("Failed to Close Object with OFS, Status: 0x%X",
                                ofs_status));
            mdm_status = MDM_INT_STATUS_NOT_OK;
        }
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_SE_DeleteData
 *****************************************************************************/
 /*!
 *  \brief         The function invokes the calls for dleteion of the specified file
 *
 * \param[in]
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_SE_DeleteData(
                    const uint8_t *     filename)
{
    MDM_INT_STATUS      mdm_status = MDM_INT_STATUS_OK;
    STATUS              ofs_status = OK;

    MDM_DECLARE_FUNCTION("MDM_SE_DeleteData");
    MDM_LOG_FN_ENTRY();

    do
    {
        if(NULL == filename)
        {
            MDM_LOG_FATAL(("filename is NULL"));
            mdm_status = MDM_INT_STATUS_INVALID_PARAM;
            break;
        }

        MDM_LOG_PARAMS(("filename: %s", filename));

        mdm_status = MDM_SE_GetStorageStatus((uint8_t*)filename);

        if (MDM_INT_STATUS_STORAGE_INACTIVE == mdm_status)
        {
            break;
        }

        /* Remove the file */
        ofs_status = OFSRemove(filename);
        if(OK != ofs_status)
        {
            MDM_LOG_FATAL(("Failed to Remove the file, Status: 0x%X",
                                    ofs_status));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

    } while(false);

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_SE_GetQuotaSize
 *****************************************************************************/
 /*!
 *  \brief          This function get the total quota size from SAM.
 *
 *  \param[in]      quota_size - pointer to get the size
 *  \param[in]      client_id - client id of particular feature
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_SE_GetQuotaSize(uint32_t *quota_size, uint32_t client_id)
{
    MDM_INT_STATUS  mdm_status = MDM_INT_STATUS_OK;
    STATUS          mw_status;
    MW_LONG64       mw_quota_size = {{0}};

    MDM_DECLARE_FUNCTION("MDM_SE_GetQuotaSize");
    MDM_LOG_FN_ENTRY();

    mw_status = OfsGetQuotaObject(client_id, &mw_quota_size);
    if (OK != mw_status)
    {
        MDM_LOG_FATAL(("MDM_SE_GetQuotaSize status:0x%x",mw_status));
        mdm_status = MDM_INT_STATUS_NOT_OK;
    }
    else
    {
        *quota_size = (uint32_t)mw_quota_size.data[0] & MDM_STORAGE_QUOTA_MASK;
    }

    MDM_LOG_FN_EXIT(mdm_status);

    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_SE_GetQuotaUsedSize
 *****************************************************************************/
 /*!
 *  \brief          This function get the quota used size from SAM.
 *
 *  \param[in]      quota_used_size - pointer to get the used size
 *  \param[in]      client_id       - client id of particular feature
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_SE_GetQuotaUsedSize(uint32_t *quota_used_size, uint32_t client_id)
{
    MDM_INT_STATUS  mdm_status = MDM_INT_STATUS_OK;
    STATUS          mw_status;
    MW_LONG64       mw_quota_used_size;

    MDM_DECLARE_FUNCTION("MDM_SE_GetQuotaUsedSize");
    MDM_LOG_FN_ENTRY();

    mw_status = OfsGetQuotaUsedSizeObject(client_id, &mw_quota_used_size);

    if (OK != mw_status) /* If directory not present also, XTV returns OK */
    {
        MDM_LOG_FATAL(("MDM_SE_GetQuotaUsedSize status:0x%x",mw_status));
        mdm_status = MDM_INT_STATUS_NOT_OK;
    }
    else
    {
        *quota_used_size = (uint32_t)mw_quota_used_size.data[0] & MDM_STORAGE_QUOTA_MASK;
    }

    MDM_LOG_FN_EXIT(mdm_status);

    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_SE_GetQuotaAvailablle
 *****************************************************************************/
 /*!
 *  \brief          This function to calculate the free size from SAM.
 *
 *  \param[in]      quota_avail_size - pointer to get the available size
 *  \param[in]      client_id        - client id of particular feature

 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_SE_GetQuotaAvailable(uint32_t *quota_avail_size, uint32_t client_id)
{
    MDM_INT_STATUS  mdm_status = MDM_INT_STATUS_NOT_OK;
    uint32_t        quota_size,
                    quota_used_size;

    MDM_DECLARE_FUNCTION("MDM_SE_GetQuotaAvailablle");
    MDM_LOG_FN_ENTRY();

    if(MDM_INT_STATUS_OK != (mdm_status = MDM_SE_GetQuotaSize(&quota_size, client_id)))
    {
        MDM_LOG_FATAL(("MDM_SE_GetQuotaAvailable status:0x%x", mdm_status));
        mdm_status = MDM_INT_STATUS_NOT_OK;
    }
    else
    {
        if(MDM_INT_STATUS_OK != (mdm_status = MDM_SE_GetQuotaUsedSize(&quota_used_size, client_id)))
        {
            MDM_LOG_FATAL(("MDM_SE_GetQuotaAvailable status:0x%x", mdm_status));
            mdm_status = MDM_INT_STATUS_NOT_OK;
        }
        else
        {
            *quota_avail_size = quota_size - quota_used_size;
            MDM_LOG_INFO1(("Quota Available Size:%u", *quota_avail_size));
        }
    }
    MDM_LOG_FN_EXIT(mdm_status);

    return (mdm_status);
}


/*****************************************************************************
 *  Function Name : MDM_SE_GetQuotaStatus
 *****************************************************************************/
 /*!
 *  \brief          This function gets the quota from the SAM and checks against the configured value.
 *                    Returns available and ot available based on the availability.
 *
 *  \param[in]  pointer to get the size
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_SE_GetQuotaStatus(uint8_t *               path,
                                     xuint64_t *             config_quota,
                                     API_MDM_QUOTA_RESPONSE* quota_status,
                                     uint32_t                client_id)
{
    MDM_INT_STATUS      mdm_status = MDM_INT_STATUS_OK;
    STATUS              mw_status = NOT_OK;
    xuint64_t           quota_size = u32_to_xuint64_t(0, 0);
    MW_LONG64           req_quota = {{0}};

    MDM_DECLARE_FUNCTION("MDM_SE_GetQuotaStatus");
    MDM_LOG_FN_ENTRY();

    /*avoid pclint*/
    path = path;

    *quota_status = API_MDM_QUOTA_RESPONSE_UNDEF;

    mw_status = OfsGetQuotaObject(client_id, &req_quota);

    if(OK != mw_status)
    {
        MDM_LOG_FATAL(("MDM_SE_GetQuotaAvailable status:0x%x", mw_status));
        mdm_status = MDM_INT_STATUS_NOT_OK;
    }
    else
    {
        quota_size = u32_to_xuint64_t((uint32_t)req_quota.data[1],(uint32_t)req_quota.data[0]);

        MDM_LOG_INFO1(("Retrieved quota_size:%u %u Configured :quota_size:%u %u ",
                                        xuint64_t_low(&quota_size),
                                        xuint64_t_high(&quota_size),
                                        xuint64_t_low(config_quota),
                                        xuint64_t_high(config_quota)));

        if ( xuint64_t_cmp(config_quota,&quota_size) > 0)
        {
            *quota_status = API_MDM_QUOTA_RESPONSE_NOT_AVAILABLE;
        }
        else
        {
            *quota_status =  API_MDM_QUOTA_RESPONSE_AVAILABLE;
        }
    }

    MDM_LOG_INFO1(("Quota Status %d ",*quota_status));

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/*****************************************************************************
 *  Function Name : MDM_SE_AcknowledgeStorage
 *****************************************************************************/
 /*!
 *  \brief          This on suspend or disconnect notification from  XTV.. MDM client is to acknowledge
 *                  XTV of handling the event and not performing any further action related
 *                  accessing the XTV/HDD.
 *
 *  \param          None.
 *
 *  \return         MDM_INT_STATUS_OK
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_SE_AcknowledgeStorage(uint8_t * storage_path, MDM_STORAGE_STATE storage_state)
{

    MDM_INT_STATUS mdm_status = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_SE_AcknowledgeStorage");
    MDM_LOG_FN_ENTRY();

    if (storage_path[0] == 'h')
    {
        if ((storage_state == MDM_STORAGE_STATE_SUSPEND)
            || (storage_state == MDM_STORAGE_STATE_RELEASE_ACCESS))
        {
            mdm_status = MDM_HDD_AcknowledgeDiskSuspend();
        }
        else if (storage_state == MDM_STORAGE_STATE_DISCONNECT)
        {
            mdm_status = MDM_HDD_AcknowledgeDiskStop();
        }
        
    }

  MDM_LOG_FN_EXIT(mdm_status);
  return (mdm_status);
}



/*****************************************************************************
 *  Function Name : MDMX_SE_DelDir_Clbk
 *****************************************************************************/
 /*!
 *  \brief          On Directory Deletion, respective callaback is invoked to
 *                  intimate the status of directory deletion succesfull or unsuccessfull.
 *
 *  \param          None.
 *
 *  \return         MDM_INT_STATUS_OK
 *
 *****************************************************************************/
void MDM_SE_DelDirClbk(SAM_STATUS status, SAMRmDirPL* payload)
{

    MDM_DECLARE_FUNCTION("MDM_SE_DelDirClbk");
    MDM_LOG_FN_ENTRY();

    if (NULL != payload)
    {
        MDM_HDD_DirActionClbk(status,payload);
    }
    else
    {
        MDM_LOG_ERROR(("payload is NULL"));
    }

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}


/*****************************************************************************
 *  Function Name : MDM_STORAGE_ProcessMsg
 *****************************************************************************/
 /*!
 *  \brief          The Processing the storage events.
 *
 *  \param          None.
 *
 *  \return         MDM_INT_STATUS_OK
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_SE_ProcessMsg(
                            uint32_t    event,
                            void *      event_payload,
                            uint32_t    payload_size)
{
    MDM_INT_STATUS      mdm_status = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_STORAGE_ProcessMsg");
    MDM_LOG_FN_ENTRY();

    /* To remove PCLINT warning */
    payload_size = payload_size;
    event_payload = event_payload;

    switch(MDM_GET_EVENT(event))
    {
        case MDM_INT_EV_RESUME_DEL_DIR:
        {
            mdm_status = MDM_HDD_ResumeDelDir();
        }
        break;


        case MDM_INT_EV_ACK_SUSPEND:
        {
            mdm_status = MDM_HDD_AcknowledgeDiskSuspend();
        }
        break;

        default:
            break;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_SE_IsStorageActive
 *****************************************************************************/
 /*!
 *  \brief          The get the state of the requested storage.
 *
 *
 *  \param[in]  pointer to get the size
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
bool MDM_SE_IsStorageActive(
                    uint8_t *         filename)
{
    bool                storage_active = false;

    MDM_DECLARE_FUNCTION("MDM_SE_IsStorageActive");
    MDM_LOG_FN_ENTRY();

    if((NULL != filename) &&
       (MDM_INT_STATUS_OK == MDM_SE_GetStorageStatus(filename)))
    {
        storage_active = true;
    }

    MDM_LOG_FN_EXIT(storage_active);
    return (storage_active);
}

/*****************************************************************************
 *  Function Name : MDM_SE_ChangeStorageStatus
 *****************************************************************************/
 /*!
 *  \brief          This function informs the storage to Spin Up/Down depending on the
 *                  spin_down flag
 *
 *
 *  \param          to_be_spinned_down - true if HDD needs to be spinned down
                                        - false if HDD needs to be spinned up
 *
 *  \return         MDM_INT_STATUS_OK
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_SE_ChangeStorageStatus(bool to_be_spinned_down)
{
    MDM_INT_STATUS mdm_status   = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_SE_ChangeStorageStatus");
    MDM_LOG_FN_ENTRY();

    mdm_status = MDM_HDD_RequestForSpinUpDown(to_be_spinned_down);

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}



/*****************************************************************************
 *  Function Name : MDM_SE_HandleQuota
 *****************************************************************************/
 /*!
 *  \brief          This function operates on the geiven size and the output size.
 *                  The operation performed arre add,sub and compare if it is HDD,
 *                  which supports quota else for flash it returs OK.
 *
 *  \param          file_path- path of the file(HDD, FLASH)
 *  \param          file_size_in- input file size
 *  \param          fiile_size_out - output filesize
 *  \param          value_operation - opeartion to be performed
 *
 *  \return         MDM_INT_STATUS_OK
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_SE_HandleQuota(uint8_t * file_path,uint32_t file_size_in,uint32_t *file_size_out,MDM_SE_QUOTA_OPERATE value_operation)
{

    MDM_INT_STATUS mdm_status = MDM_INT_STATUS_OK;

    MDM_DECLARE_FUNCTION("MDM_SE_HandleQuota");
    MDM_LOG_FN_ENTRY();

    if (file_path[0] == 'f')
    {
        mdm_status  = MDM_INT_STATUS_OK;
    }
    else if(file_path[0] == 'h')
    {
        switch(value_operation)
        {
            /* The size should be multiples of 32 hence shifting the filesize by 15 bits and multiplying the sector size.*/
            case MDM_SE_QUOTA_VAL_ADD:
            {
                *file_size_out =
                            *file_size_out +(((file_size_in>>MDM_SECTOR_SHIFT_VALUE) + 1) * MDM_XTV_SECTOR_SIZE);


            }
            break;

            case MDM_SE_QUOTA_VAL_SUB:
            {
              *file_size_out =
                            *file_size_out -(((file_size_in>>MDM_SECTOR_SHIFT_VALUE) + 1) * MDM_XTV_SECTOR_SIZE);

            }
            break;

            case MDM_SE_QUOTA_VAL_COMPARE:
            {
                if (*file_size_out > file_size_in)
                {
                    mdm_status = MDM_INT_STATUS_OK;
                }
                else
                {
                    mdm_status = MDM_INT_STATUS_NOT_OK;
                }
            }
            break;

            default:
                mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }
    }
    else
    {
        MDM_LOG_ERROR(("not supported file path: %c",file_path[0]));
        mdm_status  = MDM_INT_STATUS_NOT_OK;

    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}




