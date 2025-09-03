/*****************************************************************************
*  Copyright (c) 2005  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Fusion 1 (F1)
*  Task/Module Name    :  HDI to CDI Conversion Layer
*  File Name           :  shim_nvram.c
*  Author              :  Nigel Parsons
*  Originated          :
*
*  Description         :  Source file for NVRAM HDI and Initialization
*                      :  functions
*
*  CQs fixed:
*  ULive00628395 - NVRAM size - rounding off issue
******************************************************************************
*
*  Modification History  (Ref. CVS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   ravis  $$Date:   Sep 01 2006 11:22:44  $
*
******************************************************************************/
/*Ulive00756477 - NVRAM Clear is observed while OTA software download (Foreground / Rollback) v1.35.5_MNT_Bharti*/
/*CQ=>ULive00883507 - CLONE of 797596: Porting the Changes from previous Bharti MNT to the SHIM2.0 Main Stream Latest - v1.86 */
/*CQ=>ULive00884629-Segregation of interface entry/exit logs from internal entry exit logs v1.87*/
/*CQ=>ULive01106930 - [CI] enphb1 :Default values not getting updated after doing Restore Factory v2.26,v2.47*/
/*CQ=>ULive01265629 - Compilation breaks seen on STBS platform, NVRAM related compilation issue v2.70 */
/*CQ=>ULive00646511 - For supporting nvram of size of 64k or more in shim. v2.79*/
/*CQ=>ULive01715482 - [EGP]File Nvram permission issue - CI_324 */
/*CQ=>ULive01941955 - CLONE of 312881: Sometimes, after EMM triggering and reset, loader doesn’t download. - CI_436 */
/*CQ=>ULive02061761 - Display Welcome Image using drivers CI_475*/
/*
    CQ=>ULive02213432 - Modify the NVRam size as user configurable CI_484
    CQ=>ULive02219895 - Using this CQ to add support to read nvram.dat file from mnt/flash/
    CQ=>ULive01502019-Implement the Passive Standby Suspend feature CI_501
*/

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <semaphore.h>
#include <errno.h>
#include <string.h> /*memcpy*/
#include <stdbool.h>

#include "type.h"
#include "hditype.h"
//#include "swconfig.h"
#include "hdinvram.h"
#include "ucos.h"
#include"drvinit.h"

#include "shim_debug.h"


/******************/
/*  LOCAL MACROS  */
/******************/
#define NVRAM_DBG

#define NVRAM_NTRY             1//SHIM_LOG_INTERNAL_ENTRY
#define NVRAM_XIT              2//SHIM_LOG_INTERNAL_EXIT
#define NVRAM_MSG              3//SHIM_LOG_DEBUG_HIGH
#define NVRAM_ERR              4//SHIM_LOG_ERROR
#define ALL_FEATURES        5//

#define NVRAM_OPEN          open
#define NVRAM_CLOSE         close
#define NVRAM_READ          read

#define HDI_FILE_NVRAM

#ifndef MAX_NVRAM_SIZE
#define MAX_NVRAM_SIZE      (32 * 1024)
#endif /* !MAX_NVRAM_SIZE */

#define MAX_SUPPORTED_NVRAM_SIZE (64 * 1024)

#if defined (HDI_FILE_NVRAM)
/* Use a file rather than real nvram */
#ifdef STORE_FILE_NVRAM_IN_FLASH
#define NVRAM_FILENAME  "/mnt/flash/nvram.dat"
#else

#ifndef NVRAM_FILENAME
#define NVRAM_FILENAME  "/NDS/bin/nvram.dat"
#endif
#endif
#endif

#define DRIVER_BASE             "/dev/nds/"
#define NVRAM_DEVICE            DRIVER_BASE"nvram0"

#include "diagout.h"

