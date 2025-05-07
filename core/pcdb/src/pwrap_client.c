/******************************************************************************
*           Copyright (c) 2009       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.		  *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  PCDB                                           	  *
*  Task/Module Name    :  Client module wrapper for DVR Lite Box/ Zapper Box  *
*  File Name           :  pwrap_client.c                                      *
*  Author              :  Sahana Vadwa                                     	  *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  This Module defines the DVRLite wrapper client      *
*                         interface exposed to XTV                            *
*                      :                                                      *
*                                                                             *
****************************************************************************/

/* XTV specific headers */
#include "xtv1_037.h"
#include "xtvtypes.h"
#include "x37_client.h"
#include "xdebug_ng.h"
#include "pcdb.h"

/*PSCLite Specific Headers*/
#include "p37_client.h"
#include "pwrap_client.h"

XDEBUG_DEFINE_FILE("pwrap_client.c", PCDB);

#ifdef XTVSER_FEATURE_LIVE_DB_SUPPORT
/************************************************************************************************/

void PCDB_InitPClientModule(void)
{
	XDEBUG_DEFINE_FUNC(PCDB_InitPClientModule)

	PCDB_WRAP_CLIENT_Add = PCLIENT_Add;
    PCDB_WRAP_CLIENT_Delete = PCLIENT_Delete;
    PCDB_WRAP_CLIENT_FindByName = PCLIENT_FindByName;
    PCDB_WRAP_CLIENT_Open = PCLIENT_Open;
    PCDB_WRAP_CLIENT_Close = PCLIENT_Close;
    PCDB_WRAP_CLIENT_IsOpen = PCLIENT_IsOpen;
    PCDB_WRAP_CLIENT_SetPropNumber = PCLIENT_SetPropNumber;
    PCDB_WRAP_CLIENT_GetPropNumber = PCLIENT_GetPropNumber;
    PCDB_WRAP_CLIENT_SetPropString = PCLIENT_SetPropString;
    PCDB_WRAP_CLIENT_GetPropString = PCLIENT_GetPropString;
    PCDB_WRAP_CLIENT_SetPropData = PCLIENT_SetPropData;
    PCDB_WRAP_CLIENT_GetPropData = PCLIENT_GetPropData;
    PCDB_WRAP_CLIENT_Lock = PCLIENT_Lock;
    PCDB_WRAP_CLIENT_Unlock = PCLIENT_Unlock;
    PCDB_WRAP_CLIENT_GetPropertyInfo = PCLIENT_GetPropertyInfo;

	}
#endif
/************************************************************************************************/
	 
XSTATUS (*PCDB_WRAP_CLIENT_Add)(_in_ XUCHAR * client_name,	_out_ XCLIENT_ID *pClient_id);

XSTATUS (*PCDB_WRAP_CLIENT_Delete)(_in_ XCLIENT_ID client_id);

XSTATUS (*PCDB_WRAP_CLIENT_Open)(_in_ XCLIENT_ID client_id,
							_in_ XCLIENT_NOTIFY_TYPE notify_type,
							_in_ XCLIENT_notifyFUNC func);

XSTATUS (*PCDB_WRAP_CLIENT_Close)(_in_ XCLIENT_ID client_id);

XSTATUS (*PCDB_WRAP_CLIENT_Lock)(void);

XSTATUS (*PCDB_WRAP_CLIENT_Unlock)(void);

XSTATUS (*PCDB_WRAP_CLIENT_IsOpen)(_in_ XCLIENT_ID client_id,
							   _out_ XBOOL* pIsOpen);

XSTATUS (*PCDB_WRAP_CLIENT_FindByName)(_in_ XUCHAR * client_name,
									_out_ XCLIENT_ID *pClient_id);

XSTATUS (*PCDB_WRAP_CLIENT_SetPropNumber)(_in_ XCLIENT_ID     client_id,
			_in_ XCLIENT_PROP prop_num,
			_in_ XULONG         val);

XSTATUS (*PCDB_WRAP_CLIENT_SetPropString)(_in_ XCLIENT_ID     client_id,
			_in_ XCLIENT_PROP prop_num,
			_in_ XUCHAR			*str);

XSTATUS (*PCDB_WRAP_CLIENT_SetPropData)(_in_ XCLIENT_ID     client_id,
			_in_ XCLIENT_PROP prop_num,
			_in_ XCDATA        *pData);

XSTATUS (*PCDB_WRAP_CLIENT_GetPropNumber)(_in_  XCLIENT_ID     client_id,
            _in_  XCLIENT_PROP prop_num,
            _out_ XULONG         *pVal);

XSTATUS (*PCDB_WRAP_CLIENT_GetPropString)(_in_ XCLIENT_ID     client_id,
            _in_ XCLIENT_PROP prop_num,
            _out_ XUCHAR         *pStr);

XSTATUS (*PCDB_WRAP_CLIENT_GetPropData)(_in_  XCLIENT_ID     client_id,
            _in_  XCLIENT_PROP prop_num,
            _out_ XDATA          *pData);

XSTATUS (*PCDB_WRAP_CLIENT_GetPropertyInfo) (_in_ XCLIENT_PROP prop_num,
			_out_ XUSHORT *pNum_items,
			_out_ XPROP_TYPE *pProp_type);

void PCDB_InitXClientModule(void)
{
	XDEBUG_DEFINE_FUNC(PCDB_InitXClientModule)
	
	PCDB_WRAP_CLIENT_Add = XCLIENT_Add;
    PCDB_WRAP_CLIENT_Delete = XCLIENT_Delete;
    PCDB_WRAP_CLIENT_FindByName = XCLIENT_FindByName;
    PCDB_WRAP_CLIENT_Open = XCLIENT_Open;
    PCDB_WRAP_CLIENT_Close = XCLIENT_Close;
    PCDB_WRAP_CLIENT_IsOpen = XCLIENT_IsOpen;
    PCDB_WRAP_CLIENT_SetPropNumber = XCLIENT_SetPropNumber;
    PCDB_WRAP_CLIENT_GetPropNumber = XCLIENT_GetPropNumber;
    PCDB_WRAP_CLIENT_SetPropString = XCLIENT_SetPropString;
    PCDB_WRAP_CLIENT_GetPropString = XCLIENT_GetPropString;
    PCDB_WRAP_CLIENT_SetPropData = XCLIENT_SetPropData;
    PCDB_WRAP_CLIENT_GetPropData = XCLIENT_GetPropData;
    PCDB_WRAP_CLIENT_Lock = XCLIENT_Lock;
    PCDB_WRAP_CLIENT_Unlock = XCLIENT_Unlock;
    PCDB_WRAP_CLIENT_GetPropertyInfo = XCLIENT_GetPropertyInfo;

}

