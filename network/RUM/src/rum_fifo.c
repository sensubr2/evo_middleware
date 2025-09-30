/*****************************************************************************
*  Copyright (c) 2011       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             : Evolution
*  Task/Module Name     : Remote Ui Manager
*  File Name                : rum_fifo.c
*  Author                       : Sujit P
*  Originated               : 16/09/2011
*
*  Description              : Wrapper writing to fifo. RUM only expects to write to fifo.
*
*
******************************************************************************/

#include "rum_fifo.h"
#include "rum_config.h"
#include <unistd.h>
#include <fcntl.h>


/*--------------------------------------------
             RUM_FIFO_GetName
--------------------------------------------*/
/*!
    \brief
         gets fifo name which is to be used for writing the key inputs.


    \param[out] fifoName
    \return RUM_FIFO_STATUS_OK / RUM_FIFO_STATUS_NOT_OK
*/
RUM_STATUS RUM_FIFO_GetName(char **fifoName)
{
    SYSTEM_STATUS ret_status = RUM_FIFO_STATUS_OK;
    RUM_DIAG_LOG_FN_ENTRY(("RUM_FIFO_GetName"));
    /*Why do I have this next statement ? Because PC lint gives warning if fifoName is not on RHS atleast once!!!*/
    fifoName = fifoName;

    if (RUM_ConfigGetValue(RUM_CONFIG_TYPE_FIFO_FILE_NAME,(void **)fifoName) != RUM_CONFIG_STATUS_OK)
    {
        RUM_DIAG_LOG_ERROR(("Unable to get config value RUM_CONFIG_TYPE_FIFO_FILE_NAME"));
        ret_status = RUM_FIFO_STATUS_NOT_OK;
    }
    else
    {
        RUM_DIAG_LOG_INFO(("FIFO Name is %s",*fifoName));
    }

    RUM_DIAG_LOG_FN_EXIT((ret_status));
    return ret_status;
}


/*--------------------------------------------
             RUM_FIFO_Open
--------------------------------------------*/
/*!
    \brief
         Opens the fifo which is to be used for writing the key inputs
         received from VNC

    \param[in] fifoName
    \param[out] fd of the opened fifo
    \return RUM_FIFO_STATUS_OK / RUM_FIFO_STATUS_NOT_OK
*/

RUM_STATUS RUM_FIFO_Open(char * fifoName, int32_t * fifo_WriteFD)
{
    RUM_STATUS ret_status = RUM_FIFO_STATUS_OK;
    RUM_DIAG_LOG_FN_ENTRY(("RUM_FIFO_Open"));
    if ((fifoName != NULL) && (fifo_WriteFD != NULL))
    {
        *fifo_WriteFD = open(fifoName,(int)((unsigned int)O_WRONLY | (unsigned int)O_NONBLOCK));
        if (-1 == *fifo_WriteFD)
        {
            *fifo_WriteFD = 0;
            ret_status = RUM_FIFO_STATUS_NOT_OK;
            RUM_DIAG_LOG_ERROR(("Error in openoing fifo %s",fifoName));
        }
    }
    else
    {
        ret_status = RUM_FIFO_STATUS_NOT_OK;
        RUM_DIAG_LOG_ERROR(("Invalid parameters"));
    }
    RUM_DIAG_LOG_FN_EXIT((ret_status));
    return ret_status;
}

/*--------------------------------------------
             RUM_FIFO_Close
--------------------------------------------*/
/*!
    \brief
         closes the fifo


    \param[in] fd of the fifo
    \return RUM_FIFO_STATUS_OK / RUM_FIFO_STATUS_NOT_OK
*/
RUM_STATUS RUM_FIFO_Close(int32_t fifo_WriteFD )
{
    RUM_STATUS ret_status = RUM_FIFO_STATUS_OK;
    RUM_DIAG_LOG_FN_ENTRY(("RUM_FIFO_Close"));
    if (fifo_WriteFD > 0)
    {
        if (0 != close((int)fifo_WriteFD))
        {
            ret_status = RUM_FIFO_STATUS_NOT_OK;
            RUM_DIAG_LOG_ERROR(("Error in closing  fifo fd %d",fifo_WriteFD));
        }
    }
    else
    {
        ret_status = RUM_FIFO_STATUS_NOT_OK;
        RUM_DIAG_LOG_ERROR(("Invalid parameter"));
    }
    RUM_DIAG_LOG_FN_EXIT((ret_status));
    return ret_status;
}

/*--------------------------------------------
             RUM_FIFO_Write
--------------------------------------------*/
/*!
    \brief
         writes to the fifo. Key received from VNC is written to the fifo, and SHIM polls on this fifo


    \param[in] fd of the fifo
    \param[in] wr_buffer data to be written
    \param[in] write_sz size of dat to be written
    \return RUM_FIFO_STATUS_OK / RUM_FIFO_STATUS_NOT_OK
*/

RUM_STATUS RUM_FIFO_Write(int32_t fifo_WriteFD , char * wr_buffer, uint32_t write_sz)
{
    RUM_STATUS ret_status = RUM_FIFO_STATUS_OK;
    RUM_DIAG_LOG_FN_ENTRY(("RUM_FIFO_Write"));
    if ((fifo_WriteFD > 0) && (wr_buffer != NULL) && (write_sz > 0))
    {
        if((uint32_t)write((int)fifo_WriteFD, wr_buffer, (size_t)write_sz) != write_sz)
        {
            ret_status = RUM_FIFO_STATUS_NOT_OK;
            RUM_DIAG_LOG_ERROR(("Error writing to fifo fd %d",fifo_WriteFD));
        }
        else
        {
            ret_status = RUM_FIFO_STATUS_OK;
            RUM_DIAG_LOG_INFO(("Success writing to fifo %d",fifo_WriteFD));
        }
    }
    else
    {
        ret_status = RUM_FIFO_STATUS_NOT_OK;
        RUM_DIAG_LOG_INFO(("Invalid parameters"));
    }
    RUM_DIAG_LOG_FN_EXIT((ret_status));
    return ret_status;
}
