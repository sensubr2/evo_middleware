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
*  Project Name        :  PSCLITE                                           *
*  Task/Module Name    :  Client module wrapper for Zapper Box                *
*  File Name           :  Pclientwrapper.c                                            *
*  Author              :  Pranay Jain                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  This Module provides the XTV functionality for zapper boxes.                *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. ClearCase for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.30.1.15  $$Author:   pranayJ  $$Date:   Aug 13 2009 14:26:02  $ *
*                                                                             *
******************************************************************************/

#include "x37_client.h"

#include "p37_client.h"


XSTATUS XCLIENT_Add(_in_ XUCHAR * client_name,
		_out_ XCLIENT_ID *pClient_id)
{
 	return PCLIENT_Add(client_name,pClient_id);
}

XSTATUS XCLIENT_Delete(_in_ XCLIENT_ID client_id)
{
   return PCLIENT_Delete(client_id);
}

XSTATUS XCLIENT_FindByName(_in_ XUCHAR * client_name,
				   _out_ XCLIENT_ID *pClient_id)
{
   return PCLIENT_FindByName(client_name,pClient_id);
}

XSTATUS XCLIENT_Open(_in_ XCLIENT_ID client_id,
		_in_ XCLIENT_NOTIFY_TYPE notify_type,
		_in_ XCLIENT_notifyFUNC func)
{
  return PCLIENT_Open(client_id,notify_type,func);
}

XSTATUS XCLIENT_Close(_in_ XCLIENT_ID client_id)
{ 
  return PCLIENT_Close(client_id);
}

XSTATUS XCLIENT_IsOpen(_in_ XCLIENT_ID client_id,
							   _out_ XBOOL* pIsOpen)
{
  return PCLIENT_IsOpen(client_id, pIsOpen);
}

XSTATUS XCLIENT_SetPropNumber(_in_ XCLIENT_ID     client_id,
		_in_ XCLIENT_PROP prop_num,
		_in_ XULONG         val)
{
  return PCLIENT_SetPropNumber(client_id,prop_num,val);
}

XSTATUS XCLIENT_GetPropNumber(_in_  XCLIENT_ID     client_id,
            _in_  XCLIENT_PROP prop_num,
            _out_ XULONG         *pVal)
{
  return PCLIENT_GetPropNumber(client_id,prop_num,pVal);
}

XSTATUS XCLIENT_SetPropString( _in_ XCLIENT_ID     client_id,
            _in_ XCLIENT_PROP  prop_num,
            _in_ XUCHAR         *str)
{
  return PCLIENT_SetPropString(client_id,prop_num,str);
}

XSTATUS XCLIENT_GetPropString(_in_ XCLIENT_ID     client_id,
            _in_ XCLIENT_PROP prop_num,
            _out_ XUCHAR         *pStr)
{
  return PCLIENT_GetPropString(client_id,prop_num,pStr);
}

XSTATUS XCLIENT_SetPropData( _in_ XCLIENT_ID     client_id,
            _in_ XCLIENT_PROP prop_num,
            _in_ XCDATA         *pData)
{
  return PCLIENT_SetPropData(client_id,prop_num,pData);
}

XSTATUS XCLIENT_GetPropData(_in_  XCLIENT_ID     client_id,
            _in_  XCLIENT_PROP prop_num,
            _out_ XDATA          *pData)
{
  return PCLIENT_GetPropData(client_id,prop_num,pData);
}

XSTATUS XCLIENT_Lock(void)
{
  return PCLIENT_Lock();
}

XSTATUS XCLIENT_Unlock(void)
{
  return PCLIENT_Unlock();
}

XSTATUS XCLIENT_GetPropertyInfo (_in_ XCLIENT_PROP prop_num,
		_out_ XUSHORT *pNum_items,
		_out_ XPROP_TYPE *pProp_type)
{
  return PCLIENT_GetPropertyInfo (prop_num,pNum_items,pProp_type);
}


