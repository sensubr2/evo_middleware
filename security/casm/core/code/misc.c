/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Generic CA Interface
*  Task/Module Name    :    CA Miscellaneous functions
*  File Name           :    ca_misc.c
*  Author              :    Chris Power
*  Originated          :
*
*  Description         :    This file contains Generic CA miscellaneous
*                      :    functions
*
******************************************************************************
*
*  Modification History
*  --------------------
*  $Revision:   1.16  $$Author:   umeshns  $$Date:   Jun 14 2007 20:49:14  $
*
******************************************************************************/
/* Ansi Includes */
#if (defined(CA_DEBUG) || defined(VERIFIER_DEBUG))
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdarg.h>
#endif /* defined(CA_DEBUG) || defined(VERIFIER_DEBUG) */

/* General Includes */
#include "type.h"

/* API includes */
#include "apicagen.h"

/* Verifier includes */
#include "ndstypes.h"
#include "_n3t008.h"

/* Intermodule Includes */
#include "ca_core.h"

#if (defined(CA_DEBUG) || defined(VERIFIER_DEBUG))
#define NUM_BUFFERS     16
#define STR_BUFFER_LEN  256
#endif /* defined(CA_DEBUG) || defined(VERIFIER_DEBUG) */

void CaOutputDebug(unsigned char *text);

/******************************************************************************
 *
 *  Function Name : SendRemoteCaMsg
 *  Description   : Sends a message to a remote agent
 *                : Send a CA messages between different nodes(Udi)
 *
 *  Parameters    : NDS_BYTE *message
 *                : NDS_USHORT len
 *
 *  Changes       :
 *  Returns       : STATUS_FAIL
 *
 ******************************************************************************/
NDS_STATUS SendRemoteCaMsg(NDS_BYTE *message, NDS_USHORT len)
{
    return STATUS_FAIL;
}

#if (defined(CA_DEBUG) || defined(VERIFIER_DEBUG))
/******************************************************************************
 *
 *  Function Name : CaOutputDebug
 *  Description   : This function sends debug information to the low speed
 *                : data port of the IRD
 *
 *  Parameters    : unsigned char *text
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void CaOutputDebug(unsigned char *text)
{
#ifdef PRINTF_SUPPORTED
	printf ("%s\n", text);
#else /* ! PRINTF_SUPPORTED */
    static int comms_set = 0;
    static int buffer_idx = 0;
    static char buffer_tbl[NUM_BUFFERS][STR_BUFFER_LEN];
    UBYTE str_len;
    int old_buffer_idx;

    if(comms_set == 0)
    {
      CORE_HDISetRS232BaudRate(BAUD_115200);
      CORE_HDISetRS232FlowControl(0);
      comms_set = 1;
    }

    strncpy(&buffer_tbl[buffer_idx][0], (char *)text, (STR_BUFFER_LEN - 2));

    if((str_len = (UBYTE)strlen((char *)text)) > (STR_BUFFER_LEN - 2))
    {
        /* truncate and append "..<" */
        str_len = STR_BUFFER_LEN - 5;
        buffer_tbl[buffer_idx][str_len++] = '.';
        buffer_tbl[buffer_idx][str_len++] = '.';
        buffer_tbl[buffer_idx][str_len++] = '<';
    }

    buffer_tbl[buffer_idx][str_len++] = 13; /* overwrites null termination */
    buffer_tbl[buffer_idx][str_len++] = 10;

    /*Call to HDIRequestRS232Tx likely to cause cooperative context switches therfor
      point to new buffer before call to HDI to prevent copy over this buffer*/
    old_buffer_idx = buffer_idx;
    buffer_idx = (buffer_idx+1)%NUM_BUFFERS;

    CORE_HDIRequestRS232Tx((UBYTE *)&buffer_tbl[old_buffer_idx][0], str_len, NULL, 0);
#endif /* PRINTF_SUPPORTED */
}
#endif /* defined(CA_DEBUG) || defined(VERIFIER_DEBUG) */


