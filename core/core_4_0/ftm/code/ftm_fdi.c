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
*  File Name           :  ftm_fdi.c
*  Author              :  Franklin Suvi Jesudhas
*  Originated          :
*
*  Description         :  FTM Driver Interface function implementations. This layer
*                      :  abstracts out dependency of the FTM module upon the actual
*                      :  hardware driver to be used (e.g. HDI or CDI)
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
#include "hditype.h"
#include "apitype.h"
#include "ucos.h"
#include "apiftm.h"
#include "ftm.h"
#include "ftmevent.h"
#include "ftm_int.h"

#ifdef FTMSIM_USED
extern HDI_STATUS HDISHIM_SendFTMCommandXt(USHORT response_len, UBYTE * response_p);
#endif

/******************************************************************************
                              Local Defines
******************************************************************************/

#define FTM_FDI_BUFFER_INDEX_UNDEFINED (0xFFFFFFFFUL)

/******************************************************************************
                              Global Variables
******************************************************************************/

/* Hold cyclic buffer and data for fdi layer. */
FTM_HDI_DATA_T g_ftm_fdi_data;

/******************************************************************************
                              Function Defintions
******************************************************************************/

/******************************************************************************
 *Function Name  : COREFTMResponse
 *Description    : Call by drivers to post a message on the FTM event queue.
 *
 *Parameters:    :response_len      Payload length
 *                response_p        pointer to payload
 *
 Returns:       : OK                always
 ******************************************************************************/
HDI_STATUS COREFTMResponse(USHORT response_len, UBYTE *response_p)
{
    ULONG event_id = FTM_EV_HDI_RESPONSE;
    ULONG bufferindex = FTM_FDI_BUFFER_INDEX_UNDEFINED;
    ULONG newtail = 0;
    STATUS status = OK;
    FTM_PL_HDI_RESPONSE payload;

    /* Only process driver events if the FTM task has initialized */
    if (ftm_IsTaskInitialized())
    {
        USHORT len = 10;
        UBYTE  str[10];

        memset(str, (char) 0, sizeof(str));
        if (response_len < len)
        {
            len = response_len;
        }
        memcpy(str, response_p, len);

        FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "COREFTMResponse(): ",
            "command length %d : %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x",
            response_len, str[0], str[1], str[2], str[3], str[4], str[5], str[6],
            str[7], str[8], str[9]));

        if(response_len > FTM_MAX_MSG_SIZE)
        {
            /* Can't do much in this case. */
            return OK;
        }

        if((!g_ftm_fdi_data.headinuse) && (g_ftm_fdi_data.tail == g_ftm_fdi_data.head))
        {
            /* All empty... */
            bufferindex = g_ftm_fdi_data.tail;
            g_ftm_fdi_data.headinuse = 1;
        }
        else
        {
            newtail = (g_ftm_fdi_data.tail + 1) % FTM_HDI_BUFFER_SIZE;

            if(newtail == g_ftm_fdi_data.head)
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

        if((bufferindex != FTM_FDI_BUFFER_INDEX_UNDEFINED) && (g_ftm_fdi_data.ftm_queue != NULL))
        {
            (void)memcpy( g_ftm_fdi_data.response+bufferindex, response_p, response_len );
            g_ftm_fdi_data.responsesize[bufferindex] = (UBYTE)response_len;
            /* Add the first byte of the payload (the command byte) to the event
               used by ftm event machive. */
            event_id = FTM_EV_HDI_RESPONSE;

            /* The index is sent only for debug reasons... */
            payload.buffer_diff =  (LONG)g_ftm_fdi_data.head - (LONG)g_ftm_fdi_data.tail;
            status = OSQPostPayload( g_ftm_fdi_data.ftm_queue, event_id, &payload,
                                     sizeof(FTM_PL_HDI_RESPONSE) );
            if( status != OK )
            {
                /* do something?! */
            }
        }

#ifdef FTMSIM_USED
        (void)fdi_sim_hook( FDI_HOOK_READ, 0, response_len,
            (UBYTE*)(g_ftm_fdi_data.response + bufferindex) );
#endif /* FTMSIM_USED */
    }
    else
    {
        FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "COREFTMResponse(): ",
            "Event thrown away as FTM task is not initialized"));
    }

    return OK;
}

/******************************************************************************
 *Function Name  : fdi_open
 *Description    : Open a FTM device for writing.
 *
 *Parameters:    :file_name     Name of device (not used in HDI)
 *                flags         Flags to be used to open device (not used in HDI)
 *                ftm_queue     Queue to post message
 *
 *Returns:       :fh            File handle to use for device or -1 (not used in HDI)
 *
 ******************************************************************************/
