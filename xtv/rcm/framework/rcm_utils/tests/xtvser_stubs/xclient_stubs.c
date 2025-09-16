/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: 


\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <string.h>

/* project include files */
#include "xtvtypes.h"
#include "xtv1_037.h"
#include "xdebug.h"

/*****************************************************************************\
  \Constants
\*****************************************************************************/

#define XCLIENT_MAX_CLIENT_NUM    30


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef struct XCLIENT_ENTRY_
{
    XUCHAR		clientName[100];
 
}
XCLIENT_ENTRY;


/*****************************************************************************\
  \Variables
\*****************************************************************************/
static XCLIENT_ENTRY ClientEntries[XCLIENT_MAX_CLIENT_NUM];  /* Entries of registered clients. */
static int			 ClientEntriesNum = 0;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Public Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS XCLIENT_Add(_in_  XUCHAR * client_name,
                            _out_ XCLIENT_ID *pClient_id)
{

    XSTATUS stat = X_OK;

    /*search for exist client, if found just return its client id*/
    if (stat == X_OK)
        stat = XCLIENT_FindByName(client_name, pClient_id);


    /*if not found - create new one*/
    if (stat == XCLIENT_ERR_NOT_FOUND) {
		strncpy(ClientEntries[ClientEntriesNum].clientName, client_name, 100); 
		ClientEntriesNum++;
		*pClient_id = ClientEntriesNum;
		stat = X_OK;
    }

    
    return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS XCLIENT_FindByName(_in_ XUCHAR * client_name,
                                   _out_ XCLIENT_ID *pClient_id)
{

    XSTATUS stat = X_OK;
    XLONG i;

    /*search for in whole list*/
    for ( i = 0;i < ClientEntriesNum;i++) {

	 /* if found - exit from the loop */
        if (!strncmp((char *)client_name,(char *)ClientEntries[i].clientName, XCLIENT_MAX_NAME_LEN)) {
           break;
        }
    }

    if (i >= ClientEntriesNum) {
        /*not found*/
        stat = XCLIENT_ERR_NOT_FOUND;
        *pClient_id = XCLIENT_ILLEGAL_ID;
    }
    if (stat == X_OK) {
        /*client found*/
        *pClient_id = i + 1;
	}

    return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS XCLIENT_SendNotification(_in_ XCLIENT_ID from_client_id,
                                         _in_ XCLIENT_ID to_client_id,
                                         _in_ XUSHORT event,
                                         _in_ XULONG identifier,
                                         _in_ XULONG result,
                                         _in_ XCLIENT_NOTIFY_FILTER_DATA* pNotify_filter_data)
{
	/* TBD */
	return X_OK;
}

