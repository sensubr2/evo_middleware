/****************************************************************************
*  Copyright (c) 2005  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*****************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  Frequency Translation Module (FTM)
*  File Name           :  ftm_sim.c
*  Author              :  Daniel Celano
*  Originated          :  27/01/2006
*
*  Description         :  FTM simulator
*                      :
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.6  $$Author:   parfitts  $$Date:   Mar 13 2007 13:15:30  $
*
*****************************************************************************/
#include <string.h>
#include "type.h"
#include "hditype.h"
#include "apitype.h"
#include "ucos.h"
#include "apirtc.h"
#include "rtc.h"
#include "coretask.h"
#include "apiftm.h"
#include "ftmevent.h"
#include "ftm.h"
#include "ftm_int.h"
#include "ftm_sim.h"


/******************************************
 *
 * Constants/Macros
 *
 ******************************************/

/*
    Normal command delay in milliseconds.
*/
#define FTM_SIM_FTM_RSP_TIME_IN_MILLISEC    (100)
#define FTM_SIM_UC_RSP_TIME_IN_MILLISEC     (50)

/*
    Normal command delay in ticks.
*/
#define FTM_SIM_FTM_RSP_TIME_IN_TICKS       \
        (FTM_SIM_FTM_RSP_TIME_IN_MILLISEC * TIMER_TICKS_PER_SEC / 1000)
#define FTM_SIM_UC_RSP_TIME_IN_TICKS       \
        (FTM_SIM_UC_RSP_TIME_IN_MILLISEC * TIMER_TICKS_PER_SEC / 1000)

#define FTM_FDI_BUFFER_INDEX_UNDEFINED (0xFFFFFFFFUL)

/******************************************
 *
 * Global Variables
 *
 ******************************************/


/******************************************
 *
 * Local Variables
 *
 ******************************************/

/*
    FTM fdi data.
*/
extern FTM_HDI_DATA_T g_ftm_fdi_data;

/*
    This stores all the simulator data.
*/
static FTM_SIM_DATA_T f_ftm_sim_state;

/******************************************
 *
 * Local functions
 *
 ******************************************/

static LONG ftm_handle_message_remote( LONG size, UBYTE * buffer );
static LONG ftm_handle_message_local( LONG size, UBYTE * buffer );
static LONG ftm_sim_handlegoodrsp( void );
static LONG ftm_sim_handlebadrsp( FTM_ERROR_T error, UBYTE errordata );
static LONG ftm_sim_create_rsp( UBYTE * uc_ibuffer, UBYTE * uc_obuffer, UBYTE * size );
static LONG ftm_sim_check_format( LONG size, UBYTE * buffer );
static LONG ftm_sim_find_crc( LONG size, UBYTE * buffer, UBYTE * pCRC );
static HDI_STATUS Set_COREFTMResponse( UBYTE response_len, UBYTE * response_p );
static LONG ftm_SimResponse( void );
static UBYTE f_ftm_sim_command_pending(void);
static LONG ftm_sim_inject_error( FTM_ERROR_T error, UBYTE * buffer, UBYTE * size, UBYTE errordata );

void ftm_SimSetFtmDetected (BOOLEAN detected)
{
    f_ftm_sim_state.ftm_detected = detected;
}

/***************************************************************************
 *Function Name  : ftm_SimStart
 *Description    : This function sets the repeat cycle for errors (0=never repeat)
 *
 *Parameters:    : repeat - 0 once, else the error is fired every repeat messages.
 *
 *Returns:       : 0
 *
 ***************************************************************************/
LONG ftm_SimSetRepeat( UBYTE repeat )
{
    f_ftm_sim_state.repeat = repeat;
    f_ftm_sim_state.count = repeat;
    return 0;
}


/***************************************************************************
 *Function Name  : ftm_SimSetError
 *Description    : This function causes the sim to generate an error on
 *                 the next message.
 *
 *Parameters:    : errortype - type of error to generate
 *                 errordata - error data to be used for the next error.
 *
 *Returns:       : 0
 *
 ***************************************************************************/
LONG ftm_SimSetError( UBYTE errortype, UBYTE errordata )
{
    f_ftm_sim_state.error = (FTM_ERROR_T)errortype;
    f_ftm_sim_state.errordata = errordata;

//    FTM_LOG((MW_LOG_NOTICE, __FILE__,__LINE__,  "ftm_SimSetError(): Error set to %02x %02x",
//                           errortype,
//                           errordata));

    return 0;
}

/***************************************************************************
 *Function Name  : ftm_SimStart
 *Description    : This initilises the FTM simulator.
 *
 *Parameters:    : none.
 *
 *
 *Returns:       : 0
 *
 ***************************************************************************/
LONG ftm_SimStart( void )
{
    f_ftm_sim_state.state = FTM_SIM_INACTIVE;
    f_ftm_sim_state.error = FTM_SIM_RMT_ERR_NONE;
    f_ftm_sim_state.delay = FTM_SIM_FTM_RSP_TIME_IN_TICKS;
    f_ftm_sim_state.magiccount = 0;
    f_ftm_sim_state.options = 0;
    f_ftm_sim_state.rxoptions = 0;
    f_ftm_sim_state.locked = 0;
    f_ftm_sim_state.repeat = 0;
    f_ftm_sim_state.count = 0;
    f_ftm_sim_state.f_ftm_sim_timer_id = INVALID_TIMER_ID;
    f_ftm_sim_state.ftm_detected = TRUE;

    return 0;
}