int fdi_open(char * file_name, int flags, OS_EVENT * ftm_queue)
{
    /* Start from a clear buffer. */
    g_ftm_fdi_data.ftm_queue = ftm_queue;
    g_ftm_fdi_data.lastcommandsize = 0;
    g_ftm_fdi_data.headinuse = 0;
    g_ftm_fdi_data.tail = 0;
    g_ftm_fdi_data.head = 0;

    (void)file_name;
    (void)flags;

    /* If the sim is being used reset it. */
#ifdef FTMSIM_USED
    (void)ftm_SimStart();
#endif /* FTMSIM_USED */

    /*
        CDI open would go here...
    */

    return 0;
}

/******************************************************************************
 *Function Name  : fdi_close
 *Description    : Close a FTM device.
 *
 *Parameters:    :fhandle     file handle to close (not used in HDI)
 *
 Returns:       :0,-1          0 on success else -1.
 ******************************************************************************/
int fdi_close(int fhandle)
{
    (void)fhandle;

    g_ftm_fdi_data.ftm_queue = NULL;
    if( g_ftm_fdi_data.headinuse != 0 )
    {
        /* not yet finished - we are going to lose some messages up. */
        /* Debug message maybe... */
    }

    /*
        CDI close would go here...
    */

    return 0;
}

/******************************************************************************
 *Function Name  : fdi_getbuffer
 *Description    : Returns the next message buffer to be processed.
 *
 *Parameters:    :payload     pointer to payload
 *                size        size of payload.
 *
 Returns:       :0,-1          0 on success else -1 when no message is present.
 ******************************************************************************/
int fdi_getbuffer(int fhandle, UBYTE **payload, ULONG *size)
{
    int bufferindex = -1;

    (void)fhandle;

    if( g_ftm_fdi_data.headinuse != 0 )
    {
        bufferindex = (int)g_ftm_fdi_data.head;
        *payload = g_ftm_fdi_data.response[bufferindex];
        *size    = (ULONG)(g_ftm_fdi_data.responsesize[bufferindex]);
    }

    return bufferindex;
}

/******************************************************************************
 *Function Name  : fdi_consumebuffer
 *Description    : RRemoves the last message for the ring buffer.
 *
 *Parameters:    : none
 *
 Returns:        : 0    always
 ******************************************************************************/
int fdi_consumebuffer(int fhandle)
{
    (void)fhandle;

    if( g_ftm_fdi_data.head == g_ftm_fdi_data.tail )
    {
        g_ftm_fdi_data.headinuse = 0;
    }
    else
    {
        g_ftm_fdi_data.head = (g_ftm_fdi_data.head + 1) % FTM_HDI_BUFFER_SIZE;
    }

    return 0;
}

/******************************************************************************
 *Function Name  : fdi_write
 *Description    : Sends a message to the FTM device.
 *
 *Parameters:    :buffer      pointer to message
 *                size        size of message
 *
 Returns:       : int         bytes written or -1
 ******************************************************************************/
int fdi_write(int fhandle, void *buffer, size_t size)
{
    BOOLEAN  ftm_supported = TRUE;
    HDI_STATUS status = OK;

    (void)fhandle;

    if( (size > FTM_MAX_MSG_SIZE) || (buffer==NULL) )
    {
        status = NOT_OK;
    }
    else
    {
        (void)memcpy( g_ftm_fdi_data.lastcommandpayload, buffer, size);
        g_ftm_fdi_data.lastcommandsize = (ULONG)size;
        /*  Print the 7 bytes from the message -
            this is a arbitiary number and may be more than required. */
        FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,   "fdi_write(): ",
            "Write command %d : %02x %02x %02x %02x %02x %02x %02x",
                                size,
                                *((UBYTE *)buffer+0),
                                *((UBYTE *)buffer+1),
                                *((UBYTE *)buffer+2),
                                *((UBYTE *)buffer+3),
                                *((UBYTE *)buffer+4),
                                *((UBYTE *)buffer+5),
                                *((UBYTE *)buffer+6)
                                ));
        status = HDISHIM_SendFTMCommandXt( (USHORT)size, (UBYTE *)buffer );

        if(status != OK)
        {
            FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                "HDISHIM_SendFTMCommandXt failed - status ", "= %d", status));
        }

        if (status == FEATURE_NOT_SUPPORTED)
        {
                ftm_supported = FALSE;
        }
        else
        {
                ftm_supported = TRUE;
        }

        ftm_set_sys_status_info(&ftm_supported, NULL);
    }

#ifdef FTMSIM_USED
    (void)fdi_sim_hook( FDI_HOOK_WRITE, fhandle, (LONG)size, buffer );
#endif /* FTMSIM_USED */

    /* Map to POSIX return. */
    return ( status == OK )? (int)size : -1;
}