#ifdef _DEBUG
#define DBG_MSG_NVRAM(X)        //NEXUS_SHIM_MSG(X)
#define DBG_WRN_NVRAM(X)         //NEXUS_SHIM_WRN(X)
#define DBG_ERR_NVRAM(X)         NEXUS_SHIM_ERR(X)
#else
#define DBG_MSG_NVRAM(X)
#define DBG_WRN_NVRAM(X)
#define DBG_ERR_NVRAM(X)
#endif //_DEBUG

/**********************/
/*  GLOBAL VARIABLES  */
/**********************/
#ifndef HDI_FAKE_NVRAM
static int      nvram_fd = -1; /* NVRAM file descriptor */
#endif
static off_t    nvram_size; /* size of nvram */
static OS_EVENT *nvram_sem;
static UBYTE *nvram_cache = NULL;


HDI_STATUS CloseNVRAMDevice(void);

/****************************************************************************
 *
 *  Function Name : extern void CloseNVRAM()
 *  Description   : Closes the nvram file descriptor
 *
 *
 *  Arguments In  : None
 *
 *
 *  Modifies      : N/A
 *  Returns       : HDI_STATUS    OK if successful
 *
 ******************************************************************************/
HDI_STATUS CloseNVRAMDevice(void)

{
   HDI_STATUS retVal = OK;
   UBYTE       os_err = OS_NO_ERR;

   DBG_MSG_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Enter  - closeNVRAM\n"));

       /* insert CDI stuff here */
    OSSemPend(nvram_sem, OS_NO_TIMEOUT, &os_err);
    if(os_err != OS_NO_ERR)
    {
        DBG_ERR_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NVRAM - HDIReadNvramXt OSSemPend failure %d\n",os_err));
        return NOT_OK;
    }
#ifndef HDI_FAKE_NVRAM
    if(-1 == nvram_fd)
    {
        DBG_ERR_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_FATAL,"NVRAM -  NVRAM FileDESC Not opened previously\n"));
        retVal = NOT_OK;
    }
    else
    {
        if(-1 == NVRAM_CLOSE(nvram_fd))
        {
            DBG_ERR_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_FATAL,"NVRAM -  CLOSE Failed errorno %d\n",errno));
            retVal = NOT_OK;
        }
        else
        {
             nvram_fd = -1;
             DBG_MSG_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "NVRAM Closed sucessfully"));
        }
    }
#endif  /* #ifndef HDI_FAKE_NVRAM */

    os_err = (UBYTE)OSSemPost(nvram_sem);
    if(os_err != OS_NO_ERR)
    {
        DBG_ERR_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_FATAL,"NVRAM - HDIReadNvram OSSemPost failure %d\n", os_err));
        retVal = NOT_OK;
    }
    DBG_MSG_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Exit  - closeNVRAM\n"));
    return retVal;
}

/****************************************************************************
 *
 *  Function Name : NvramInit
 *  Description   : This allows the driver to initialize NVRAM
 *
 *
 *  Arguments In  : None
 *
 *
 *  Modifies      : N/A
 *  Returns       : HDI_STATUS    OK if successful
 *
 ******************************************************************************/

HDI_STATUS NvramInit(void)
{
    HDI_STATUS retval = OK;
    BOOLEAN      NVramReadFlag = TRUE;

    DBG_MSG_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "NVRAM - Entering NVRAMInit\n"));

#ifndef HDI_FAKE_NVRAM
    if(-1 != nvram_fd)
    {
        DBG_WRN_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "NvramInit done already"));
        return OK;
    }
#endif  /* #ifndef HDI_FAKE_NVRAM */

    nvram_size = MAX_NVRAM_SIZE;

#if defined(HDI_FAKE_NVRAM)
    DBG_MSG_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "NvramInit - using HDI_FAKE_NVRAM!\n"));