/***************************************************************************
 *Function Name  : HDISHIM_SendFTMCommandXt
 *Description    : This version of the send command, sets a timer to
 *                 response to the request.
 *
 *Parameters:    : response_len - request lenght
 *                 response_p - request data.
 *
 *Returns:       : 0 - OK
 *               : non 0 - error has occurred
 *
 ***************************************************************************/

HDI_STATUS HDISHIM_SendFTMCommandXt( USHORT response_len, UBYTE * response_p )
{
    LONG status;
    HDI_STATUS rc = OK;

    /* whether the previous timer has already gone off */
    if( (f_ftm_sim_command_pending() != 0) &&
        (f_ftm_sim_state.state != FTM_SIM_INACTIVE) )
    {
        rc = NOT_OK;
    }
    else
    {
        if(response_p[FTM_SIM_HDI_CMD_BYTE] & FTM_SIM_HDI_LOCAL_FLAG)
        {
            status = ftm_handle_message_local( response_len, response_p );
        }
        else
        {
            status = ftm_handle_message_remote( response_len, response_p );
        }

        if( status != 0 )
        {
            /* Bad message */
            f_ftm_sim_state.state = FTM_SIM_ERROR;
            f_ftm_sim_state.error = FTM_SIM_RMT_ERR_UNSUPP_MSG;
            rc = NOT_OK;
        }
        else
        {
            f_ftm_sim_state.state = FTM_SIM_PROCESSING;
            rc = OK;
        }
        /* Generate response message */
        /* put int the queue */
        /* create a timer */
        (void)ftm_SimResponse( );

    }

    return rc;
}


/***************************************************************************
 *Function Name  : ftm_sim_SendFTMPresent
 *Description    : This generates a FTM is active signal.
 *
 *Parameters:    : None
 *
 *
 *Returns:       : 0
 *
 ***************************************************************************/
LONG ftm_sim_SendFTMPresent( void )
{
    UBYTE outbuffer[FTM_SIM_CMD_SIZE];
    UBYTE * buffer = outbuffer + 1;

    buffer[FTM_SIM_CMD_BYTE] = FTM_SIM_RMT_FTM_UP;
    buffer[FTM_SIM_SRC_ADD_BYTE] = 0;
    buffer[FTM_SIM_DES_ADD_BYTE] = FTM_SIM_BROAD_ADD;
    buffer[FTM_SIM_OPT_SIZE_BYTE] = 0;
    (void)ftm_sim_find_crc( FTM_SIM_HDR_SIZE_NOCRC, buffer, &buffer[FTM_SIM_HDR_CRC_BYTE] );

    outbuffer[0] = (UBYTE)FTM_SIM_HDR_SIZE;

    (void)Set_COREFTMResponse( FTM_SIM_HDR_SIZE + FTM_SIM_HDI_HDR_SIZE, (UBYTE*)outbuffer );

    return 0;
}




/***************************************************************************
 *Function Name  : ftm_SimResponse
 *Description    : Called to generate a response to a request.
 *
 *Parameters:    : none
 *
 *
 *Returns:       : 0
 *
 ***************************************************************************/
LONG ftm_SimResponse( void )
{
    if( f_ftm_sim_state.error == FTM_SIM_RMT_ERR_NONE )
    {
        (void)ftm_sim_handlegoodrsp( );
    }
    else
    {
        (void)ftm_sim_handlebadrsp( f_ftm_sim_state.error, f_ftm_sim_state.errordata );
    }

    return 0;
}


/***************************************************************************
 *Function Name  : ftm_sim_handlegoodrsp
 *Description    : This generates a good (OK) response to a request.
 *
 *Parameters:    : none
 *
 *
 *Returns:       : 0
 *
 ***************************************************************************/
LONG ftm_sim_handlegoodrsp( void )
{
    UBYTE buffer[FTM_SIM_CMD_SIZE];
    UBYTE size;

    if(ftm_sim_create_rsp( (UBYTE *)g_ftm_fdi_data.lastcommandpayload, (UBYTE *)buffer, &size) == 0)
    {
        (void)Set_COREFTMResponse( (UBYTE)size, (UBYTE*)buffer );
    }

    /* As Set_COREFTMResponse is now asynchronous, the state change here is
       not valid any more. try another approach */
    f_ftm_sim_state.state = FTM_SIM_INACTIVE;
    f_ftm_sim_state.error = FTM_SIM_RMT_ERR_NONE;

    return 0;
}


/***************************************************************************
 *Function Name  : ftm_sim_handlebadrsp
 *Description    : This generates a error request.
 *
 *Parameters:    : error - error type to gernate
 *                 errordata - error data associated with the error.
 *
 *
 *Returns:       : 0
 *
 ***************************************************************************/
