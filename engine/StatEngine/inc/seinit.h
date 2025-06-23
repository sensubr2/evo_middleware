/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Statistic Engine                                    *
*  Task/Module Name    :  Statistic Engine Host Port (HP) Module			  *
*  File Name           :  seinit.h										  *
*  Author              :  Dipankar Dey                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface HP OS porting module					  *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*******************************************************************************/

#ifndef _SE_INIT_H
#define _SE_INIT_H

/*Function pointer for the callback.
 * event What event.
 * payload Payload information.
*/
typedef void (*SE_CALLBACKFUNC)(SE_CLIENT_HANDLE handle, SEULONG event,
    void *payload);

/* Maximum allowed client name length */
#define MAX_CLIENT_NAME_LENGTH 32
#define SE_MAX_NUM_CLIENT 5
/* Invalid client handle */
#define INVALID_SE_CLIENT_HANDLE (NULL)

/*Value of SE viewing pattern ready event */
#define EVENT_SE_VIEWING_PATTERN_READY           (0x01)
/*Value of SE viewing pattern ready event */
#define EVENT_SE_VIEWING_PATTERN_UPDATED           (0x02)

typedef struct _SE_CLIENT_PARAMS
{
    UBYTE name[MAX_CLIENT_NAME_LENGTH];
    SE_CALLBACKFUNC callback;
}SE_CLIENT_PARAMS;


_PUBLIC_ void 
    SEINIT_InitSe(void);

_PUBLIC_ SESTATUS
    SEINIT_AddClient (SE_CLIENT_PARAMS *client_params,
            SE_CLIENT_HANDLE *handle);

_PUBLIC_ SESTATUS 
    SEINIT_RemoveClient (SE_CLIENT_HANDLE handle);

_PUBLIC_ SESTATUS 
    SEINIT_NotifyClient(SE_CLIENT_HANDLE handle, SEULONG event,
        void *payload);
#endif
