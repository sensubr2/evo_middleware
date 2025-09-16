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
#include "xutils_common.h"

/* project include files */
#include "clienttrace.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("CLIENTTRACE", XUTL)
/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PRVFUNC unsigned char CLNTTRC_CompereByKey(_in_ const void * const keyval, 
                                           _in_ const void * const datum);

PRVFUNC unsigned char CLNTTRC_CompereByClient(_in_ const void * const keyval, 
	                                      _in_ const void * const datum);
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

PUBFUNC XSTATUS CLNTTRC_Construct(_in_out_ CLNTTRC * this,
                               _in_ void *buff, 
                               _in_ XUSHORT data_size,
                               _in_ XUSHORT num_of_elements,
                               _in_ CLNTTRC_ClientExit_CB client_exit_cb)
{
    XDEBUG_DEFINE_FUNC(CLNTTRC_Construct)

    BIDRCTLST_ELEMENT *static_list_ptr;
    CLNTTRC_CLIENTREF *clnttrc_data_ptr;

    /*The buffer must be bigger then the internal memeory use*/
    XDEBUG_ASSERT( data_size > (num_of_elements * (sizeof(BIDRCTLST_ELEMENT) + sizeof(CLNTTRC_CLIENTREF))) );
    /*The client data must be divided for all the elements*/
    XDEBUG_ASSERT( ((data_size-(num_of_elements * (sizeof(BIDRCTLST_ELEMENT) + sizeof(CLNTTRC_CLIENTREF))))%num_of_elements) == 0 );

    this->buff=buff;
    this->num_of_elements=num_of_elements;
    this->clnt_exit_cb=client_exit_cb;
    this->client_item_size= (data_size-(this->num_of_elements * (sizeof(BIDRCTLST_ELEMENT) + sizeof(CLNTTRC_CLIENTREF))))/this->num_of_elements;

    static_list_ptr=(BIDRCTLST_ELEMENT*)buff;
    clnttrc_data_ptr=(CLNTTRC_CLIENTREF*)( ((XUCHAR*)buff)+((sizeof(BIDRCTLST_ELEMENT))*this->num_of_elements) );

    BIDRCTLST_Construct(&this->bidrctlst,static_list_ptr,(XUSHORT)(this->num_of_elements),(void*)(clnttrc_data_ptr),(XUSHORT)(sizeof(CLNTTRC_CLIENTREF)*this->num_of_elements));
    
    return CLNTTRC_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS CLNTTRC_AddClient(_in_out_ CLNTTRC * this,
                                  _in_ XUSHORT key,
                                  _in_ XCLIENT_ID client_id)
{
    XDEBUG_DEFINE_FUNC(CLNTTRC_AddClient)

    XSTATUS stat = XSTATUS_OK;
    XULONG handle;
    CLNTTRC_CLIENTREF client_ref;

    stat= BIDRCTLST_Add(&this->bidrctlst,&client_ref,sizeof(CLNTTRC_CLIENTREF),XFALSE,&handle);
    
	if (stat == XSTATUS_OK)
	{
		/*Set the element structure*/
		client_ref.key=key;
		client_ref.client_id=client_id;
		/*The handle will be our index because we are not using the override option*/
		client_ref.data=(void*)( ((XUCHAR*)this->buff)+(((sizeof(BIDRCTLST_ELEMENT) + sizeof(CLNTTRC_CLIENTREF))* (XUSHORT)this->num_of_elements)+(this->client_item_size * (XUSHORT)handle)) );
		/*Insert the data to the list*/
		stat = BIDRCTLST_Set(&this->bidrctlst,handle,sizeof(CLNTTRC_CLIENTREF),&client_ref);
	}

    return stat;
}

/*===========================================================================*/
PUBFUNC void * CLNTTRC_GetKeyRef(_in_out_ CLNTTRC * this,
                                 _in_ XUSHORT key)
{
    XDEBUG_DEFINE_FUNC(CLNTTRC_GetKeyRef)

    XULONG handle;
    CLNTTRC_CLIENTREF *client_ref;

    client_ref=BIDRCTLST_Find(&this->bidrctlst,BIDRCTLST_NEW,&key,CLNTTRC_CompereByKey,&handle);

    return client_ref->data;
}

/*===========================================================================*/
PUBFUNC void CLNTTRC_ClientExit(_in_out_ CLNTTRC * this,
                                _in_ XCLIENT_ID client_id)
{
    XDEBUG_DEFINE_FUNC(CLNTTRC_ClientExit)

    XULONG handle;
    CLNTTRC_CLIENTREF *client_ref;

    client_ref=BIDRCTLST_Find(&this->bidrctlst,BIDRCTLST_NEW,&client_id,CLNTTRC_CompereByClient,&handle);

    if( client_ref == XNULL )
	return;
    this->clnt_exit_cb(client_ref->data);
}

/*===========================================================================*/
PRVFUNC unsigned char CLNTTRC_CompereByKey(_in_ const void * const keyval, 
                                           _in_ const void * const datum)
{
    XDEBUG_DEFINE_FUNC(CLNTTRC_CompereByKey)

    return ( (((CLNTTRC_CLIENTREF*)datum)->key) == *((XUSHORT*)keyval) );
}

/*===========================================================================*/
PRVFUNC unsigned char CLNTTRC_CompereByClient(_in_ const void * const keyval, 
                                           _in_ const void * const datum)
{
    XDEBUG_DEFINE_FUNC(CLNTTRC_CompereByKey)

    return ( (((CLNTTRC_CLIENTREF*)datum)->client_id) == *((XCLIENT_ID*)keyval) );
}


