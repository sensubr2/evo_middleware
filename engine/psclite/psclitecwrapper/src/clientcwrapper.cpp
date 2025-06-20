/*****************************************************************************
*  Copyright (c) 2004-2005  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  EPGServices
*  Task/Module Name    :  EPGServices
*  File Name           :  ClientCWrapper.cpp
*  Author              :  ibriskma
*  Originated          :  2005/02/21 15:47:00 GMT
*
******************************************************************************/

extern "C" {
#include "xtv1_037.h"
#include "p37_client.h"
}
#include "client.hpp"

/*===========================================================================*/
PUBFUNC XSTATUS PCLIENT_Add(_in_ XUCHAR * client_name,
		_out_ XCLIENT_ID *pClient_id)
/*!<
  \Description: Add a new client to the clients DB.
    NOTE: if this function is called again with the same client name it will
    return the existing client id
  \Parameters:
      \- client_name	: IN   client unique name
      \- pClient_id	: OUT  the new client id
  \Returns:
      XSTATUS_OK             	upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/
{
 return tClientDBTable::Instance()->AddClient((char *)client_name, pClient_id);

}

/*===========================================================================*/
PUBFUNC XSTATUS PCLIENT_Delete(_in_ XCLIENT_ID client_id)
/*!<
  \Description: Delete a client from the clients DB.
    NOTE: This will also cleanup all resources associated with the client.
  \Parameters:
      \- client_id	: IN  client id
  \Returns:
      XSTATUS_OK             	upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/
{
/*
  return tClientDBTable::Instance()->DeleteRecord((unsigned short)client_id);
  */
   return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS PCLIENT_FindByName(_in_ XUCHAR * client_name,
				   _out_ XCLIENT_ID *pClient_id)
/*!<
  \Description: Find a client in the clients DB.
  \Parameters:
      \- client_name	: IN   client unique name
      \- pClient_id	: OUT  the new client id
  \Returns:
      XSTATUS_OK             	upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/
{

  return tClientDBTable::Instance()->FindByName((char *)client_name, pClient_id);

}

/*===========================================================================*/
PUBFUNC XSTATUS PCLIENT_Open(_in_ XCLIENT_ID client_id,
		_in_ XCLIENT_NOTIFY_TYPE notify_type,
		_in_ XCLIENT_notifyFUNC func)
/*!<
  \Description: Open a client session.
    NOTE: if this function is called with the same client id twice it will return an error.
  \Parameters:
      \- client_id	: IN  client id
      \- notify_type	: IN   The type of event notifications to the client.
      \- func		: IN   The client notify function, if notify_type is E_XCLIENT_NOTIFY_TYPE_FUNCTION.
  \Returns:
      XSTATUS_OK             	upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/
{

  return tClientDBTable::Instance()->OpenClient(client_id, notify_type, func);
}
/*===========================================================================*/
PUBFUNC XSTATUS PCLIENT_Close(_in_ XCLIENT_ID client_id)
/*!<
  \Description: Close the client session.
    NOTE: This call will also cleanup XTV resources associated with the client (e.g. catalog handles).
  \Parameters:
      \- client_id	: IN   client id
  \Returns:
      XSTATUS_OK             	upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/
{ 

  return tClientDBTable::Instance()->CloseClient(client_id);
}

/*===========================================================================*/
PUBFUNC XSTATUS PCLIENT_IsOpen(_in_ XCLIENT_ID client_id,
							   _out_ XBOOL* pIsOpen)
/*!<
  \Description: Check if the client is currently opened.
  \Parameters:
      \- client_id	: IN   client id
      \- pIsOpen	: OUT XTRUE if the client is opened, XFALSE if not
  \Returns:
      XSTATUS_OK             	upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/
{

  bool isOpen = XFALSE;
  
  XSTATUS stat = tClientDBTable::Instance()->IsClientOpen(client_id, &isOpen);
  *pIsOpen = (isOpen ? XTRUE : XFALSE);
  return stat;
  
  
}

/*===========================================================================*/
PUBFUNC XSTATUS PCLIENT_SetPropNumber(_in_ XCLIENT_ID     client_id,
		_in_ XCLIENT_PROP prop_num,
		_in_ XULONG         val)