LONG ftm_sim_handlebadrsp( FTM_ERROR_T error, UBYTE errordata )
{
    UBYTE buffer[FTM_SIM_CMD_SIZE];
    BOOLEAN do_error = (f_ftm_sim_state.count == 1) || (f_ftm_sim_state.repeat==0);
    UBYTE size;


    (void)errordata;

    if( ftm_sim_create_rsp( (UBYTE *)g_ftm_fdi_data.lastcommandpayload, (UBYTE *)buffer, &size ) == 0 )
    {
        if( do_error )
        {
//	    FTM_LOG((MW_LOG_NOTICE, __FILE__,__LINE__,  "ftm_sim_handlebadrsp(): Error injected: %02x %02x",
//                           error,
//                           errordata));

            (void)ftm_sim_inject_error( error, buffer, &size, errordata);
            f_ftm_sim_state.count = f_ftm_sim_state.repeat;
        }
        else
        {
            f_ftm_sim_state.count--;
        }

        if( !((error == FTM_SIM_RMT_ERR_LOST_MESSAGE) && do_error) )
        {
            (void)Set_COREFTMResponse( (UBYTE)size, (UBYTE*)buffer );
        }
    }

    /* As Set_COREFTMResponse is now asynchronous, the state change here is
       not valid any more. try another approach */
    f_ftm_sim_state.state = FTM_SIM_INACTIVE;

    /* Remove one stop errors. */
    if( f_ftm_sim_state.repeat == 0 )
    {
        f_ftm_sim_state.error = FTM_SIM_RMT_ERR_NONE;
    }

    return 0;
}


/***************************************************************************
 *Function Name  : ftm_handle_message_local
 *Description    : This handles local (uCON) request in the simulator.
 *
 *Parameters:    : size - request size
 *                 buffer - request data
 *
 *Returns:       : 0 - OK
 *               : non 0 - error
 *
 ***************************************************************************/
LONG ftm_handle_message_local( LONG size, UBYTE * buffer )
{
    LONG rc = 0;
    FTM_LCL_CMD_T cmd = (FTM_LCL_CMD_T)(buffer[FTM_SIM_LCL_CMD_BYTE] & FTM_SIM_CMD_MASK);

    (void)size;

    switch( cmd )
    {
    case FTM_SIM_LCL_GETRXMASK:
        f_ftm_sim_state.state = FTM_SIM_INACTIVE;
        f_ftm_sim_state.delay = FTM_SIM_UC_RSP_TIME_IN_TICKS;
        break;

    case FTM_SIM_LCL_SETRXMASK:
        if( (buffer[FTM_SIM_LCL_LEN_BYTE] & FTM_SIM_LCL_LEN_MASK) != 3 )
        {
            /* Problem */
            rc = 1;
        }
        else
        {
            f_ftm_sim_state.rxoptions = ((ULONG)buffer[FTM_SIM_LCL_DATA]*0x100UL+
                                         (ULONG)buffer[FTM_SIM_LCL_DATA+1])| FTM_SIM_NET_ACT_BIT;
        }
        break;

    case FTM_SIM_LCL_GETOPTION:
        f_ftm_sim_state.state = FTM_SIM_INACTIVE;
        f_ftm_sim_state.delay = FTM_SIM_UC_RSP_TIME_IN_TICKS;
        break;

    case FTM_SIM_LCL_SETOPTION:
        if( (buffer[FTM_SIM_LCL_LEN_BYTE] & FTM_SIM_LCL_LEN_MASK) != 3 )
        {
            /* Problem */
            rc = 1;
        }
        else
        {
            f_ftm_sim_state.options = ((ULONG)buffer[FTM_SIM_LCL_DATA]*0x100UL+
                                       (ULONG)buffer[FTM_SIM_LCL_DATA+1]);
            if (f_ftm_sim_state.ftm_detected == TRUE)
            {
                f_ftm_sim_state.options |= FTM_SIM_NET_ACT_BIT;
            }
        }
        break;

    default:
         break;
    }

    return rc;
}


/***************************************************************************
 *Function Name  : ftm_handle_message_remote
 *Description    : This handles remote (FTM) requests in the simulator.
 *
 *Parameters:    : size - request size
 *                 buffer - request data
 *
 *Returns:       : 0 - OK
 *               : non 0 - error
 *
 ***************************************************************************/
LONG ftm_handle_message_remote( LONG size, UBYTE * buffer )
{
    LONG rc = 0;
    FTM_RMT_CMD_T request;

    rc = ftm_sim_check_format( size, buffer+FTM_SIM_HDI_MSG );

    if( rc==0 )
    {
        request = (FTM_RMT_CMD_T)(buffer[FTM_SIM_HDI_MSG+FTM_SIM_CMD_BYTE]);

        switch( request )
        {
        case FTM_SIM_RMT_NOP:
            break;
        case FTM_SIM_RMT_REG:
            f_ftm_sim_state.delay = FTM_SIM_FTM_RSP_TIME_IN_TICKS;
            break;
        case FTM_SIM_RMT_AGC:
            break;
        case FTM_SIM_RMT_EXT_TUN:
            f_ftm_sim_state.delay = FTM_SIM_FTM_RSP_TIME_IN_TICKS;
            break;
        case FTM_SIM_RMT_HEART:
            break;
        case FTM_SIM_RMT_SOFT_RESET:
            break;
        case FTM_SIM_RMT_POWER_SAVE:
            break;
        case FTM_SIM_RMT_VERSION:
            f_ftm_sim_state.delay = FTM_SIM_FTM_RSP_TIME_IN_TICKS;
            break;
        case FTM_SIM_RMT_DIAG:
            break;
        case FTM_SIM_RMT_LOCK:
            if( f_ftm_sim_state.locked == 0)
            {
                f_ftm_sim_state.locked = 1;
                f_ftm_sim_state.delay = FTM_SIM_FTM_RSP_TIME_IN_TICKS;
            }
            else
            {
                rc = 1;
            }
            break;
        case FTM_SIM_RMT_UNLOCK:
            if( f_ftm_sim_state.locked == 1)
            {
                f_ftm_sim_state.locked = 0;
                f_ftm_sim_state.delay = FTM_SIM_FTM_RSP_TIME_IN_TICKS;
            }
            else
            {
                rc = 1;
            }
            break;
        case FTM_SIM_RMT_WRITE:
            break;
        case FTM_SIM_RMT_READ:
            break;
        case FTM_SIM_RMT_ERASE:
            break;
        case FTM_SIM_RMT_OFFER:
            break;
        default:
            /* unknown command or bad. */
            /* send NACK */
            break;
        }
    }
    else
    {
        /* Command can't be accepted. */
        rc = 1;
    }

    return rc;
}