#elif defined (HDI_FILE_NVRAM)

    DBG_MSG_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "NvramInit - using HDI_FILE_NVRAM!\n"));
    if((nvram_fd = NVRAM_OPEN(NVRAM_FILENAME, (O_RDWR))) == -1)
    {
        DBG_ERR_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_FATAL,"NVRAM - Can't open NVRAM File - creating one, errno = %d, NVRAM_FILENAME %s \n", errno, NVRAM_FILENAME));
        if((nvram_fd = NVRAM_OPEN(NVRAM_FILENAME, (O_RDWR | O_CREAT), 00777)) == -1)
        {
            DBG_ERR_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NVRAM - Can't create NVRAM File, errno = %d \n", errno));
            retval = NOT_OK;
        }
        else
        {
            if(truncate(NVRAM_FILENAME, MAX_NVRAM_SIZE) == -1)
            {
                DBG_ERR_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NVRAM - Can't truncate NVRAM File, errno = %d \n", errno));
                retval = NOT_OK;
            }
            if( NULL == nvram_cache )
            {
                /*allocate the memory for nvram_cache*/
                nvram_cache=shim_memory_alloc(nvram_size);
                if (  NULL == nvram_cache )
                {
                    DBG_MSG_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT,  "retval = %d\n", retval));
                    retval = NOT_OK;
                }
                else
                {
                    memset(nvram_cache, 0xFF, nvram_size);
                    write(nvram_fd, nvram_cache, nvram_size);
#ifdef HDI_FILE_NVRAM_SYNC_SUPPORTED
                    sync();
#endif /* HDI_FILE_NVRAM_SYNC_SUPPORTED */
                    shim_memory_free(nvram_cache);
                    nvram_cache = NULL;
                }
            }
                DBG_MSG_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "NVRAM - NVRAMInit OK\n"));


        }
    }

#else

    if((nvram_fd = NVRAM_OPEN(NVRAM_DEVICE, O_RDWR)) == -1)
    {
        DBG_ERR_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NVRAM - Can't open NVRAM Device errno = %d \n",errno));
        retval = NOT_OK;
    }

#endif

    if( NULL == nvram_sem )
    {

    /* Create a semaphore with initial value 1 so its immediately available */
    nvram_sem = OSSemCreate(1);
    }

#ifndef HDI_FAKE_NVRAM
    /* seek to end of NVRAM file to determine nvram size */
    if(retval == OK)
    {
        if((nvram_size = lseek(nvram_fd,0,SEEK_END)) == -1)
        {
            DBG_ERR_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NVRAM - Can't seek to end of NVRAM errno = %d\n",errno));
            retval = NOT_OK;
        }
    }

#endif

    if (  OK == retval  )
    {
        /* At time of writing, Core always returns OK but it might one day return an error */
        if(CORESetNumNvramBytesXt((ULONG)nvram_size) != OK)
        {
            DBG_ERR_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NVRAM - CORESetNumNvramBytes FAIL!! bytes = %d\n", (int)nvram_size));
            retval = NOT_OK;
        }
        else
        {
            if(  NULL == nvram_cache )
            {
            /*allocate the memory for nvram_cache*/
            nvram_cache=shim_memory_alloc(nvram_size);
            if (  NULL == nvram_cache )
            {
                DBG_MSG_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "retval = %d\n", retval));
                retval = NOT_OK;
            }
            else
            {
#if defined(HDI_FAKE_NVRAM)
                memset(nvram_cache, 0, nvram_size);
#else
                memset(nvram_cache, 0xFF, nvram_size);
#endif
            }
         }
         else
         {
            NVramReadFlag = FALSE;
            DBG_MSG_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "NVRAM - Aleady Readed Once\n"));
         }
            DBG_MSG_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "NVRAM - NVRAMInit OK\n"));
        }

        if ( ( OK == retval  )  && ( TRUE == NVramReadFlag ) )
        {
#ifndef HDI_FAKE_NVRAM
            /* Cache NVRAM into memory */
            if(lseek(nvram_fd,0,SEEK_SET) == -1)
            {
                DBG_ERR_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NVRAM - NvramInit lseek failure errno = %d\n",errno));
                if(nvram_cache!=NULL)
                {
                    shim_memory_free(nvram_cache);
                    DBG_MSG_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "NVRAM -  Freeing the NVRAM cache memory\n"));
                }
                retval =  NOT_OK;
            }
            else
            {
                if(NVRAM_READ(nvram_fd,nvram_cache,nvram_size) != nvram_size)
                {
                    DBG_ERR_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NVRAM - NvramInit read failure  length = %d, errno = %d\n", nvram_size, errno));
                    retval =  NOT_OK;
                }
                else
                {
                    DBG_MSG_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT,  "NVRAM - NvramInit OK\n"));
                }
            }
