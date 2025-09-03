/*****************************************************************************
*  Copyright (c) 2008  : Cisco Systems India Pvt Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems India Pvt Ltd without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MOR
*  Task/Module Name    :  HDI to CDI Conversion Layer
*  File Name           :  hdishim_bslcomm.c
*  Author               : Sudhir Sriram
*  Originated          :  04/05/2017
*
*  Description         :  BSLCOMM device access
*******************************************************************************/

#include <stdio.h> 
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <string.h> /*memcpy*/
#include <stdbool.h>

#include "type.h"
#include "hditype.h"
#include "ucos.h"
#include"drvinit.h"
#include "bslcomm.h"

#include "hdishim_bslcomm.h"
#include "shim_init.h"
#include "shim_debug.h"

#define BSLCOMM_OPEN open
#define BSLCOMM_IOCTL ioctl

/****************************************************************************
*************************** Local Functions ********************************
****************************************************************************/
HDI_STATUS BslcommInit(void);
HDI_STATUS BslcommTerm(void);

/****************************************************************************
*************************** Static Functions ********************************
****************************************************************************/
static HDI_STATUS getBSLTableInfoIndex(BSLCOMM_TABLE_TYPE table_type, int *index);

static int                  f_bslcomm_fd = -1; /* BSLCOMM file descriptor */
static BSLCOMMTableInfo     *f_bsl_tableInfo = NULL;
static int                  f_bsl_number_of_tables =-1;

/****************************************************************************
 *
 *  Function Name : HDISHIM_BlscommTableRead
 *  Description   : Read of bslcomm device table
 *
 *  Arguments In  : 
 *                  1. table_type   - table to be read
 *                  2. *buffer      - buffer to read the data
 *                  3. size         - size of the buffer
 *  Modifies      : N/A
 *  Returns       : HDI_STATUS        OK if successful
 *
 ******************************************************************************/
HDI_STATUS HDISHIM_BslcommTableRead(BSLCOMM_TABLE_TYPE table_type, UBYTE *buffer, ULONG size)
{
    HDI_STATUS      status = OK;
    BSLCOMMTransfer transfer = {0};
    int             ret = -1, index = 0;

    if((-1 == f_bslcomm_fd) || (NULL == buffer) || (0 == size))
    {
        SYS_DBG(ALL_FEATURES,SYS_ERR,"HDISHIM_BslcommTableRead PARAMETER_ERROR table_type: %d buffer: 0x%x size: %d f_bslcomm_fd: %d ",
                                                table_type, buffer, size, f_bslcomm_fd);
        SYS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "retval = %d\n", PARAMETER_ERROR);
        return PARAMETER_ERROR;
    }

    if(OK == getBSLTableInfoIndex(table_type, &index))
    {
        transfer.index  = index;
        transfer.size   = size;
        transfer.buffer = (void *)buffer;

        ret = BSLCOMM_IOCTL (f_bslcomm_fd, BSLCOMM_READ_TABLE, &transfer);
        if(-1 == ret)
        {
            SYS_DBG(ALL_FEATURES,SYS_ERR,"READ_TABLE is failed with errno %d ", errno);
            status = NOT_OK;
        }
    }
    else
    {
        SYS_DBG(ALL_FEATURES,SYS_ERR,"BSLCOMM is not having this table type %d ", table_type);
        status = NOT_OK;
    }
    return status;
}

/****************************************************************************
 *
 *  Function Name : HDISHIM_BlscommTableWrite
 *  Description   : Write of bslcomm device table
 *
 *  Arguments In  : 
 *                  1. table_type   - table to be written
 *                  2. *buffer      - buffer which has data to be written
 *                  3. size         - size of the buffer
 *  Modifies      : N/A
 *  Returns       : HDI_STATUS        OK if successful
 *
 ******************************************************************************/
HDI_STATUS HDISHIM_BslcommTableWrite(BSLCOMM_TABLE_TYPE table_type, UBYTE *buffer, ULONG size)
{
    HDI_STATUS      status = OK;
    BSLCOMMTransfer transfer = {0};
    int             index = 0, ret = -1;

    if((-1 == f_bslcomm_fd) || (NULL == buffer) || (0 == size))
    {
        SYS_DBG(ALL_FEATURES,SYS_ERR,"HDISHIM_BslcommTableWrite PARAMETER_ERROR table_type: %d buffer: 0x%x size: %d f_bslcomm_fd: %d ",
                                                table_type, buffer, size, f_bslcomm_fd);
        SYS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "retval = %d\n", PARAMETER_ERROR);
        return PARAMETER_ERROR;
    }

    if(OK == getBSLTableInfoIndex(table_type, &index))
    {
        transfer.index  = index;
        transfer.size   = size;
        transfer.buffer = (void *)buffer;

        ret = BSLCOMM_IOCTL (f_bslcomm_fd,BSLCOMM_WRITE_TABLE, &transfer);
        if(-1 == ret)
        {
            SYS_DBG(ALL_FEATURES,SYS_ERR,"WRITE_TABLE is failed with errno %d ", errno);
            status = NOT_OK;
        }
    }
    else
    {
        SYS_DBG(ALL_FEATURES,SYS_ERR,"BSLCOMM is not having this table type %d ", table_type);
        status = NOT_OK;
    }
    return status;
}

/****************************************************************************
 *
 *  Function Name : HDISHIM_BlscommReset
 *  Description   : Revert BSLCOMM device information to default values
 *
 *  Arguments In  : None
 *  Modifies      : N/A
 *  Returns       : HDI_STATUS        OK if successful
 *
 ******************************************************************************/