/***************************************************************************
 *Function Name  : ftm_sim_create_rsp
 *Description    : Given a request, this generates the actual response data.
 *
 *Parameters:    : uc_ibuffer - input request data
 *                 uc_obuffer - output request data
 *                 size - output request size
 *
 *Returns:       : 0 - OK
 *               : non 0 - error
 *
 ***************************************************************************/
LONG ftm_sim_create_rsp( UBYTE * uc_ibuffer, UBYTE * uc_obuffer, UBYTE * size )
{
    LONG rc = 0;
    UBYTE request = (UBYTE)(uc_ibuffer[FTM_SIM_HDI_MSG]);

    if((UBYTE)(uc_ibuffer[0] ) & FTM_SIM_HDI_CMD_FLAG)
    {
        switch( request )
        {
        case FTM_SIM_LCL_GETOPTION:
            uc_obuffer[0] = FTM_SIM_HDI_LOCAL_FLAG | (UBYTE)(0x03) /* LENGTH */;
            uc_obuffer[1] = FTM_SIM_LCL_GETOPTION;
            uc_obuffer[2] = (UBYTE)(f_ftm_sim_state.options / 0x100);
            uc_obuffer[3] = (UBYTE)(f_ftm_sim_state.options % 0x100);
            *size = FTM_SIM_HDI_HDR_SIZE + 3;
            break;

        case FTM_SIM_LCL_GETRXMASK:
            uc_obuffer[0] = FTM_SIM_HDI_LOCAL_FLAG | (UBYTE)(0x03) /* LENGTH */;
            uc_obuffer[1] = FTM_SIM_LCL_GETOPTION;
            uc_obuffer[2] = (UBYTE)(f_ftm_sim_state.rxoptions / 0x100);
            uc_obuffer[3] = (UBYTE)(f_ftm_sim_state.rxoptions % 0x100);
            *size = FTM_SIM_HDI_HDR_SIZE + 3;
            break;

        default:
            /* unknown command or bad. */
            rc = 1;
            break;
        }


    }
    else if( f_ftm_sim_state.ftm_detected == FALSE )
    {
        uc_obuffer[0] = FTM_SIM_HDI_LOCAL_FLAG | (UBYTE)(0x01); /* LENGTH */
        if (f_ftm_sim_state.options & FTM_SIM_NET_ACT_BIT)
        {
            uc_obuffer[1] = 0x87;
        }
        else
        {
            uc_obuffer[1] = 0x88;
        }
        *size = FTM_SIM_HDI_HDR_SIZE + 1;
    }
    else
    {
        UBYTE * ftm_obuffer = uc_obuffer+FTM_SIM_HDI_MSG;
        UBYTE * ftm_ibuffer = uc_ibuffer+FTM_SIM_HDI_MSG;

        ftm_obuffer[FTM_SIM_SRC_ADD_BYTE] = 0;
        ftm_obuffer[FTM_SIM_DES_ADD_BYTE] = ftm_ibuffer[FTM_SIM_SRC_ADD_BYTE];
        ftm_obuffer[FTM_SIM_OPT_SIZE_BYTE] = 0;

        switch( request )
        {
        case FTM_SIM_RMT_NOP:
            break;

        case FTM_SIM_RMT_REG:
            ftm_obuffer[FTM_SIM_CMD_BYTE] = FTM_SIM_RSP_FLAG | FTM_SIM_RMT_REG;
            ftm_obuffer[FTM_SIM_OPT_SIZE_BYTE] = 9;
            (void)ftm_sim_find_crc( FTM_SIM_HDR_SIZE_NOCRC, ftm_obuffer, &ftm_obuffer[FTM_SIM_HDR_CRC_BYTE] );

            ftm_obuffer[FTM_SIM_HDR_OPT_DATA_BYTE+0]  = (UBYTE)(f_ftm_sim_state.magiccount & 0x07); /* ADDR */

            ftm_obuffer[FTM_SIM_HDR_OPT_DATA_BYTE+1] = ftm_ibuffer[FTM_SIM_HDR_OPT_DATA_BYTE+0]; /* IRD ID 1 */
            ftm_obuffer[FTM_SIM_HDR_OPT_DATA_BYTE+2] = ftm_ibuffer[FTM_SIM_HDR_OPT_DATA_BYTE+1]; /* IRD ID 2 */
            ftm_obuffer[FTM_SIM_HDR_OPT_DATA_BYTE+3] = ftm_ibuffer[FTM_SIM_HDR_OPT_DATA_BYTE+2]; /* IRD ID 3 */
            ftm_obuffer[FTM_SIM_HDR_OPT_DATA_BYTE+4] = ftm_ibuffer[FTM_SIM_HDR_OPT_DATA_BYTE+3]; /* IRD ID 4 */
            ftm_obuffer[FTM_SIM_HDR_OPT_DATA_BYTE+5] = ftm_ibuffer[FTM_SIM_HDR_OPT_DATA_BYTE+4]; /* TUNER ID */

            ftm_obuffer[FTM_SIM_HDR_OPT_DATA_BYTE+6] = (UBYTE)(f_ftm_sim_state.magiccount / 0x100); /* IRD/NET FREQ 1 */
            ftm_obuffer[FTM_SIM_HDR_OPT_DATA_BYTE+7] = (UBYTE)(f_ftm_sim_state.magiccount % 0x100); /* IRD/NET FREQ 2 */
            f_ftm_sim_state.magiccount++;

            (void)ftm_sim_find_crc( 8, ftm_obuffer+FTM_SIM_HDR_OPT_DATA_BYTE, &ftm_obuffer[FTM_SIM_HDR_OPT_DATA_BYTE+8] );

            /* Put the size in two more places.. */
            uc_obuffer[0] = (UBYTE)(FTM_SIM_HDR_SIZE+9);
            *size = FTM_SIM_HDR_SIZE+9+FTM_SIM_HDI_HDR_SIZE; /* FTM HDR + OPT DATA + UC HDR */

            break;

        case FTM_SIM_RMT_AGC:
            break;

        case FTM_SIM_RMT_EXT_TUN:
            ftm_obuffer[FTM_SIM_CMD_BYTE] = FTM_SIM_RSP_FLAG | FTM_SIM_RMT_EXT_TUN;

            (void)ftm_sim_find_crc( FTM_SIM_HDR_SIZE_NOCRC, ftm_obuffer, &ftm_obuffer[FTM_SIM_HDR_CRC_BYTE] );

            /* Put the size in two more places.. */
            uc_obuffer[0] = (UBYTE)FTM_SIM_HDR_SIZE;
            *size = FTM_SIM_HDR_SIZE + FTM_SIM_HDI_HDR_SIZE;
            break;

        case FTM_SIM_RMT_HEART:
            break;
        case FTM_SIM_RMT_SOFT_RESET:
            break;
        case FTM_SIM_RMT_POWER_SAVE:
            break;

        case FTM_SIM_RMT_VERSION:
            ftm_obuffer[FTM_SIM_CMD_BYTE] = FTM_SIM_RSP_FLAG | FTM_SIM_RMT_VERSION;
            ftm_obuffer[FTM_SIM_OPT_SIZE_BYTE] = 27;
            (void)ftm_sim_find_crc( FTM_SIM_HDR_SIZE_NOCRC, ftm_obuffer, &ftm_obuffer[FTM_SIM_HDR_CRC_BYTE] );

            ftm_obuffer[FTM_SIM_HDR_OPT_DATA_BYTE+0]  = (UBYTE)8; /* number of channels */

            ftm_obuffer[FTM_SIM_HDR_OPT_DATA_BYTE+1]  = (UBYTE)0; /* Firmware image used */

            ftm_obuffer[FTM_SIM_HDR_OPT_DATA_BYTE+2]  = (UBYTE)0; /* Firmware index 1 byte 1 */
            ftm_obuffer[FTM_SIM_HDR_OPT_DATA_BYTE+3]  = (UBYTE)0; /* Firmware index 1 byte 2 */
            ftm_obuffer[FTM_SIM_HDR_OPT_DATA_BYTE+4]  = (UBYTE)1; /* Firmware index 1 byte 3 */
            ftm_obuffer[FTM_SIM_HDR_OPT_DATA_BYTE+5]  = (UBYTE)2; /* Firmware index 1 byte 4 */

            ftm_obuffer[FTM_SIM_HDR_OPT_DATA_BYTE+6]  = (UBYTE)0; /* Firmware index 2 byte 1 */
            ftm_obuffer[FTM_SIM_HDR_OPT_DATA_BYTE+7]  = (UBYTE)0; /* Firmware index 2 byte 2 */
            ftm_obuffer[FTM_SIM_HDR_OPT_DATA_BYTE+8]  = (UBYTE)3; /* Firmware index 2 byte 3 */
            ftm_obuffer[FTM_SIM_HDR_OPT_DATA_BYTE+9]  = (UBYTE)4; /* Firmware index 2 byte 4 */

            ftm_obuffer[FTM_SIM_HDR_OPT_DATA_BYTE+10] = (UBYTE)3; /* RTL byte 1 */
            ftm_obuffer[FTM_SIM_HDR_OPT_DATA_BYTE+11] = (UBYTE)4; /* RTL byte 2 */
            ftm_obuffer[FTM_SIM_HDR_OPT_DATA_BYTE+12] = (UBYTE)5; /* RTL byte 3 */
            ftm_obuffer[FTM_SIM_HDR_OPT_DATA_BYTE+13] = (UBYTE)6; /* RTL byte 4 */

            ftm_obuffer[FTM_SIM_HDR_OPT_DATA_BYTE+14] = (UBYTE)5; /* CAPS byte 1 */
            ftm_obuffer[FTM_SIM_HDR_OPT_DATA_BYTE+15] = (UBYTE)6; /* CAPS byte 2 */
            ftm_obuffer[FTM_SIM_HDR_OPT_DATA_BYTE+16] = (UBYTE)7; /* CAPS byte 3 */
            ftm_obuffer[FTM_SIM_HDR_OPT_DATA_BYTE+17] = (UBYTE)8; /* CAPS byte 4 */

            ftm_obuffer[FTM_SIM_HDR_OPT_DATA_BYTE+18] = (UBYTE)7; /* CRCs */

            ftm_obuffer[FTM_SIM_HDR_OPT_DATA_BYTE+19] = (UBYTE)'A'; /* Man */

            ftm_obuffer[FTM_SIM_HDR_OPT_DATA_BYTE+20] = (UBYTE)1; /* Model byte 1 */
            ftm_obuffer[FTM_SIM_HDR_OPT_DATA_BYTE+21] = (UBYTE)3; /* Model byte 2 */

            ftm_obuffer[FTM_SIM_HDR_OPT_DATA_BYTE+22] = (UBYTE)0xDE; /* FTM serial byte 1 */
            ftm_obuffer[FTM_SIM_HDR_OPT_DATA_BYTE+23] = (UBYTE)0xAD; /* FTM serial byte 2 */
            ftm_obuffer[FTM_SIM_HDR_OPT_DATA_BYTE+24] = (UBYTE)0xBE; /* FTM serial byte 3 */
            ftm_obuffer[FTM_SIM_HDR_OPT_DATA_BYTE+25] = (UBYTE)0xEF; /* FTM serial byte 4 */

            (void)ftm_sim_find_crc( 26, ftm_obuffer+FTM_SIM_HDR_OPT_DATA_BYTE, &ftm_obuffer[FTM_SIM_HDR_OPT_DATA_BYTE+26] );

            /* Put the size in two more places.. */
            uc_obuffer[0] = (UBYTE)(FTM_SIM_HDR_SIZE+27);
            *size = FTM_SIM_HDR_SIZE+27+FTM_SIM_HDI_HDR_SIZE;  /* FTM HDR + OPT DATA + UC HDR */

            break;

        case FTM_SIM_RMT_DIAG:
            break;

        case FTM_SIM_RMT_LOCK:
            ftm_obuffer[FTM_SIM_CMD_BYTE] = FTM_SIM_RSP_FLAG | FTM_SIM_RMT_LOCK;

            (void)ftm_sim_find_crc( FTM_SIM_HDR_SIZE_NOCRC, ftm_obuffer, &ftm_obuffer[FTM_SIM_HDR_CRC_BYTE] );

            /* Put the size in two more places.. */
            uc_obuffer[0] = (UBYTE)FTM_SIM_HDR_SIZE;
            *size = FTM_SIM_HDR_SIZE + FTM_SIM_HDI_HDR_SIZE;
            break;

        case FTM_SIM_RMT_UNLOCK:
            ftm_obuffer[FTM_SIM_CMD_BYTE] = FTM_SIM_RSP_FLAG | FTM_SIM_RMT_UNLOCK;
                ;
            (void)ftm_sim_find_crc( FTM_SIM_HDR_SIZE_NOCRC, ftm_obuffer, &ftm_obuffer[FTM_SIM_HDR_CRC_BYTE] );

            /* Put the size in two more places.. */
            uc_obuffer[0] = (UBYTE)FTM_SIM_HDR_SIZE;
            *size = FTM_SIM_HDR_SIZE + FTM_SIM_HDI_HDR_SIZE;
            break;

        case FTM_SIM_RMT_WRITE:
            break;
        case FTM_SIM_RMT_READ:
            break;
        case FTM_SIM_RMT_ERASE:
            break;
        case FTM_SIM_RMT_OFFER:
            break;
        default:
            /* unknown command or bad. */
            rc = 1;
            break;
        }
    }
    return rc;

}


