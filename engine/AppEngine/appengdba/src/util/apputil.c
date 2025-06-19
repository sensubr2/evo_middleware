/******************************************************************************
 *
 *  Copyright (c) 2012  : NDS
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Limited. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.

******************************************************************************

 *! \file apputil.c
 *  \brief Common Utilities module.
 *
 *  This module is responsible for provide common utilities required
 *  for implementation of NGB-J & NGB-H
 *
 *  \author SatishA
 ******************************************************************************/

#include <pthread.h>
#include<stdio.h>
#include<string.h>

#include "type.h"
#include "apitype.h"
#include "apputil.h"

#if (defined _DEBUG  || defined WIN32)
    #define APPUTIL_DBG(params)
#else
    #define APPUTIL_DBG(params)
#endif

#define MAX_ELEMENTS_POWER_TABLE            (7)

static pthread_spinlock_t f_spin_lock;

static void InitSpinLock(void);

/*******************************************************************************
 *
 *  Function Name : APPUTIL_GenerateUniqueId
 *  Description   : This method Generates a unique Id for each request for a given type.
 *
 *  Parameters    : IN: The Genarator Type. OUT: The generator Id.
 *  Changes       :
 *  Returns       : OK on success and ERROR on failure
 *
 ******************************************************************************/
STATUS APPUTIL_GenerateUniqueId(GENERATOR_TYPE gen_type, ULONG *gen_id)
{
    static ULONG unique_id_generator[GENERATOR_TYPE_LAST] = { 0 }; /* The unique Id generator cache */
    STATUS ret = ERROR;

    APPUTIL_DBG(("APPUTIL_GenerateUniqueId GENERATOR_TYPE : %d", gen_type));
    if ((gen_id != NULL) && (gen_type < GENERATOR_TYPE_LAST))
    {
        ret = pthread_spin_lock(&f_spin_lock);      /* spinlock is locked */

        *gen_id = ++unique_id_generator[gen_type];

        ret |= pthread_spin_unlock(&f_spin_lock);   /* spinlock is unlocked */
        APPUTIL_DBG(("Generated ID : %d", *gen_id));
    }
    APPUTIL_DBG(("APPUTIL_GenerateUniqueId returned status : %d", ret));

    return (ret);
}

/*******************************************************************************
 *
 *  Function Name : APPUTIL_ConvertDecimalToBCD
 *  Description   : This method used to convert decimal to BCD
 *
 *  Parameters    : IN: Decimal valaue
 *  Changes       :
 *  Returns       : BCD value
 *
 ******************************************************************************/
ULONG APPUTIL_ConvertDecimalToBCD(ULONG value)
{
    const ULONG power_table_2[MAX_ELEMENTS_POWER_TABLE] = {0x1000000, 0x100000, 0x10000,
                                   0x1000, 0x100, 0x10, 0x1};
    USHORT  digit_no    = 0;
    UBYTE   digit       = 0;
    USHORT  power_count = 0;
    char    valuebuf[8] = {0};
    ULONG   ret_value   = 0;
    USHORT  buf_len     = 0;

    snprintf(valuebuf, sizeof(valuebuf), "%ld", value);
    buf_len = strlen(valuebuf);

    for (digit_no = 0; digit_no < buf_len; digit_no++)
    {
        digit = (UBYTE)(valuebuf[digit_no] - '0');
        power_count = (USHORT)(MAX_ELEMENTS_POWER_TABLE - buf_len + digit_no);

        if (power_count < MAX_ELEMENTS_POWER_TABLE )
        {
            ret_value += (power_table_2[power_count] * (ULONG)digit);
        }
    }
    APPUTIL_DBG(("APPBASE_ConvertDecimalToBCD[_in_ value =%d _out _ret_value = %d ]\n",value, ret_value));
    return(ret_value);
}

/*******************************************************************************
 *
 *  Function Name : APPUTIL_Init
 *  Description   : Initialize of the module
 *
 *  Parameters    : IN: None
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
void APPUTIL_Init(void)
{
    InitSpinLock();
}

/*
 * String copy need to enhanced to use Core files instead of AppEng
 */
STATUS APPUTIL_DvbStrnCpy(UBYTE *dest, const UBYTE *src, USHORT count)
{
    USHORT NumBytes = 0;
    UBYTE NullBytes=1;
    STATUS result;
    USHORT i = 0;

    if (dest && src)
    {
        if (*src == DVB_UNICODE_PRE)
        {
            NullBytes = 2;
            if((count > 0 ) && (!(count & 0x01)))
            {
                count--;
            }
        }

        switch (*src)
        {
            case DVB_UNICODE_PRE:
            {
                ++i;  /* Get past the DVB prefix */
                while (src[i] != 0x00 || src[i+1] != 0x00)
                {
                    i+=2;
                }
                NumBytes = i + 2; /* including the NULL */
            }
            break;

            default: /* Default should be a normal ANSI string */
                NumBytes = strlen((char *)src) + 1;
                break;
        }

        if (NumBytes <= count)
        {
            memcpy(dest, src, NumBytes);
        }
        else
        {
            memcpy(dest, src, count);
            memset((dest + count - NullBytes), 0, NullBytes);
            result = ERROR;
        }
    }

    return(result);
}


/*******************************************************************************
 *
 *  Function Name : InitSpinLock
 *  Description   : This method should be called in the Initialize of common Utilities module
 *
 *  Parameters    : IN: None
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
static void InitSpinLock(void)
{
    /* Create a pthread spin lock of type 'private' to sync across threads */
    int pshared = PTHREAD_PROCESS_PRIVATE;
    int ret;

    /* Initialise a spin lock */
    ret = pthread_spin_init(&f_spin_lock, pshared);
    APPUTIL_DBG(("Init_spin_lock ret = %ld lock = %d ", ret, f_spin_lock));
}

