/******************************************************************************
*  Copyright (c) 2005 - 2006  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*******************************************************************************
*
*  Project Name        :  Sky Mexico
*  Task/Module Name    :  FTM
*  File Name           :  ftm_uc.c
*  Author              :  Franklin Suvi Jesudhas
*  Originated          :
*
*  Description         :  Interface between FTM app task and FDI (FTM Driver Interface)
*                      :  Functions for sending FTC (FTM Communication Protocol) commands
*                      :  and uC local commands to the uC
*                      :
*
*******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  $Revision:   1.0  $$Author:   fjesudha  $$Date:   May 20 2014 10:50:00  $
*
******************************************************************************/

#include <string.h>
#include "type.h"
#include "apitype.h"
#include "ucos.h"
#include "apiftm.h"
#include "ftmevent.h"
#include "ftm.h"
#include "ftm_int.h"

/******************************************************************************
                              Global Variables
******************************************************************************/

/* File handle returned when uc driver interface opened */
int g_ftm_fdi_fhandle = 0;

/******************************************************************************
                              Local Variables
******************************************************************************/

/* last option data received */
static USHORT f_option_data = 0u;


/******************************************************************************
                              Function Defintions
******************************************************************************/


/******************************************************************************
 *  Function Name : ftm_uc_Initialise
 *  Description   : Initialise driver interface
 *
 *  Arguments In  : ftm_queue   Pointer to the ftm task queue
 *
 *  Returns       : None
 *****************************************************************************/
void ftm_uc_Initialise(OS_EVENT * p_ftm_queue)
{
    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ftm_uc_Initialise():",
        " -->"));
    g_ftm_fdi_fhandle = fdi_open("", 0, p_ftm_queue);
    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ftm_uc_Initialise():",
        " <--"));
}

/******************************************************************************
 *  Function Name : ftm_uc_SendNetworkMessage
 *  Description   : Send a network message (one destined for the FTM) to the
 *                : driver
 *
 *  Arguments In  : p_message   The message to send
 *                  msg_len     The message length
 *
 *  Returns       : FTM_STATUS
 *                  FTM_STATUS_HDI_ERROR
 *                  FTM_STATUS_BAD_PARAMETER
 *****************************************************************************/
FTM_STATUS ftm_uc_SendNetworkMessage(UBYTE *p_message, UBYTE msg_len)
{
    FTM_STATUS err = FTM_STATUS_BAD_PARAMETER;
    LONG nbytes = 0;
    UBYTE uc_network_msg[FTM_UC_NETWORK_PACKET_LEN];

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "ftm_uc_SendNetworkMessage():", " -->"));

    if (msg_len <= FCP_PACKET_LEN)
    {
        uc_network_msg[0] = msg_len & ~FUP_UC_LOCAL_CMD_BIT;
        (void)memcpy(&uc_network_msg[1], p_message, msg_len);

        nbytes = fdi_write(g_ftm_fdi_fhandle, (void *)uc_network_msg, msg_len + 1);

        err = (nbytes == -1) ? FTM_STATUS_HDI_ERROR : FTM_STATUS_OK;
    }

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "ftm_uc_SendNetworkMessage():", " <--"));

    return err;
}

/******************************************************************************
 *  Function Name : ftm_uc_GetOptions
 *  Description   :
 *                :
 *
 *  Arguments In  : None
 *
 *  Returns       : FTM_STATUS_OK
 *                  FTM_STATUS_HDI_ERROR
 *****************************************************************************/
FTM_STATUS ftm_uc_GetOptions(void)
{
    FTM_STATUS err = FTM_STATUS_HDI_ERROR;
    LONG nbytes = 0;
    UBYTE uc_local_msg[FTM_UC_NETWORK_PACKET_LEN];

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_uc_GetOptions():",
        " -->"));

    uc_local_msg[0] = FUP_UC_LOCAL_CMD_BIT | FTM_UC_GETOPTIONS_LEN;
    uc_local_msg[1] = FUP_CMD_GET_OPTIONS;

    nbytes = fdi_write(g_ftm_fdi_fhandle, (void *)uc_local_msg, FTM_UC_GETOPTIONS_LEN + 1);

    err = (nbytes == -1) ? FTM_STATUS_HDI_ERROR : FTM_STATUS_OK;

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_uc_GetOptions():",
        " <--"));

    /* wait for options sent back */
    return err;
}