/***************************************************************************
 *Function Name  : ftm_sim_check_format
 *Description    : Preforms a number of simple checks on the incoming request.
 *
 *Parameters:    : size - request size
 *                 buffer - request data
 *
 *Returns:       : 0 - OK
 *               : non 0 - error
 *
 ***************************************************************************/
LONG ftm_sim_check_format( LONG size, UBYTE * buffer )
{
    LONG rc = 0;
    UBYTE crc;

    if(size < FTM_SIM_HDR_SIZE)
    {
        /* Too small */
        rc |= 1;
    }

    if( (buffer[FTM_SIM_SRC_ADD_BYTE] & ~FTM_SIM_ADD_MASK) || (buffer[FTM_SIM_DES_ADD_BYTE] & ~FTM_SIM_ADD_MASK) )
    {
        /* Data in reserved area */
        rc |= 2;
    }

    if(((LONG)buffer[FTM_SIM_OPT_SIZE_BYTE] + FTM_SIM_HDR_SIZE) != (size-1))
    {
        /* Size mismatch */
        rc |= 4;
    }

    (void)ftm_sim_find_crc( FTM_SIM_HDR_SIZE_NOCRC, buffer, &crc );

    if( crc != buffer[FTM_SIM_HDR_CRC_BYTE] )
    {
        /* Header crc wrong */
        /* rc |= 8; */
    }

    if( buffer[FTM_SIM_HDR_OPT_DATA_BYTE] > 0)
    {
        (void)ftm_sim_find_crc( (LONG)buffer[FTM_SIM_HDR_OPT_DATA_BYTE]+FTM_SIM_HDR_SIZE,
                                buffer+FTM_SIM_HDR_OPT_DATA_BYTE,
                                &crc );
        if( crc != (buffer[ buffer[FTM_SIM_HDR_OPT_DATA_BYTE]+FTM_SIM_HDR_SIZE_NOCRC]) )
        {
            /* Data crc wrong */
            /* rc |= 16; */
        }
    }

    return rc;
}

