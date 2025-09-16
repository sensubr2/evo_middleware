/*****************************************************************************\
  Copyright (C) 2006  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xdebug_ng.h"

/* project include files */
#include "xpushoglue.h"
#ifdef XPUSH_CONFIG_XPUSHOGLUE
#include "xpushcommon_common.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE(__FILE__, XPSH)
#define XPUSHOGLUE_MAX_SIGNUP_HANDLES XSIGNUP_DB_MAX_INDEXES

typedef struct _XPUSHOGLUE
{
    CLNTTRC xpush_client_trace;
}XPUSHOGLUE;

typedef struct _XSIGNUP_CLIENT_RESOURCE
{
    XSIGNUP_LIST_HANDLE list_handle[XPUSHOGLUE_MAX_SIGNUP_HANDLES];
    XBOOL is_db_locked;
}XSIGNUP_CLIENT_RESOURCE;


/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*hard coded client and key for xpush client trace in one epg platform! this need to be changed in future to a generic mechanism*/
#define XSIGNUP_HARDCODED_SINGLE_CLIENT 0x77 
#define XSIGNUP_HARDCODED_KEY 0x77

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static XPUSHOGLUE xpushoglue,*this;

/*Allocate a memory for xpush client trace*/
static XUCHAR xpush_client_trace_buffer[( CLNTTRC_INTERNAL_ITEM_SIZE + sizeof(XSIGNUP_CLIENT_RESOURCE) )*XPUSH_NUMBER_OF_TRACED_CLIENTS];

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PRVFUNC void XPUSHOGLUE_ClientExit(void *key_ref);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
PUBFUNC XSTATUS XPUSHOGLUE_Init ( void)
{
    XDEBUG_DEFINE_FUNC(XPUSHOGLUE_Init)
    XSTATUS stat;
    XSIGNUP_CLIENT_RESOURCE *client_resource;
    int i;

	XDEBUG_APIENTER_0(0u, "(void)");
    /*Constaruct XPUSHOGLUE*/
    this=&xpushoglue;

    stat=CLNTTRC_Construct(&this->xpush_client_trace,
                           (void*)xpush_client_trace_buffer,sizeof(xpush_client_trace_buffer),
                           XPUSH_NUMBER_OF_TRACED_CLIENTS,
                           XPUSHOGLUE_ClientExit);

    if (stat==X_OK){
        /*This is been set to hardcoded values!
        In future this call need to move to a function that generate a unique key for every client 
        (the client will probably need to add the key to the open function!)*/
        stat=CLNTTRC_AddClient(&this->xpush_client_trace,
                                  XSIGNUP_HARDCODED_KEY,
                                  XSIGNUP_HARDCODED_SINGLE_CLIENT);
    }
    /*This should move to the same place as CLNTTRC_AddClient()*/
    if (stat==X_OK){
        client_resource = (XSIGNUP_CLIENT_RESOURCE*) ( CLNTTRC_GetKeyRef(&this->xpush_client_trace,
                             XSIGNUP_HARDCODED_KEY) );
        /*Set the client resource structure*/
        client_resource->is_db_locked=XFALSE;
        for(i=0;i<XPUSHOGLUE_MAX_SIGNUP_HANDLES;i++)
        {
            client_resource->list_handle[i]=XSIGNUP_LIST_ILLEGAL;
        }
    }

	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", X_OK);
    return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XPUSHOGLUE_Open ( _out_ XSIGNUP_LIST_HANDLE *signup_list_handle, _in_ XSTRING app_name)
{
	XDEBUG_DEFINE_FUNC(XPUSHOGLUE_Open)
    XSTATUS stat;
    XSIGNUP_CLIENT_RESOURCE *client_resource;
    int i;

	XDEBUG_APIENTER_1(0u, "(XSTRING:%s)", app_name);
	XDEBUG_LOW_REPORT_0(0u, "open xpush view");

    stat = XSIGNUP_Open ( signup_list_handle,app_name);

    if(stat==X_OK)
    {
        client_resource = (XSIGNUP_CLIENT_RESOURCE*) ( CLNTTRC_GetKeyRef(&this->xpush_client_trace,
                                 XSIGNUP_HARDCODED_KEY) );
        i=0;
        while( (client_resource->list_handle[i] != XSIGNUP_LIST_ILLEGAL) && (i <XPUSHOGLUE_MAX_SIGNUP_HANDLES) )
        {
            i++;
        }
        XPUSH_ASSERT (i <XPUSHOGLUE_MAX_SIGNUP_HANDLES); /* we have to keep all the handles otherwise there is a corruption somewhere!*/
        if( i <XPUSHOGLUE_MAX_SIGNUP_HANDLES)
        {
            client_resource->list_handle[i]=*signup_list_handle;
        }
    }

	XDEBUG_APIEXIT_2(0u, "(XSTATUS:%d) _out_:(XSIGNUP_LIST_HANDLE*:0x%x)", stat, *signup_list_handle);
    return stat;
}
/*!<
  \Description: just call to XSIGNUP_Open with the same parameters
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS XPUSHOGLUE_Close ( _in_ XSIGNUP_LIST_HANDLE signup_list_handle)
{
    
	XDEBUG_DEFINE_FUNC(XPUSHOGLUE_Close)
    XSTATUS stat;
    XSIGNUP_CLIENT_RESOURCE *client_resource;
    int i; 

	XDEBUG_APIENTER_1(0u, "(XSIGNUP_LIST_HANDLE:0x%x)", signup_list_handle);
	XDEBUG_LOW_REPORT_0(0u, "close xpush view");

    stat = XSIGNUP_Close ( signup_list_handle);

    if(stat==X_OK)
    {
        client_resource = (XSIGNUP_CLIENT_RESOURCE*) ( CLNTTRC_GetKeyRef(&this->xpush_client_trace,
                                 XSIGNUP_HARDCODED_KEY) );
        i=0;
        while( (client_resource->list_handle[i] != signup_list_handle) && (i <XPUSHOGLUE_MAX_SIGNUP_HANDLES) )
        {
            i++;
        }
        XPUSH_ASSERT (i <XPUSHOGLUE_MAX_SIGNUP_HANDLES); /* we have to keep all the handles otherwise there is a corruption somewhere!*/
        if( i <XPUSHOGLUE_MAX_SIGNUP_HANDLES)
        {
            client_resource->list_handle[i]=XSIGNUP_LIST_ILLEGAL;
        }
    }

	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);
    return stat;
}
/*!<
  \Description: just call to XSIGNUP_Close with the same parameters
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS XPUSHOGLUE_LockDB (_in_ XSIGNUP_LIST_HANDLE signup_list_handle)
{
    
	XDEBUG_DEFINE_FUNC(XPUSHOGLUE_LockDB)
    XSTATUS stat;
    XSIGNUP_CLIENT_RESOURCE *client_resource;
    //int i; 

	XDEBUG_APIENTER_1(0u, "(XSIGNUP_LIST_HANDLE:0x%x)", signup_list_handle);
    stat = XSIGNUP_LockDB ( signup_list_handle);

    if(stat==X_OK)
    {
    client_resource = (XSIGNUP_CLIENT_RESOURCE*) ( CLNTTRC_GetKeyRef(&this->xpush_client_trace,
                             XSIGNUP_HARDCODED_KEY) );
    client_resource->is_db_locked=XTRUE;
    }

	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);
    return stat;
}

/*!<
  \Description: just call to XSIGNUP_LockDB with the same parameters
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS XPUSHOGLUE_UnlockDB (_in_ XSIGNUP_LIST_HANDLE signup_list_handle)
{
    
	XDEBUG_DEFINE_FUNC(XPUSHOGLUE_UnlockDB)
    XSTATUS stat;
    XSIGNUP_CLIENT_RESOURCE *client_resource;
    //int i; 

	XDEBUG_APIENTER_1(0u, "(XSIGNUP_LIST_HANDLE:0x%x)", signup_list_handle);
    stat = XSIGNUP_UnlockDB ( signup_list_handle);

    if(stat==X_OK)
    {
    client_resource = (XSIGNUP_CLIENT_RESOURCE*) ( CLNTTRC_GetKeyRef(&this->xpush_client_trace,
                             XSIGNUP_HARDCODED_KEY) );
    client_resource->is_db_locked=XFALSE;
    }

	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);
    return stat;
}

/*===========================================================================*/
PUBFUNC void XPUSHOGLUE_AppExit(void)
{
    XDEBUG_DEFINE_FUNC(XPUSHOGLUE_AppExit)	XSIGNUP_CLIENT_RESOURCE *client_resource;
#ifdef XPUSH_CONFIG_DEBUG_ON
	int i=0;
#endif /*XPUSH_CONFIG_DEBUG_ON*/

	XDEBUG_APIENTER_0(0u, "(void)");
    XDEBUG_LOW_REPORT_0(0u, "Got application Exit- will close xpush view!!!");

    if (this == 0)
        return;
    
	client_resource = (XSIGNUP_CLIENT_RESOURCE*) ( CLNTTRC_GetKeyRef(&this->xpush_client_trace,
                             XSIGNUP_HARDCODED_KEY) );


	if (client_resource->is_db_locked==XTRUE){
		XDEBUG_LOW_REPORT_0(0u, "client is locked\n");
	}
	else {
		XDEBUG_LOW_REPORT_0(0u, "client isn't locked\n");
	}

#ifdef XPUSH_CONFIG_DEBUG_ON
    while (i <XPUSHOGLUE_MAX_SIGNUP_HANDLES)
    {
        XDEBUG_LOW_REPORT_2(0u, "%d:[0x%x]\n",i,client_resource->list_handle[i] ); 
		i++;
    }
#endif /*XPUSH_CONFIG_DEBUG_ON*/

    /*Should be changed in the future from hard coded client to a general mechanism*/
    CLNTTRC_ClientExit(&this->xpush_client_trace,XSIGNUP_HARDCODED_SINGLE_CLIENT);
	XDEBUG_APIEXIT_0(0u, "(void)");
}

