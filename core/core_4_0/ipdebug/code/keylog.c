/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core 4.0
*  Task/Module Name    : Key data storage.
*  File Name           : keystore.c
*  Author              : Abhishek Desai.
*  Originated          : 24 Sept 2009
*
*  Description         :  source file for storing and retreiving key data.
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#include<string.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/*HDI includes*/
#include "hditype.h"
#include "hdievent.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "apievent.h"
#include "apiusrio.h"

#include "coredbg.h"
#include "socket.h"
#include "keyhandling.h"
#include "keylog.h"

#ifdef DEBUG_OVER_IP_USED

#define KEY_DATA_BUFFER_LEN     (100)
typedef struct _KEY_DATA_
{
    ULONG keyval;
    ULONG ticks;
}KEY_DATA;

extern OS_EVENT *ipdebug_keylog_sem;

static KEY_DATA key_data_list[KEY_DATA_BUFFER_LEN];          /* Circular buffer to store the key data*/
static USHORT key_pos = 0;                                  /* Next Writing position for the key data in the list.*/

/******************************************************************************
 *
 *  Function Name : Key_Log_AddKeyToList
 *  Description   : Adds the key data and ticks information to the circular
 *                  list
 *
 *  Parameters    : IN: keyval - HDI key value to store in the list.
 *
 *  Changes       :
 *  Returns       : void
 *
 *****************************************************************************/

void Key_Log_AddKeyToList(ULONG keyval, KEY_STATUS key_status)
{
    ULONG currtick;
    static ULONG lasttick = 0;                          /*last tick value.*/
    KEY_DATA *kd;
    UBYTE err;

    key_status = key_status;
    
    OSSemPend(ipdebug_keylog_sem, 0, &err);
    kd = &key_data_list[key_pos];
    key_pos = (++key_pos)%KEY_DATA_BUFFER_LEN;

    IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Key_Log_AddKeyToList", "AddKeyToList key_val = %08X, key_pos = %d\n", keyval, key_pos));

    currtick =  OSTimeGet();

    kd->keyval = keyval;
    kd->ticks = (lasttick == 0)? 0 : (currtick - lasttick);
    OSSemPost(ipdebug_keylog_sem);

    lasttick = currtick;
}

/******************************************************************************
 *
 *  Function Name : Key_Log_FlushKeysToSock
 *  Description   : sends the key list and ticks information from the list
 *                  over the specified socket.
 *
 *  Parameters    : IN: sockfd - socket descriptor to which we have to send the
 *                  key list.
 *
 *  Changes       :
 *  Returns       : void
 *
 *****************************************************************************/

void Key_Log_FlushKeysToSock(LONG sockfd)
{
    USHORT i_src = 0;       /*index into the key_data_list.*/
    USHORT i_dst = 0;       /*index into the key_data_nw buffer.*/
    USHORT len = 0;             /*Number of elements in the list.*/
    LONG retval;
    UBYTE err;

    static KEY_DATA key_buff_nw[KEY_DATA_BUFFER_LEN]; /*Temporary buffer to store the key list in network byte order*/
    KEY_DATA *dest;
    KEY_DATA *src;

    /*The last element of the list is used as a flag to indicate if the list is full*/
    ULONG flag_full = key_data_list[KEY_DATA_BUFFER_LEN-1].keyval;

    OSSemPend(ipdebug_keylog_sem, 0, &err);

    dest = &key_buff_nw[0];
    src = &key_data_list[0];

    /*If the key list is not empty*/
    if(flag_full != 0 || key_pos != 0)
    {
        /*if the list is not full, copy key list from 0 to key_pos-1 otherwise copy from key_pos to key_pos-1.*/
        i_src = (flag_full == (ULONG)0) ? 0 : key_pos;

        do
        {
            dest[i_dst].keyval = htonl(src[i_src].keyval);
            dest[i_dst].ticks = htonl(src[i_src].ticks);
            i_src=(++i_src)%KEY_DATA_BUFFER_LEN;
            ++i_dst;
        }while( i_src != key_pos );
        len = htons(i_dst);
    }
    OSSemPost(ipdebug_keylog_sem);

    /*Send the number of KEY_DATA elements. */
    retval = send(sockfd, (PFCCHAR)&len, sizeof(USHORT), 0);
    if(len != 0)
    {
        /*Send the key data list.*/
        retval = send(sockfd, (PFCCHAR)dest, sizeof(KEY_DATA)*i_dst, 0);
    }
}

