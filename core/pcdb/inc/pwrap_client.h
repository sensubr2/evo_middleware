/****************************************************************************
*           Copyright (c) 2009       : NDS - News Digital Systems             					*
*                                                                             								*
*            P R O P R I E T A R Y       C O N F I D E N T I A L              						*
*****************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       				*
* without whose prior written permission its contents must not be published,  				*
* adapted or reproduced in any form or disclosed or issued to any third party.			*
*****************************************************************************
*                                                                             								*
*  Project Name        :  PCDB                                           						       *
*  Task/Module Name    :  							                        				*
*  File Name           :  PWRAP_client.h                                            				       *
*  Author              :  Sahana Vadwa                                     							*
*  Originated          :                                                      								*
*                                                                             								*
*  Description         :  								                  					*
*                      :                                                      								*
*                                                                             								*
****************************************************************************/

#ifndef _PCDB_WRAP_CLIENT_H_
#define _PCDB_WRAP_CLIENT_H_

#include "xtvtypes.h"

/****************************************** DVR CLIENT ******************************************/

void PCDB_InitXClientModule(void);

extern XSTATUS (*PCDB_WRAP_CLIENT_Add)(_in_ XUCHAR * client_name,	_out_ XCLIENT_ID *pClient_id);

extern XSTATUS (*PCDB_WRAP_CLIENT_Delete)(_in_ XCLIENT_ID client_id);

extern XSTATUS (*PCDB_WRAP_CLIENT_Open)(_in_ XCLIENT_ID client_id,
							_in_ XCLIENT_NOTIFY_TYPE notify_type,
							_in_ XCLIENT_notifyFUNC func);

extern XSTATUS (*PCDB_WRAP_CLIENT_Close)(_in_ XCLIENT_ID client_id);

extern XSTATUS (*PCDB_WRAP_CLIENT_Lock)(void);

extern XSTATUS (*PCDB_WRAP_CLIENT_Unlock)(void);

extern XSTATUS (*PCDB_WRAP_CLIENT_IsOpen)(_in_ XCLIENT_ID client_id,
							   _out_ XBOOL* pIsOpen);

extern XSTATUS (*PCDB_WRAP_CLIENT_FindByName)(_in_ XUCHAR * client_name,
									_out_ XCLIENT_ID *pClient_id);

extern XSTATUS (*PCDB_WRAP_CLIENT_SetPropNumber)(_in_ XCLIENT_ID     client_id,
			_in_ XCLIENT_PROP prop_num,
			_in_ XULONG         val);

extern XSTATUS (*PCDB_WRAP_CLIENT_SetPropString)(_in_ XCLIENT_ID     client_id,
			_in_ XCLIENT_PROP prop_num,
			_in_ XUCHAR			*str);

extern XSTATUS (*PCDB_WRAP_CLIENT_SetPropData)(_in_ XCLIENT_ID     client_id,
			_in_ XCLIENT_PROP prop_num,
			_in_ XCDATA        *pData);

extern XSTATUS (*PCDB_WRAP_CLIENT_GetPropNumber)(_in_  XCLIENT_ID     client_id,
            _in_  XCLIENT_PROP prop_num,
            _out_ XULONG         *pVal);

extern XSTATUS (*PCDB_WRAP_CLIENT_GetPropString)(_in_ XCLIENT_ID     client_id,
            _in_ XCLIENT_PROP prop_num,
            _out_ XUCHAR         *pStr);

extern XSTATUS (*PCDB_WRAP_CLIENT_GetPropData)(_in_  XCLIENT_ID     client_id,
            _in_  XCLIENT_PROP prop_num,
            _out_ XDATA          *pData);

extern XSTATUS (*PCDB_WRAP_CLIENT_GetPropertyInfo) (_in_ XCLIENT_PROP prop_num,
			_out_ XUSHORT *pNum_items,
			_out_ XPROP_TYPE *pProp_type);


#endif