/*===========================================================================*/
/*a callback function that returned the client resource object for the exited client*/
PRVFUNC void XPUSHOGLUE_ClientExit(void *key_ref)
{
    XDEBUG_DEFINE_FUNC(XPUSHOGLUE_ClientExit)
    int i;
    XSTATUS stat=X_OK;	
    XSIGNUP_CLIENT_RESOURCE *client_resource=(XSIGNUP_CLIENT_RESOURCE*)key_ref;

    for(i=0;i<XPUSHOGLUE_MAX_SIGNUP_HANDLES;i++)
    {
        if( client_resource->list_handle[i] !=XSIGNUP_LIST_ILLEGAL)
        {
            if(client_resource->is_db_locked == XTRUE)
            {
	            if (stat==X_OK)
                {
		            XPUSHOGLUE_UnlockDB (client_resource->list_handle[i]);
                    client_resource->is_db_locked = XFALSE;
	            }
            }
            stat=XSIGNUP_Close(client_resource->list_handle[i]);
            XDEBUG_LOW_REPORT_2(0u, "Close the app handle:%d , status:%d",client_resource->list_handle[i],stat);
            client_resource->list_handle[i]=XSIGNUP_LIST_ILLEGAL;/*set it back again*/
        }
    }

}

#endif /* XPUSH_CONFIG_XPUSHOGLUE */