/***************************************************************************
 *Function Name  : ftm_sim_inject_error
 *Description    : This corrupts or injects an error into a request response.
 *
 *Parameters:    : error - error type
 *                 buffer - response data
 *                 size - response size
 *                 errordata - data associated with the error
 *
 *Returns:       : 0 - OK
 *               : non 0 - error
 *
 ***************************************************************************/
LONG ftm_sim_inject_error( FTM_ERROR_T error, UBYTE * buffer, UBYTE * size, UBYTE errordata )
{
    (void)size;

    switch( error )
    {
    case FTM_SIM_RMT_ERR_NONE:
        break;
    case FTM_SIM_RMT_ERR_CRC:
       if(errordata > 0)
        {
            buffer[FTM_SIM_HDR_CRC_BYTE+FTM_SIM_HDI_MSG] = buffer[FTM_SIM_HDR_CRC_BYTE+FTM_SIM_HDI_MSG] % errordata;
        }
        else
        {
            buffer[FTM_SIM_HDR_CRC_BYTE+FTM_SIM_HDI_MSG] = buffer[FTM_SIM_HDR_CRC_BYTE+FTM_SIM_HDI_MSG] ^ 0xCC;
        }
        break;
    case FTM_SIM_RMT_ERR_LOST_MESSAGE:
        break;
    case FTM_SIM_RMT_ERR_BAD_REPLY:
       if(errordata > 0)
        {
            buffer[FTM_SIM_HDI_MSG+FTM_SIM_CMD_BYTE] = (buffer[FTM_SIM_HDI_MSG+FTM_SIM_CMD_BYTE] & 0xC0) |
                                                       errordata;
        }
        else
        {
            buffer[FTM_SIM_HDI_MSG+FTM_SIM_CMD_BYTE] = (buffer[FTM_SIM_HDI_MSG+FTM_SIM_CMD_BYTE] & 0xC0) |
                                                       (UBYTE)FTM_SIM_RMT_FAILURE;
        }

        buffer[FTM_SIM_HDI_MSG+FTM_SIM_OPT_SIZE_BYTE] = 0;
        (void)ftm_sim_find_crc( FTM_SIM_HDR_SIZE_NOCRC, buffer+FTM_SIM_HDI_MSG,
                               &buffer[FTM_SIM_HDI_MSG+FTM_SIM_HDR_CRC_BYTE] );
        break;

    case FTM_SIM_RMT_ERR_JUNK_BACK:
        break;

    case FTM_SIM_RMT_ERR_UNSUPP_MSG:
        buffer[FTM_SIM_HDI_MSG+FTM_SIM_CMD_BYTE] = (buffer[FTM_SIM_HDI_MSG+FTM_SIM_CMD_BYTE] & 0xC0) |
                                                   (UBYTE)FTM_SIM_RMT_UNSUPP;
        buffer[FTM_SIM_HDI_MSG+FTM_SIM_OPT_SIZE_BYTE] = 0;
        (void)ftm_sim_find_crc( FTM_SIM_HDR_SIZE_NOCRC, buffer+FTM_SIM_HDI_MSG,
                               &buffer[FTM_SIM_HDI_MSG+FTM_SIM_HDR_CRC_BYTE] );
        break;

    case FTM_SIM_RMT_ERR_BUSY:
        buffer[FTM_SIM_HDI_MSG+FTM_SIM_CMD_BYTE] = (buffer[FTM_SIM_HDI_MSG+FTM_SIM_CMD_BYTE] & 0xC0) |
                                                   (UBYTE)FTM_SIM_RMT_BUSY;
        buffer[FTM_SIM_HDI_MSG+FTM_SIM_OPT_SIZE_BYTE] = 0;

        buffer[FTM_SIM_HDI_MSG+FTM_SIM_HDR_OPT_DATA_BYTE+0] = 4; /* wait 4*250 milliseconds. */
        buffer[FTM_SIM_HDI_MSG+FTM_SIM_HDR_OPT_DATA_BYTE+1] = 0x40; /* locked nop */


        (void)ftm_sim_find_crc( FTM_SIM_HDR_SIZE_NOCRC, buffer+FTM_SIM_HDI_MSG,
                               &buffer[FTM_SIM_HDI_MSG+FTM_SIM_HDR_CRC_BYTE] );

        (void)ftm_sim_find_crc( 2, buffer+FTM_SIM_HDI_MSG+FTM_SIM_HDR_OPT_DATA_BYTE,
                                &buffer[FTM_SIM_HDI_MSG+FTM_SIM_HDR_OPT_DATA_BYTE+3] );

        /* Put the size in two more places.. */
        buffer[0] = (UBYTE)(FTM_SIM_HDR_SIZE+3);
        *size = FTM_SIM_HDR_SIZE+3+FTM_SIM_HDI_HDR_SIZE;  /* FTM HDR + OPT DATA + UC HDR */
        break;

    default:
        break;
    }

    return 0;
}