#endif
        }
    }
    else
    {
        DBG_ERR_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NVRAM - NvramInit Failed\n"));
    }

    DBG_MSG_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "retval = %d\n", retval));
    return retval;
}


/****************************************************************************
 *
 *  Function Name : HDIReadNvram
 *  Description   : This allows the core read access to the NVRAM
 *
 *
 *  Arguments In  : offset            Offset from the start of NVRAM
 *                  length            Number of bytes to read
 *                  nvram_data_p      Memory location to which read data
 *                                    should be copied
 *  Modifies      : N/A
 *  Returns       : HDI_STATUS        OK if successful
 *
 ******************************************************************************/
HDI_STATUS HDIReadNvram (USHORT offset, USHORT length, UBYTE *nvram_data_p)
{
    UBYTE       os_err = OS_NO_ERR;
    HDI_STATUS  retval = OK;

    /* do parameter checking here */
        DBG_MSG_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "offset = %d  length = %d\n", offset, length));
    if((offset + length > (int)nvram_size) ||
        (nvram_data_p == NULL) ||
        (length <= 0))
    {
        DBG_ERR_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NVRAM - HDIReadNvram PARAMETER_ERROR offset = %d  length = %d\n", offset, length));
        DBG_MSG_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "retval = %d\n", PARAMETER_ERROR));
        return PARAMETER_ERROR;
    }

    /* insert CDI stuff here */
    OSSemPend(nvram_sem, OS_NO_TIMEOUT, &os_err);
    if(os_err != OS_NO_ERR)
    {
        DBG_ERR_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NVRAM - HDIReadNvram OSSemPend failure %d\n",os_err));
        retval =  NOT_OK;
    }
    else
    {
        DBG_MSG_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "HDIReadNvram - using NVRAM cache !\n"));
        memcpy(nvram_data_p, &nvram_cache[offset], length);

       os_err = (UBYTE)OSSemPost(nvram_sem);
       if(os_err != OS_NO_ERR)
       {
           DBG_ERR_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NVRAM - HDIReadNvram OSSemPost failure %d\n", os_err));
           retval = NOT_OK;
       }
    }


    DBG_MSG_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "retval = %d\n", retval));
    return retval;
}

/****************************************************************************
 *
 *  Function Name : HDIReadNvramXt
 *  Description   : This allows the core read access to the NVRAM of size up to 4Gbytes
 *
 *
 *  Arguments In  : offset            Offset from the start of NVRAM
 *                  length            Number of bytes to read
 *                  nvram_data_p      Memory location to which read data
 *                                    should be copied
 *  Modifies      : N/A
 *  Returns       : HDI_STATUS        OK if successful
 *
 ******************************************************************************/