/******************************************************************************
 *
 *  Function Name : Key_Log_ClearKeyList
 *  Description   : Empty the key list.
 *
 *  Parameters    : void
 *
 *  Changes       :
 *  Returns       : void
 *
 *****************************************************************************/

 void Key_Log_ClearKeyList(void)
{
    UBYTE err;
    OSSemPend(ipdebug_keylog_sem, 0, &err);
    key_data_list[KEY_DATA_BUFFER_LEN-1].keyval = 0;
    key_data_list[KEY_DATA_BUFFER_LEN-1].ticks = 0;
    key_pos = 0;
    OSSemPost(ipdebug_keylog_sem);
}


/******************************************************************************
 *
 *  Function Name : Key_Log_PrintKeyList
 *  Description   : Print the key list with the ticks information to the console.
 *
 *  Parameters    : void
 *
 *  Changes       :
 *  Returns       : void
 *
 *****************************************************************************/

void Key_Log_PrintKeyList(void)
{
    USHORT idx = 0;
    KEY_DATA *kd;
    ULONG flag_full;
    UBYTE err;

    OSSemPend(ipdebug_keylog_sem, 0, &err);
    kd = &key_data_list[0];
    /*The last element of the list is used as a flag to indicate if the list is full*/
    flag_full = key_data_list[KEY_DATA_BUFFER_LEN-1].keyval;

    /*If the list is not full start printing from 0 to (key_pos-1) else from key_pos to (key_pos-1) */
    idx = ( flag_full == (ULONG)0) ? 0 : key_pos;

    IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Key_Log_PrintKeyList", "PRINTING KEY LIST ---- START\n"));
    /*If the key list is not empty.*/
    if( (flag_full != 0) || (key_pos != 0) )
    {
        do
        {
            IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Key_Log_PrintKeyList", "KEY_VAL = %08X TICKS = %08d\n", kd[idx].keyval, kd[idx].ticks));
            idx=(++idx)%KEY_DATA_BUFFER_LEN;
        }while(idx != key_pos );
    }
    IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Key_Log_PrintKeyList", "PRINTING KEY LIST ---- END\n"));
	OSSemPost(ipdebug_keylog_sem);
}

/******************************************************************************
 *
 *  Function Name : Key_Log_MatchLastNKeys
 *  Description   : Matches the last given number of keys from the list to the ones
 *                  stored in keyarr.
 *
 *  Parameters    : IN keyarr - array of keys to match with the key list.
 *                  IN len - length of the keyarr. The number of keys to match.
 *  Changes       :
 *  Returns       : Returns 1 if the keys in keyarr match with the keys in
 *                  the key list. Else returns 0.
 *****************************************************************************/
BOOLEAN Key_Log_MatchLastNKeys(ULONG *keyarr, USHORT len)
{
    USHORT pos1;
    KEY_DATA *kd;
    USHORT pos2 = len-1;
    BOOLEAN match = 0;
    UBYTE err;

    if(len <= KEY_DATA_BUFFER_LEN)
    {
        OSSemPend(ipdebug_keylog_sem, 0, &err);
        pos1 = ( key_pos == 0 )? KEY_DATA_BUFFER_LEN-1 : key_pos-1;
        kd = key_data_list;

        while(kd[pos1].keyval == keyarr[pos2])
        {
            if(pos2==0)
            {
                match = 1;
                break;
            }

            if(pos1 == 0)
            {
                pos1 = KEY_DATA_BUFFER_LEN;
            }
            --pos1;
            --pos2;
        }
        OSSemPost(ipdebug_keylog_sem);
    }

    return match;
}

#else
    static int dummy = 0;
#endif /* DEBUG_OVER_IP_USED */