/****************************************************************************
 *
 *  Function Name : ftm_sim_find_crc
 *  Description   : Returns the CRC for a stream of bytes
 *
 *  Arguments In  : size   Size of the byte stream
 *                  buffer Pointer to the byte stream
 *
 *  Modifies      :
 *
 *
 *  Returns       : FTM_STATUS_OK
 *                  FTM_STATUS_BAD_PARAMETER    tuner id not found
 *
 ******************************************************************************/
LONG ftm_sim_find_crc( LONG size, UBYTE * buffer, UBYTE * pCRC )
{
    /* Taken as is from FTM HW spec - see FTM-FS-0007. */
    UBYTE crc = 0xFF;
    LONG count, temp, j;
    UBYTE   byte;

    for( count=0; count<size; count++)
    {
        byte = buffer[count];
        for(j=0; j<8; j++)
        {
            temp = FALSE;
            if( crc & 0x80 )
            {
                temp = TRUE;
            }

            crc = (UBYTE)(crc<<1);

            if( byte & 0x80 )
            {
                crc ^= 0x01;
            }

            if( temp )
            {
                crc ^= 0x4D;
            }

            byte = (UBYTE)(byte<<1);
        }
    }

    *pCRC = crc;

    return 0;
}

/***************************************************************************
 *Function Name  : Set_COREFTMResponse
 *Description    : Call by drivers to post a message on the FTM event queue.
 *
 *Parameters:    :response_len      Payload length
 *                response_p        pointer to payload
 *
 Returns:       : OK                always
 *
 ***************************************************************************/