HDI_STATUS HDISHIM_BslcommReset(void)
{
    HDI_STATUS      status = NOT_OK;

    if((-1 != f_bslcomm_fd) && (0 == BSLCOMM_IOCTL (f_bslcomm_fd, BSLCOMM_REVERT_DEFAULT)))
    {
        status = OK;
    }
    else
    {
        SYS_DBG(ALL_FEATURES,SYS_ERR,"HDISHIM_BslcommReset is failed with errno %d ", errno);
    }
    return status;
}

/****************************************************************************
*************************** Local Functions ********************************
****************************************************************************/

/****************************************************************************
 *
 *  Function Name : BlscommInit
 *  Description   : Initialization of bslcomm device module
 *                  1. open bslcomm device
 *                  2. read tables supported from capability of bslcomm device
 *
 *  Arguments In  : None
 *                                    should be copied
 *  Modifies      : N/A
 *  Returns       : HDI_STATUS        OK if successful
 *
 ******************************************************************************/
HDI_STATUS BslcommInit(void)
{
    HDI_STATUS          status = OK;
    BSLCOMMCapsEx       caps_ex = {0};
    BSLCOMMCapsV0       caps = {0};
    int                 ret = -1, i = 0;

    if (-1 == f_bslcomm_fd)   /* Open the device only if it is not opened */
    {
        f_bslcomm_fd = BSLCOMM_OPEN(BSLCOMM_FILENAME, O_RDWR);
        if (-1 == f_bslcomm_fd)
        {
            SYS_DBG(ALL_FEATURES,SYS_ERR,"Error: opening of %s is failed errno = %d ", BSLCOMM_FILENAME, errno); 
            status = NOT_OK;
        }
         else
        {
            caps_ex.version        = BSLCOMM_CAP_V0;
            caps_ex.capability     = &caps;
            caps_ex.capabilitySize = sizeof(caps);

            ret = BSLCOMM_IOCTL (f_bslcomm_fd, BSLCOMM_GET_CAPS_EX, &caps_ex);
            if(-1 == ret)
            {
                SYS_DBG(ALL_FEATURES,SYS_ERR,"BSLCOMM_GET_CAPS_EX of %s is failed errno = %d ", BSLCOMM_FILENAME, errno);
                status = NOT_OK;
            }
            else
            {
                f_bsl_number_of_tables = caps.numTables;
                f_bsl_tableInfo = malloc(f_bsl_number_of_tables * sizeof(BSLCOMMTableInfo));
                if(NULL != f_bsl_tableInfo)
                {
                    for (i = 0; i < f_bsl_number_of_tables; i++)
                    {
                        f_bsl_tableInfo[i].index = i;
                        ret = BSLCOMM_IOCTL (f_bslcomm_fd, BSLCOMM_GET_TABLE_INFO,&(f_bsl_tableInfo[i]));
                        if(-1 == ret)
                        {
                            SYS_DBG(ALL_FEATURES,SYS_ERR,"BSLCOMM_GET_TABLE_INFO for BSLCOMM table index %d failed. errno = %d ", f_bsl_tableInfo[i].index, errno);
                            status = NOT_OK;
                            break;
                        }
                    }
                }
                else
                {
                    SYS_DBG(ALL_FEATURES,SYS_ERR,"malloc failed ");
                    status = NOT_OK;
                }
            }
        }

        if(NOT_OK == status)
        {
            BslcommTerm();  /* Term the device as there is failure in ioctl or malloc */
        }
        else
        {
            CORESetBSLCOMTableInfo(f_bsl_tableInfo, f_bsl_number_of_tables);
        }
    }
    else
    {
        SYS_DBG(ALL_FEATURES,SYS_MSG,"BSLCOMM device is already opened fd = %d ", f_bslcomm_fd);
    }

    return status;
}

/****************************************************************************
 *
 *  Function Name : BlscommTerm
 *  Description   : Termination of bslcomm device module
 *                  1. close bslcomm device
 *
 *  Arguments In  : None
 *  Modifies      : N/A
 *  Returns       : HDI_STATUS        OK if successful
 *
 ******************************************************************************/
HDI_STATUS BslcommTerm(void)
{
    if (f_bslcomm_fd != -1)
    {
        close(f_bslcomm_fd);
        f_bslcomm_fd = -1;
        if(NULL != f_bsl_tableInfo)
        {
            free(f_bsl_tableInfo);
            f_bsl_tableInfo=NULL;
        }
        f_bsl_number_of_tables =-1;
    }
    return OK;
}

/****************************************************************************
*************************** Static Functions ********************************
****************************************************************************/
static HDI_STATUS getBSLTableInfoIndex(BSLCOMM_TABLE_TYPE table_type, int *index)
{
    HDI_STATUS      status = NOT_OK;
    uint32_t        i = 0U;

    for (i = 0; i < f_bsl_number_of_tables; i++)
    {
        /* Check that we can get at table-4/table-7 */
        if (f_bsl_tableInfo[i].typeId == table_type)
        {
            /* We've got our table */
            *index = f_bsl_tableInfo[i].index;
            status = OK;
            break;
        }
    }

    if (i == f_bsl_number_of_tables)
    {
        SYS_DBG(ALL_FEATURES,SYS_ERR,"BSL device doesn't support the table type %d  requested ", table_type);
    }

    return status;
}