/*!<
  \Description: Set a number property for the client.
  \Parameters:
      \- client_id	: IN   client id
      \- prop_num	: IN   property number
      \- val		: IN   new value for the property
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/
{

  return tClientDBTable::Instance()->SetPropNumber(client_id, prop_num, val);

}

/*===========================================================================*/
PUBFUNC XSTATUS PCLIENT_GetPropNumber(_in_  XCLIENT_ID     client_id,
            _in_  XCLIENT_PROP prop_num,
            _out_ XULONG         *pVal)
/*!<
  \Description: Get a number property for the client.
  \Parameters:
      \- client_id : IN   client id
      \- prop_num : IN   property number
      \- pVal : OUT  property value
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/
{

  return tClientDBTable::Instance()->GetPropNumber(client_id, prop_num, pVal);

}

/*===========================================================================*/
PUBFUNC XSTATUS PCLIENT_SetPropString( _in_ XCLIENT_ID     client_id,
            _in_ XCLIENT_PROP  prop_num,
            _in_ XUCHAR         *str)
/*!<
  \Description: Set a string property for the client.
  \Parameters:
      \- client_id : IN   client id
      \- prop_num : IN   property number
      \- str        : IN   new value for the property
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/
{

  return tClientDBTable::Instance()->SetPropString(client_id, prop_num, str);

}

/*===========================================================================*/
PUBFUNC XSTATUS PCLIENT_GetPropString(_in_ XCLIENT_ID     client_id,
            _in_ XCLIENT_PROP prop_num,
            _out_ XUCHAR         *pStr)
/*!<
  \Description: Get a string property for the client.
  \Parameters:
      \- client_id : IN   client id
      \- prop_num : IN   property number
      \- pStr        : OUT  property value
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/
{

  return tClientDBTable::Instance()->GetPropString(client_id, prop_num, pStr);

}

/*===========================================================================*/
PUBFUNC XSTATUS PCLIENT_SetPropData( _in_ XCLIENT_ID     client_id,
            _in_ XCLIENT_PROP prop_num,
            _in_ XCDATA         *pData)
/*!<
  \Description: Set a data property for the client.
  \Parameters:
      \- client_id : IN   client id
      \- prop_num : IN   property number
      \- pData      : IN   new value for the property
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/
{

  if (!pData)
    return XSTATUS_PARAM_ERROR;

  return tClientDBTable::Instance()->SetPropData(client_id, prop_num, pData->data, pData->length);
  
}

/*===========================================================================*/
PUBFUNC XSTATUS PCLIENT_GetPropData(_in_  XCLIENT_ID     client_id,
            _in_  XCLIENT_PROP prop_num,
            _out_ XDATA          *pData)
/*!<
  \Description: Get a data property for the client.
  \Parameters:
      \- client_id : IN   client id
      \- prop_num : IN   property number
      \- pData      : OUT  property value
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/
{

  return tClientDBTable::Instance()->GetPropData(client_id, prop_num, pData->data, pData->length);

}

/*===========================================================================*/
PUBFUNC XSTATUS PCLIENT_Lock(void)
/*!<
  \Description: Locks the clients DB (prevents other threads from accessing the DB).
  \Parameters:
      \- void :
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/
{
/*
  return tClientDBTable::Instance()->Lock();
  */
  return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS PCLIENT_Unlock(void)
/*!<
  \Description: Unlocks the clients DB (allows other threads to access the DB).
  \Parameters:
      \- void :
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/
{
/*
  return tClientDBTable::Instance()->Unlock();  
  */
  return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS PCLIENT_GetPropertyInfo (_in_ XCLIENT_PROP prop_num,
		_out_ XUSHORT *pNum_items,
		_out_ XPROP_TYPE *pProp_type)
/*!<
  \Description: Return the size and type of a specific property.
  \Parameters:
      \- prop_num    : IN   The property for which information is requested
      \- pNum_items  : OUT  Number of items the property contains
	NOTE: for regular numeric properties the number will be one,
	for array properties the number will be the maximal allocated number of array elements and the type will be numeric,
	for string properties the number will be the maximal allocated number of characters in the string.
      \- pProp_type  : OUT  type of property.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/
{
/*
  return tClientDBTable::Instance()->GetPropertyInfo(prop_num, pNum_items, pProp_type);
  */
  return XSTATUS_OK;
}

PUBFUNC XSTATUS PCLIENT_NotifyEvent(_in_ XUSHORT event,
                                    _in_ XULONG id,
                                    _in_ XULONG msg_param,
                                    _in_ XULONG clientId)
{

    return tClientDBTable::Instance()->NotifyEvent(event,id,msg_param,clientId);
}

