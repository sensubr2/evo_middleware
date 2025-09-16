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
*  File Name           : crdstrg.c
*  Author              : Nitzachon Azani
*  Originated          : 9/26/2005
*  
*  Description         : 
*                      : 
*                      : 
*  
******************************************************************************
*  
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  Revision: 1.0 $$Author: nazani $$Date: 9/26/2005 10:07:24 PM $
*  
******************************************************************************/

/*****************************************************************************
*                                     VSS                                    *
******************************************************************************
*$Archive: C:\Program Files\Microsoft Visual Studio\Common\MSDev98\Macros $ $Author: nazani $
*$Date: 9/26/2005 10:07:24 PM $ $Modtime: $
*$Revision: 1.0 $ $Workfile: $
*$History:  $ 	File history, VSS format
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xtvtypes.h"
#include "xdebug_ng.h"
#include "tv_core.h"
#include "xpush_types.h"

/* project include files */
#include "crdgeneral.h"
#include "crdstrg.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, CRID)

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PRVFUNC unsigned char CRDSTRG_CompareCridByHandle(_in_ const void *keyval,
												 _in_ const void *datum);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS CRDSTRG_Construct(_in_out_ CRDSTRG *this)
{
    XDEBUG_DEFINE_FUNC(CRDSTRG_Construct)

    /*Initialize the BIDRCTLST list*/
    BIDRCTLST_Construct(&this->bidrctlst,this->element_buff,CRDSTRG_MAX_RESOLVED_ITEMS,this->crid_res_buff,sizeof(this->crid_res_buff));

    return XSTATUS_OK;
}

/*===========================================================================*/
PKGFUNC XSTATUS CRDSTRG_Add(_in_out_ CRDSTRG *this,
                             _in_ XRESOLVE_INFO *info,
                             _out_ CRDSTRG_HANDLE *handle)
{
    XDEBUG_DEFINE_FUNC(CRDSTRG_Add)

    XSTATUS stat = XSTATUS_OK;

    stat= BIDRCTLST_Add(&this->bidrctlst,info,sizeof(XRESOLVE_INFO),XTRUE,handle);
    if( stat !=XSTATUS_OK )
    {
        XDEBUG_ASSERT_ZERO("SOMEHOW BIDRCTLST_Add FAILED????");
        return XSTATUS_ERROR;
    }

    return XSTATUS_OK;
}

/*===========================================================================*/
PKGFUNC XSTATUS CRDSTRG_Get(_in_out_ CRDSTRG *this,
                             _in_ CRDSTRG_HANDLE handle,
                             _out_ XRESOLVE_INFO *info)

{
    XDEBUG_DEFINE_FUNC(CRDSTRG_Get)

    XSTATUS stat = XSTATUS_OK;

    stat= BIDRCTLST_Get(&this->bidrctlst,handle,sizeof(XRESOLVE_INFO),info);
    if( stat !=XSTATUS_OK )
    {
        if( stat ==XSTATUS_NOT_AVAILABLE )
        {
            XDEBUG_LOW_REPORT_2(0u, "We lost the data:0x%X for this handle:%d ",info,handle);
            return CRDSTRG_HANDLE_NOT_AVAILABLE;
        }

        return XSTATUS_ERROR;
    }

    return XSTATUS_OK;
    
}

/*===========================================================================*/
PKGFUNC XSTATUS CRDSTRG_Release(_in_out_ CRDSTRG *this,
                                 _in_ CRDSTRG_HANDLE handle)
{
    XDEBUG_DEFINE_FUNC(CRDSTRG_Release)

    XSTATUS stat = XSTATUS_OK;

    stat = BIDRCTLST_Release(&this->bidrctlst,handle);
    if( stat !=XSTATUS_OK )
    {
        if( stat ==XSTATUS_NOT_AVAILABLE )
        {
            XDEBUG_LOW_REPORT_1(0u, "We lost the data for the handle:%d ",handle);
            return CRDSTRG_HANDLE_NOT_AVAILABLE;
        }

        return XSTATUS_ERROR;/*probably the data was release previously*/
    }
    
    return XSTATUS_OK;
}



/*===========================================================================*/
PKGFUNC XSTATUS CRDSTRG_DeleteCrid(_in_out_ CRDSTRG *this,
                                   _in_ XCRID_HANDLE crid_handle)
{
    XDEBUG_DEFINE_FUNC(CRDSTRG_DeleteCrid)

    void *data = XNULL;
    XULONG current_handle;
    XSTATUS stat = XSTATUS_OK;
    int i = 0;

    data= BIDRCTLST_Find(&this->bidrctlst,
                             BIDRCTLST_OLD,
						     &crid_handle,
							 CRDSTRG_CompareCridByHandle,
							 &current_handle);

    while(data)
    {
        stat = BIDRCTLST_Release(&this->bidrctlst,current_handle);
        
        /*The release have to be succeed if returned by the search function*/
        XDEBUG_ASSERT( stat == XSTATUS_OK );
        if(stat != XSTATUS_OK)
        {
            /*if something here got crazy don't harm the system.
              we will just stop the loop*/
            i++;
            if(i>1000)
                break;
        }

        /*Search for the next item*/
        data= BIDRCTLST_Find(&this->bidrctlst,
                                 BIDRCTLST_CONTINUE,
						         &crid_handle,
							     CRDSTRG_CompareCridByHandle,
							     &current_handle);
    }

    return XSTATUS_OK;
}

/*===========================================================================*/
PRVFUNC unsigned char CRDSTRG_CompareCridByHandle(_in_ const void *keyval,
												 _in_ const void *datum)
/*!<
  \Description: compare function for the bidirect list by crid handle
  \Parameters:
      \- keyval :
      \- datum :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CRDSTRG_CompareCridByHandle)
	return ( (((XRESOLVE_INFO*)datum)->crid.handle.id == ((XCRID_HANDLE*)keyval)->id) &&
             (((XRESOLVE_INFO*)datum)->crid.handle.row == ((XCRID_HANDLE*)keyval)->row) );/* memcmp(&((XRESOLVE_INFO*)datum)->crid.handle , (XCRID_HANDLE*)keyval,sizeof(XCRID_HANDLE)) == 0 );*/
}




#if 0
/*===========================================================================*/
PKGFUNC XSTATUS CRDSTRG_IsUcrid(_in_out_ CRDSTRG *this,
                                 _in_ XPUSH_UCRID *ucrid,
                                 _out_ XBOOL res)
{
    XDEBUG_DEFINE_FUNC(CRDSTRG_IsUcrid)

    return XSTATUS_OK;
}

/*===========================================================================*/
PKGFUNC XSTATUS CRDSTRG_DeleteUcrid(_in_out_ CRDSTRG *this,
                                     _in_ XPUSH_UCRID *ucrid)
{
    XDEBUG_DEFINE_FUNC(CRDSTRG_DeleteUcrid)

    return XSTATUS_OK;
}
#endif /* 0 */

