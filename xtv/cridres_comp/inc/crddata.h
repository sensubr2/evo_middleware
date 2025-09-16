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
*  Project Name        : XPUSH for Sky
*  Task/Module Name    : 
*  File Name           : crddata.h
*  Author              : Nitzachon Azani
*  Originated          : 1/16/2006
*  
*  Description         : handle the CRID data as found in the bDom document under CRID
*                      : The object gives the attribute and then parse the data accordingly
*                      : 
*  
******************************************************************************
*  
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  Revision: 1.0 $$Author: nazani $$Date: 9/26/2005 10:08:47 PM $
*  
******************************************************************************/

/*****************************************************************************
*                                     VSS                                    *
******************************************************************************
*$Archive: C:\Program Files\Microsoft Visual Studio\Common\MSDev98\Macros $ $Author: nazani $
*$Date: 9/26/2005 10:08:47 PM $ $Modtime: $
*$Revision: 1.0 $ $Workfile: $
*$History:  $ 	File history, VSS format
\*****************************************************************************/
#ifndef _CRDDATA_H_
#define _CRDDATA_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xdebug.h"

/* project include files */
#include "cridres.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define CRDDATA_MAX_ATTRIBUTES 2

typedef enum _E_CRDDATA_STATUS
{
    dummy /*if we add a return value we add it here*/
}E_CRDDATA_STATUS;

typedef struct _CRDDATA
{
    XUCHAR *attribute_list[CRDDATA_MAX_ATTRIBUTES];
    int current_att;
}CRDDATA;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PUBFUNC XSTATUS CRDDATA_Construct( _in_out_ CRDDATA *this);

PUBFUNC XBOOL CRDDATA_GetFirstAtt (_in_out_ CRDDATA *this,
                                     _out_ XUCHAR **att);

PUBFUNC XBOOL CRDDATA_GetNextAtt (_in_out_ CRDDATA *this,
                                     _out_ XUCHAR **att);

PUBFUNC XSTATUS CRDDATA_GetInfo (_in_out_ CRDDATA *this,
                                 _in_ XDATA *data,
                                 _out_ XRESOLVE_INFO *info);

PUBFUNC XBOOL CRDDATA_IsValid (_in_out_ CRDDATA *this,
                               _in_ XRESOLVE_INFO *info);

PUBFUNC XSTATUS CRDDATA_ClearData (_in_out_ CRDDATA *this,
                                   _out_ XRESOLVE_INFO *info);



#endif /* _CRDDATA_H_ */