/******************************************************************************
 *  Function Name : ftm_uc_SetOptions
 *  Description   :
 *                :
 *
 *  Arguments In  : options
 *
 *  Returns       : FTM_STATUS_OK
 *                  FTM_STATUS_HDI_ERROR
 *****************************************************************************/
FTM_STATUS ftm_uc_SetOptions(USHORT options)
{
    FTM_STATUS err = FTM_STATUS_HDI_ERROR;
    LONG nbytes = 0;
    UBYTE uc_local_msg[FTM_UC_NETWORK_PACKET_LEN];

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_uc_SetOptions():",
        " -->"));

    uc_local_msg[0] = FUP_UC_LOCAL_CMD_BIT | FTM_UC_SETOPTIONS_LEN;
    uc_local_msg[1] = FUP_CMD_SET_OPTIONS;

    uc_local_msg[2] = (UBYTE)(options >> 8);
    uc_local_msg[3] = (UBYTE)options;

    nbytes = fdi_write(g_ftm_fdi_fhandle, (void *)uc_local_msg, FTM_UC_SETOPTIONS_LEN + 1);

    err = (nbytes == -1) ? FTM_STATUS_HDI_ERROR : FTM_STATUS_OK;

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_uc_SetOptions():",
        " <--"));

    return err;
}

/******************************************************************************
 *  Function Name : ftm_uc_GetOptionsFromPayload
 *  Description   :
 *                :
 *
 *  Arguments In  : p_packet
 *                  payload_size
 *
 *  Returns       : Option bits
 *****************************************************************************/
USHORT ftm_uc_GetOptionsFromPayload(UBYTE *p_packet)
{

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "ftm_uc_GetOptionsFromPayload():", " -->"));

    f_option_data = ((p_packet[1] << 8) | p_packet[2]);

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "ftm_uc_GetOptionsFromPayload():", " <--"));

    return f_option_data;
}

/******************************************************************************
 *  Function Name : ftm_uc_FTMHardReset
 *  Description   :
 *                :
 *
 *  Arguments In  : None
 *
 *  Returns       : FTM_STATUS_OK
 *                  FTM_STATUS_HDI_ERROR
 *****************************************************************************/
FTM_STATUS ftm_uc_FTMHardReset(void)
{
    FTM_STATUS err = FTM_STATUS_HDI_ERROR;
    LONG nbytes = 0;
    UBYTE uc_local_msg[FTM_UC_NETWORK_PACKET_LEN];

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_uc_FTMHardReset():",
        " -->"));

    uc_local_msg[0] = FUP_UC_LOCAL_CMD_BIT | FTM_UC_HARDRESET_LEN;
    uc_local_msg[1] = FUP_CMD_FTM_HARD_RESET;

    nbytes = fdi_write(g_ftm_fdi_fhandle, (void *)uc_local_msg, FTM_UC_HARDRESET_LEN + 1);

    err = (nbytes == -1) ? FTM_STATUS_HDI_ERROR : FTM_STATUS_OK;

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_uc_FTMHardReset():",
        " <--"));

    return err;
}

/******************************************************************************
 *  Function Name : ftm_uc_GetLastKnownDetectionStatus
 *  Description   :  returns the last known SWM detection status
 *                :
 *
 *  Arguments In  : None
 *
 *  Returns       : TRUE    SWM detected
 *                       FALSE  SWM not detected
 *****************************************************************************/
BOOLEAN ftm_uc_GetLastKnownSWMDetectionStatus(void)
{
    return (BOOLEAN)(f_option_data & FTM_OPTIONS_NETWORK_ACTIVITY_BIT);
}

