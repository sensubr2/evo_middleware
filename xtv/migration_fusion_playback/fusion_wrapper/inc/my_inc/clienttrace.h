/*****************************************************************************\
  Copyright (C) 2006  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/
#ifndef _CLIENTTRACE_H_
#define _CLIENTTRACE_H_	

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "bidirect_list.h"
#include "xtv1_037.h"

/* project include files */ 


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define CLNTTRC_INTERNAL_ITEM_SIZE ( (sizeof(BIDRCTLST_ELEMENT)) + (sizeof(CLNTTRC_CLIENTREF)) )

typedef void (*CLNTTRC_ClientExit_CB)(void *key_ref);

typedef struct _CLNTTRC_CLIENTREF
{
    XCLIENT_ID  client_id;
    XULONG key;
    void *data;
}CLNTTRC_CLIENTREF;

typedef struct _CLNTTRC
{
    BIDRCTLST bidrctlst;
    void *buff;
    XUSHORT client_item_size;
    XUSHORT num_of_elements;
    CLNTTRC_ClientExit_CB clnt_exit_cb;
}CLNTTRC;

typedef enum _E_CLNTTRC_STATUS
{
    CLNTTRC_OK,
    CLNTTRC_ERROR/*,
    CLNTTRC_HANDLE_NOT_AVAILABLE*/
}E_CLNTTRC_STATUS;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PUBFUNC XSTATUS CLNTTRC_Construct(_in_out_ CLNTTRC * this,
                               _in_ void *buff, 
                               _in_ XUSHORT data_size,
                               _in_ XUSHORT num_of_elements,
                               _in_ CLNTTRC_ClientExit_CB client_exit_cb);

PUBFUNC XSTATUS CLNTTRC_AddClient(_in_out_ CLNTTRC * this,
                                  _in_ XUSHORT key,
                                  _in_ XCLIENT_ID client_id);

PUBFUNC void * CLNTTRC_GetKeyRef(_in_out_ CLNTTRC * this,
                                 _in_ XUSHORT key);

PUBFUNC void CLNTTRC_ClientExit(_in_out_ CLNTTRC * this,
                                _in_ XCLIENT_ID client_id);

#endif /*_CLIENTTRACE_H_*/