HDI_STATUS HDIReadNvramXt (ULONG offset, ULONG length, UBYTE *nvram_data_p)
{
    UBYTE       os_err = OS_NO_ERR;
    HDI_STATUS  retval = OK;

    /* do parameter checking here */
        DBG_MSG_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "offset = %lu  length = %lu\n", offset, length));
    if(((offset + length) > (ULONG)nvram_size) ||
        (nvram_data_p == NULL) ||
        (0 == length))
    {
        DBG_ERR_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NVRAM - HDIReadNvramXt PARAMETER_ERROR offset = %lu  length = %lu\n", offset, length));
        DBG_MSG_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "retval = %d\n", PARAMETER_ERROR));
        return PARAMETER_ERROR;
    }

    /* insert CDI stuff here */
    OSSemPend(nvram_sem, OS_NO_TIMEOUT, &os_err);
    if(os_err != OS_NO_ERR)
    {
        DBG_ERR_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NVRAM - HDIReadNvramXt OSSemPend failure %d\n",os_err));
        retval =  NOT_OK;
    }
    else
    {

        if (nvram_cache == NULL)
        {
            DBG_ERR_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "nvram_cache is NULL"));
            retval = NOT_OK;
        }
        else
        {
            DBG_MSG_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "HDIReadNvramXt - using NVRAM cache !\n"));
            memcpy(nvram_data_p, &nvram_cache[offset], length);
        }
        os_err = (UBYTE)OSSemPost(nvram_sem);
        if(os_err != OS_NO_ERR)
        {
           DBG_ERR_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NVRAM - HDIReadNvramXt OSSemPost failure %d\n", os_err));
           retval = NOT_OK;
        }
    }

    DBG_MSG_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "retval = %d\n", retval));
    return retval;
}

/****************************************************************************
 *
 *  Function Name : HDIWriteNvram
 *  Description   : This allows the core write access to the NVRAM
 *
 *
 *  Arguments In  : offset            Offset from the start of NVRAM
 *                  length            Number of bytes to write
 *                  nvram_data_p      Memory location from which data
 *                                    should be copied
 *  Modifies      : N/A
 *  Returns       : HDI_STATUS        OK if successful
 *
 ******************************************************************************/
HDI_STATUS HDIWriteNvram (USHORT offset, USHORT length, UBYTE *nvram_data_p)
{
    UBYTE       os_err = OS_NO_ERR;
    HDI_STATUS  retval = OK;

        DBG_MSG_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "NVRAM - Entering HDIWriteNvram offset = %d, length = %d\n", offset,length));

    /* do parameter checking here */
    if((offset + length > (int)nvram_size) ||
        (nvram_data_p == NULL) ||
        (length <= 0))
    {
        DBG_ERR_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NVRAM - HDIWriteNvram PARAMETER_ERROR offset = %d, length = %d\n", offset,length));
        return PARAMETER_ERROR;
    }

    /* insert CDI stuff here */
    OSSemPend(nvram_sem, OS_NO_TIMEOUT, &os_err);
    if(os_err != OS_NO_ERR)
    {
        DBG_ERR_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NVRAM - HDIWriteNvram OSSemPend failure %d\n", os_err));
        retval =  NOT_OK;
    }
    else
    {

        if (nvram_cache == NULL)
        {
            DBG_ERR_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "nvram_cache is NULL"));
            retval = NOT_OK;
        }
        else
        {
#ifndef HDI_FAKE_NVRAM
            /* Syncing with the NVRAM device/file */
            if(lseek(nvram_fd,offset,SEEK_SET) == -1)
            {
                DBG_ERR_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NVRAM - HDIWriteNvram lseek failure errno = %d\n",errno));
                retval = NOT_OK;
            }
            else
            {
                if(write(nvram_fd,nvram_data_p,length) != length)
                {
                    DBG_ERR_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NVRAM - HDIWriteNvram write failure errno = %d\n",errno));
                    retval = NOT_OK;
                }
                else
                {
                    DBG_MSG_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "NVRAM - HDIWriteNvram OK\n"));
#ifndef STBS
#ifdef HDI_FILE_NVRAM
#ifdef HDI_FILE_NVRAM_SYNC_SUPPORTED
                    /*Sync is called to flush the data to the disk*/
                    sync();
                    DBG_MSG_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "NVRAM - HDIWriteNvram sync done\n"));
#endif/*HDI_FILE_NVRAM_SYNC_SUPPORTED*/
#endif/*HDI_FILE_NVRAM*/
#endif/*STBS*/
                }
            }
