/*****************************************************************************
*  Copyright (c) 2018  : Cisco Systems.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  RF4CE Adaptor
*  Task/Module Name    :
*  File Name           :  rf4ceapp_port.c
*  Author              :
*  Originated          :
*
*  Description         : System Porting interface for the RF4CE App process
*
*                      :
*
******************************************************************************/
    /* ANSI Includes */
#include <stdio.h>
#include <stdlib.h> /* malloc/free */
#include "stdint.h"

void* RF4CEAPP_Allocate(size_t size)
{
    return malloc(size);
}

void RF4CEAPP_Free(void *ptr)
{
    if(ptr != NULL)
    {
        free(ptr);
    }
}