HDI_STATUS Set_COREFTMResponse( UBYTE response_len, UBYTE * response_p )
{
    ULONG event_id;
    ULONG bufferindex = FTM_FDI_BUFFER_INDEX_UNDEFINED;
    ULONG newtail;

    if( response_len <= FTM_MAX_MSG_SIZE )
    {
        if( (!g_ftm_fdi_data.headinuse) && (g_ftm_fdi_data.tail == g_ftm_fdi_data.head)  )
        {
            /* All empty... */
            bufferindex = g_ftm_fdi_data.tail;
            g_ftm_fdi_data.headinuse = 1;
        }
        else
        {
            newtail = (g_ftm_fdi_data.tail + 1) % FTM_HDI_BUFFER_SIZE;

            if( newtail == g_ftm_fdi_data.head )
            {
                /* Eck! - I've run out of slots... early exit.. */
            }
            else
            {
                /* Not empty - not full */
                g_ftm_fdi_data.tail = newtail;
                bufferindex = newtail;
            }
        }

        if( (bufferindex != FTM_FDI_BUFFER_INDEX_UNDEFINED) && (g_ftm_fdi_data.ftm_queue != NULL) )
        {
            (void)memcpy( g_ftm_fdi_data.response+bufferindex, response_p, response_len );
            g_ftm_fdi_data.responsesize[bufferindex] = (UBYTE)response_len;
            /* Add the first byte of the payload (the command byte) to the event used by ftm event machive. */
            event_id = FTM_EV_HDI_RESPONSE;

            /* create timer to fire this off, after a delay */
            if(f_ftm_sim_state.f_ftm_sim_timer_id != INVALID_TIMER_ID)
            {
                (void)TimerClearTimerEx(FTM_TASK, f_ftm_sim_state.f_ftm_sim_timer_id);
                f_ftm_sim_state.f_ftm_sim_timer_id = INVALID_TIMER_ID;
            }
            (void)TimerSetTimerEx(&f_ftm_sim_state.f_ftm_sim_timer_id,
                        f_ftm_sim_state.delay,
                        FTM_EV_QUEUE,
                        FTM_TASK,
                        FTM_TASK,
                        event_id);
        }
    }

    return OK;
}

/***************************************************************************
 *Function Name  : ftm_sim_command_pending
 *Description    : Simulator internal function to check .
 *
 *Parameters:    :response_len      Payload length
 *                response_p        pointer to payload
 *
 *Returns:       : 1     command pending
 *                 0     no command pending
 *
 ***************************************************************************/
UBYTE f_ftm_sim_command_pending(void)
{
    ULONG   time_left;
    UBYTE   ret = 0;

    if((f_ftm_sim_state.f_ftm_sim_timer_id != INVALID_TIMER_ID) &&
        (TimerRequestTimeLeft(FTM_TASK, f_ftm_sim_state.f_ftm_sim_timer_id, &time_left) == OK))
    {
        if(time_left > 0)
        {
            ret = 1;
        }
        else
        {
            (void)TimerClearTimerEx(FTM_TASK, f_ftm_sim_state.f_ftm_sim_timer_id);
            f_ftm_sim_state.f_ftm_sim_timer_id = INVALID_TIMER_ID;
        }

    }
    return ret;
}


/****************************************************************************
 *
 *  Function Name : ftm_sim_SimulatorHook
 *  Description   : Simulator hook into FTM task.
 *
 *  Arguments In  : state           Current state
 *                : substate        Current substate
 *                : last_command    Last command sent to FTM
 *
 *  Returns       : None
 *
 ******************************************************************************/
void ftm_sim_SimulatorHook(FTM_STATES state, FTM_STATES substate, FTM_EVENT_ID last_command)
{
    (void)state;
    (void)substate;
    (void)last_command;
}


/****************************************************************************
 *
 *  Function Name : fdi_sim_hook
 *  Description   : Simulator hook into Fdi calls.
 *
 *  Arguments In  : usage          Indicates where it was called.
 *                : fhandle        Device handle
 *                : size           Size of message
 *                : buffer         Message data
 *
 *  Returns       : 0
 *
 ******************************************************************************/
LONG fdi_sim_hook( FDI_HOOK_TYPE usage, int fhandle, LONG size, UBYTE * buffer )
{
    (void) fhandle;
    (void) usage;
    (void) size;
    (void) buffer;

    return 0;
}