#endif
        }
        if(retval == OK)
        {
            DBG_MSG_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "HDIWriteNvram - using NVRAM cache!\n"));
            memcpy(&nvram_cache[offset], nvram_data_p, length);
        }

       os_err = (UBYTE)OSSemPost(nvram_sem);
       if(os_err != OS_NO_ERR)
       {
           DBG_ERR_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_FATAL,"NVRAM - HDIWriteNvram OSSemPost failure %d\n",os_err));
           retval = NOT_OK;
       }
    }


    DBG_MSG_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "retval = %d\n", retval));
    return retval;
}


/****************************************************************************
 *
 *  Function Name : HDIWriteNvramXt
 *  Description   : This allows the core write access to the NVRAM
 *
 *
 *  Arguments In  : offset            Offset from the start of NVRAM
 *                  length            Number of bytes to write
 *                  nvram_data_p      Memory location from which data
 *                                    should be copied
 *  Modifies      : N/A
 *  Returns       : HDI_STATUS        OK if successful
 *
 ******************************************************************************/
HDI_STATUS HDIWriteNvramXt (ULONG offset, ULONG length, UBYTE *nvram_data_p)
{
    UBYTE       os_err = OS_NO_ERR;
    HDI_STATUS  retval = OK;

        DBG_MSG_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "NVRAM - Entering HDIWriteNvramXt offset = %lu, length = %lu\n", offset,length));

    /* do parameter checking here */
    if(((offset + length) > (ULONG)nvram_size) ||
        (nvram_data_p == NULL) ||
        (0 == length))
    {
        DBG_ERR_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NVRAM - HDIWriteNvramXt PARAMETER_ERROR offset = %lu, length = %lu\n",
                            offset,length));
        return PARAMETER_ERROR;
    }

    /* insert CDI stuff here */
    OSSemPend(nvram_sem, OS_NO_TIMEOUT, &os_err);
    if(os_err != OS_NO_ERR)
    {
        DBG_ERR_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NVRAM - HDIWriteNvramXt OSSemPend failure %d\n", os_err));
        retval =  NOT_OK;
    }
    else
    {
        if (nvram_cache == NULL)
        {
            DBG_ERR_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "nvram_cache is NULL"));
            retval = NOT_OK;
        }
        else
        {
#ifndef HDI_FAKE_NVRAM
            /* Syncing with the NVRAM device/file */
            if(lseek(nvram_fd,offset,SEEK_SET) == -1)
            {
                DBG_ERR_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_FATAL,"NVRAM - HDIWriteNvramXt lseek failure errno = %d\n",errno));
                retval = NOT_OK;
            }
            else
            {
                if(write(nvram_fd,nvram_data_p,length) != length)
                {
                    DBG_ERR_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_FATAL,"NVRAM - HDIWriteNvramXt write failure errno = %d\n",errno));
                    retval = NOT_OK;
                }
                else
                {
                    DBG_MSG_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "NVRAM - HDIWriteNvramXt OK\n"));
#ifndef STBS
#ifdef HDI_FILE_NVRAM
#ifdef HDI_FILE_NVRAM_SYNC_SUPPORTED
                    /*Sync is called to flush the data to the disk*/
                    sync();
                    DBG_MSG_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "NVRAM - HDIWriteNvramXt sync done\n"));
#endif/*HDI_FILE_NVRAM_SYNC_SUPPORTED*/
#endif/*HDI_FILE_NVRAM*/
#endif/*STBS*/
                }
            }
#endif
        }
        if(retval == OK)
        {
            DBG_MSG_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "HDIWriteNvramXt - using NVRAM cache!\n"));
            memcpy(&nvram_cache[offset], nvram_data_p, length);
        }

       os_err = (UBYTE)OSSemPost(nvram_sem);
       if(os_err != OS_NO_ERR)
       {
           DBG_ERR_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NVRAM - HDIWriteNvramXt OSSemPost failure %d\n",os_err));
           retval = NOT_OK;
       }
    }

    DBG_MSG_NVRAM((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "retval = %d\n", retval));
    return retval;
}


