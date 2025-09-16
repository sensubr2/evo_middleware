/*****************************************************************************
*  Copyright (c) 2005  : NDS - News Digital Systems
*  
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*  
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*  
*  Project Name        : 
*  Task/Module Name    : 
*  File Name           : stubs_def.h
*  Author              : Aharon Mazor 
*  Originated          : 2/13/2007 9:21:08 AM
*  
*  Description         : Stubs definitions
*                      : 
*                      : 
*  
******************************************************************************
\*****************************************************************************/
#ifndef _STUBS_DEF_H_
#define _STUBS_DEF_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#ifndef XCA_HANDLE_TYPE
	/* From  \xpsched\inc\xca.h */
	typedef struct _ca_handle_type
	{
	   XUSHORT ca_info_length;
	   XUCHAR ca_info[XCA_SERV_DATA_MAX_LEN];
	} XCA_HANDLE_TYPE;
#endif

#ifndef XNOTIFY
	/* From  \xtvser\series\inc\xvod_p.h */
	typedef XMSG	XNOTIFY;
#endif

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

#endif /* _STUBS_DEF_H_ */



