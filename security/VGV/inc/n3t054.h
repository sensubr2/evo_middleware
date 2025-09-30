/*****************************************************************************
*  Copyright (c) 2005  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :         VERIFIER
*  Task/Module Name    :         NATIVE CLIENT NOTIFICATION MANAGER
*  File Name           :         n3t054.h
*  Authors             :         Julia Rabinovich
*  Creation Date       :         11/09/2008
*  Description         :         This modules provides native client with 
*                               ability to register for the notifications
*
******************************************************************************/
#ifndef N3T054_H
#define N3T054_H

typedef void (*CB_PFVOID) ( void );

typedef struct  
{
    CB_PFVOID  notify; /* callback function specific for the notification type*/
    void    *param1;
    int     param2;
}NC_NOTIFICATION;


#define X_NC_NP_NOTIFICATON_TYPE      1
#define X_NC_SSF_NOTIFICATON_TYPE     2


int X_NativeClient_Register (int notification_type, 
                             NC_NOTIFICATION *notification, 
                             int notification_num,  
                             int *handle);
/* returned handle will be passed as a parameter in each notification callback */

int X_NativeClient_Unregister (int handle);



#endif
