/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Properties utility definitions

  ===========================================================================
  VSS file:    $Workfile: proputils.h $    $Revision: 1 $
  VSS last change:    $Author: mfriedli $    $Date: 14/1/07 6:25p $    $Modtime: 14/1/07 6:25p $

\*****************************************************************************/


#ifndef _PROPUTILS_H_
#define _PROPUTILS_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */


/* project include files */
#include "catalog_common.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* SARA: need to think about something better because of XINFO_PROP_P */
//TBD-ask RCM to use E_XCATALOG_PROP_XTV_LAST in order to make enum name clearer.
//#define NUM_PROPS E_XCATALOG_PROP_INTERNAL_LAST
#define NUM_PROPS E_XCATALOG_PROP_XCATALOG_INTERNAL_LAST

/*****************************************************************************/
/* Properties types to be used by SetProp function. */
typedef enum _E_PROP_FLAGS {
    E_PROP_COMMIT_SORT=0x01, /* Do commit sort when changing this property. */
    E_PROP_COMMIT_FILTER=0x02,/* Do commit filter when changing this property.*/
    E_PROP_WRITE_PROTECT=0x04,/* Property is write-protected. */
    E_PROP_SET_UPDATES=0x08,/* Changes to this property requires to change
								some update flags. */
    E_PROP_PSC_UPDATE_NEEDED=0x10, /* Changes to property require special
									call to PSC. */
	E_PROP_VIRTUAL=0x20,		/* Property is virtual, it's not stored in DB, and setting of it is forbidden */
	E_PROP_VALIDATION_REQUEIRED=0x40, /* Changes to this property, requires preceding check */
	E_PROP_NOT_IMPLEMENTED=0x80, /* Property is not implemented on this code version */
	 E_PROP_TRANSCODE=0x100,/*catalog property with a corresponding property in transcode database ,
									 can be read using transcode program handle*/
	E_PROP_FOREIGN = 0x200,/*catalog property that can be read from the mapped source entry of jopa*/
	
/* 22032013: Change done for MRDVR CD:Bill On View Start */
	E_PROP_ENCRYPTED=0x400,			
	/*property change should be updated to ppvr*/
	E_PROP_PPVR_UPDATE_REQUIRED=0X800,		
	E_PROP_FLAGS_LAST
} E_PROP_FLAGS;

typedef XUSHORT X_PROP_FLAGS;

typedef enum _PROPUTILS_PROP_TYPE
{
	E_PROPUTILS_PROP_TYPE_BOOLEAN = 0,
	E_PROPUTILS_PROP_TYPE_NUMBER,
	E_PROPUTILS_PROP_TYPE_DATA,
	E_PROPUTILS_PROP_TYPE_STRING
} PROPUTILS_PROP_TYPE;


typedef XSTATUS(*SetPropBool)( _in_ XCATHANDLE cat_handle,
			_in_  XPROGHANDLE prog_handle,
			_in_  XCATALOG_PROP prop_num,
   			_in_  XBOOL          val);
							
 typedef XSTATUS(*GetPropertyInfo)( _in_ XCATHANDLE cat_handle,
				 _in_  XCATALOG_PROP prop_num,
				 _out_ XUSHORT *prop_size,
                 _out_ XPROP_TYPE *prop_type);

 typedef XSTATUS(*IsPropInitialized)( _in_ XCATHANDLE cat_handle,
			_in_  XPROGHANDLE prog_handle,
			_in_  XCATALOG_PROP prop_num,
   			_out_  XBOOL    *is_initialised);

typedef XSTATUS(*SetPropChar)(
									 _in_ XCATHANDLE     cat_handle,
									 _in_ XPROGHANDLE prog_handle,
									 _in_ XCATALOG_PROP prop_num,
									 _in_ XUCHAR         val);
									  
typedef XSTATUS(*SetPropShort)(
									  _in_ XCATHANDLE     cat_handle,
									  _in_ XPROGHANDLE prog_handle,
									  _in_ XCATALOG_PROP prop_num,
									  _in_ XUSHORT         val);
									  

typedef XSTATUS(*SetPropLong)(
									  _in_ XCATHANDLE     cat_handle,
									  _in_ XPROGHANDLE prog_handle,
									  _in_ XCATALOG_PROP prop_num,
									  _in_ XULONG         val);
									 
typedef XSTATUS(*SetPropXI64)(
									 _in_ XCATHANDLE     cat_handle,
									 _in_ XPROGHANDLE prog_handle,
									 _in_ XCATALOG_PROP  prop_num,
									 _in_ XI64* pVal	 /* \XRPC IN */);
			
typedef XSTATUS(*SetPropString)(
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle,
            _in_ XCATALOG_PROP  prop_num,
            _in_ XUCHAR         *str  );
			
typedef XSTATUS(*SetPropData)(
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle,
            _in_ XCATALOG_PROP prop_num,
            _in_out_ XCDATA         *pData   );
		
typedef XSTATUS(*SetPropNumber)(
        _in_ XCATHANDLE     cat_handle,
        _in_ XPROGHANDLE prog_handle,
        _in_ XCATALOG_PROP prop_num,
        _in_ XULONG         val);
			
typedef XSTATUS(*GetPropNumber)(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _in_  XCATALOG_PROP prop_num,
            _out_ XULONG         *pVal                                       /* \XRPC OUT */ );
			
typedef XSTATUS(*GetPropXI64)(
									  _in_  XCATHANDLE		cat_handle,
									  _in_  XPROGHANDLE		prog_handle,
									  _in_  XCATALOG_PROP	prop_num,
									  _out_ XI64 *pVal		 /* \XRPC OUT */ );
typedef XSTATUS(*GetPropBool)(
		_in_  XCATHANDLE     cat_handle,
		_in_  XPROGHANDLE prog_handle,
		_in_  XCATALOG_PROP prop_num,
		_out_ XBOOL          *pVal    );

typedef XSTATUS(*GetPropLong)(
									  _in_  XCATHANDLE		cat_handle,
									  _in_  XPROGHANDLE		prog_handle,
									  _in_  XCATALOG_PROP	prop_num,
									  _out_ XULONG			*pVal /* \XRPC OUT */ );
									  
									  
typedef XSTATUS(*GetPropShort)(
									  _in_  XCATHANDLE     cat_handle,
									  _in_  XPROGHANDLE prog_handle,
									  _in_  XCATALOG_PROP prop_num,
									  _out_ XUSHORT         *pVal /* \XRPC OUT */ );
typedef XSTATUS(*GetPropChar)(
									 _in_  XCATHANDLE     cat_handle,
									 _in_  XPROGHANDLE prog_handle,
									 _in_  XCATALOG_PROP prop_num,
									 _out_ XUCHAR         *pVal /* \XRPC OUT */ );	
typedef XSTATUS(*GetPropData)(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _in_  XCATALOG_PROP prop_num,
            _in_out_ XDATA          *pData );	

typedef XSTATUS(*GetPropString)(
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle,
            _in_ XCATALOG_PROP prop_num,
            _out_ XUCHAR         *str );


typedef struct _XCATALOG_FUNC_TABLE {
    GetPropNumber                          		GetPropNumber_func;          
    GetPropXI64					                GetPropXI64_func;    
	GetPropBool									GetPropBool_func;	
	GetPropLong									GetPropLong_func;				
	GetPropShort								GetPropShort_func;
	GetPropChar									GetPropChar_func;
	GetPropData									GetPropData_func;
	GetPropString								GetPropString_func;
	SetPropNumber								SetPropNumber_func;
	SetPropData									SetPropData_func;
	SetPropString								SetPropString_func;
	SetPropXI64									SetPropXI64_func;
	SetPropLong									SetPropLong_func;
	SetPropShort								SetPropShort_func;
	SetPropChar									SetPropChar_func;
	SetPropBool									SetPropBool_func;
	GetPropertyInfo								GetPropertyInfo_func;
	IsPropInitialized							IsPropInitialized_func;
}XCATALOG_FUNC_TABLE;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_initPropBitmask(void);
/*!<
\Description: Initialize properties bitmask.
\Parameters:
\Returns:
\*===========================================================================*/
/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_setPropFlags(_in_ XCATALOG_PROP prop_num, _in_ X_PROP_FLAGS prog_flags);
/*!<
\Description: set property flags
\Parameters:
\Returns:
\*===========================================================================*/
/*===========================================================================*/

PUBFUNC XBOOL CATALOG_IsCommitSort (_in_ XCATALOG_PROP prop_num);
/*!<
\Description:
\Parameters:
\Returns:
\*===========================================================================*/
/*===========================================================================*/
PUBFUNC XBOOL CATALOG_IsTranscodeProp (_in_ XCATALOG_PROP prop_num);

PUBFUNC XBOOL CATALOG_IsCommitFilter (_in_ XCATALOG_PROP prop_num);
/*!<
\Description:
\Parameters:
\Returns:
\*===========================================================================*/
/*===========================================================================*/
PUBFUNC XBOOL CATALOG_IsWriteProtect (_in_ XCATALOG_PROP prop_num);
/*!<
\Description:
\Parameters:
\Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL CATALOG_IsSetUpdates(_in_ XCATALOG_PROP prop_num);
/*!<
\Description:
\Parameters:
\Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL CATALOG_IsPscUpdateNeeded(_in_ XCATALOG_PROP prop_num);
/*!<
\Description:
\Parameters:
\Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL CATALOG_IsVirtual(_in_ XCATALOG_PROP prop_num);
/*!<
  \Description: 
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL CATALOG_IsValidationRequeired(_in_ XCATALOG_PROP prop_num);
/*!<
  \Description: 
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL CATALOG_IsNotImplemented (_in_ XCATALOG_PROP prop_num);
/*!<
  \Description: 
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC  XSTATUS CATALOG_IsLegalPropData(XCATHANDLE cat_handle,
										 XPROGHANDLE prog_handle,
										 XCATALOG_PROP prop_num,
										 XCDATA *data, XBOOL* isLegal);
/*!<
  \Description: 
  \Parameters:
      \- _in_ :
      \- _in_ :
      \- _in_ :
      \- _in_ :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_IsLegalPropString(XCATHANDLE cat_handle,
										  XPROGHANDLE prog_handle,
										  XCATALOG_PROP prop_num,
										  XUCHAR *str, XBOOL* isLegal);
/*!<
  \Description: 
  \Parameters:
      \- _in_ :
      \- _in_ :
      \- _in_ :
      \- _in_ :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/

PUBFUNC XSTATUS CATALOG_IsLegalPropNumber(XCATHANDLE cat_handle,
										  XPROGHANDLE prog_handle,
										  XCATALOG_PROP prop_num,
										  XULONG val, XBOOL* isLegal);
/*!<
  \Description: 
  \Parameters:
      \- _in_ :
      \- _in_ :
      \- _in_ :
      \- _in_ :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_IsLegalPropBoolean(XCATHANDLE cat_handle,
										   XPROGHANDLE prog_handle,
										   XCATALOG_PROP prop_num,
										   XBOOL val, XBOOL* isLegal);
/*!<
  \Description: 
  \Parameters:
      \- _in_ :
      \- _in_ :
      \- _in_ :
      \- _in_ :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_IsLegalGroupProgramId(XCATHANDLE cat_handle,
											  XPROGHANDLE prog_handle,
											  XULONG group_program_id, XBOOL* isLegal);
/*!<
  \Description: 
  \Parameters:
  \Returns:
\*===========================================================================*/

/*****************************************************************************/
/* Virtual properties retrieval functions */

/*===========================================================================*/
PUBFUNC	XSTATUS	CATALOG_CalcVirtualPropBoolean(_in_ XCATHANDLE		cat_handle,
											_in_ XPROGHANDLE	prog_handle,
											_in_ XCATALOG_PROP	prop_num,
											_out_ XBOOL			*val);
/*!<
  \Description: calculate a virtual boolean property
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/

PUBFUNC	XSTATUS	CATALOG_CalcVirtualPropNumber(_in_ XCATHANDLE	cat_handle,	
											  _in_ XPROGHANDLE	prog_handle,
											  _in_ XCATALOG_PROP	prop_num,
											  _out_ XULONG		*val);
/*!<
  \Description: calculate a virtual number property
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC	XSTATUS	CATALOG_CalcVirtualPropData(_in_ XCATHANDLE		cat_handle,	
											_in_ XPROGHANDLE	prog_handle,
											_in_ XCATALOG_PROP	prop_num,
											_out_ XDATA			*val);
/*!<
  \Description: calculate a virtual data property
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC	XSTATUS	CATALOG_CalcVirtualPropString(_in_ XCATHANDLE	cat_handle,	
											  _in_ XPROGHANDLE	prog_handle,
											  _in_ XCATALOG_PROP	prop_num,
											  _out_ XUCHAR		*str);
/*!<
  \Description: calculate a virtual string property
  \Parameters:
  \Returns:
\*===========================================================================*/

/*****************************************************************************/
/* Not implemented properties retrieval functions */

/*===========================================================================*/
PUBFUNC	XSTATUS	CATALOG_GetNotImpPropBool(_in_ XCATHANDLE		cat_handle,
											_in_ XPROGHANDLE	prog_handle,
											_in_ XCATALOG_PROP	prop_num,
											_out_ XBOOL			*val);
/*!<
  \Description: get a not implemented boolean property
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/

PUBFUNC	XSTATUS	CATALOG_GetNotImpPropNumber(_in_ XCATHANDLE	cat_handle,	
											  _in_ XPROGHANDLE	prog_handle,
											  _in_ XCATALOG_PROP	prop_num,
											  _out_ XULONG		*val);
/*!<
  \Description: get a not implemented number property
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC	XSTATUS	CATALOG_GetNotImpPropData(_in_ XCATHANDLE		cat_handle,	
											_in_ XPROGHANDLE	prog_handle,
											_in_ XCATALOG_PROP	prop_num,
											_out_ XDATA			*val);
/*!<
  \Description: get a not implemented data property
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC	XSTATUS	CATALOG_GetNotImpPropString(_in_ XCATHANDLE	cat_handle,	
											  _in_ XPROGHANDLE	prog_handle,
											  _in_ XCATALOG_PROP	prop_num,
											  _out_ XUCHAR		*str);
/*!<
  \Description:  get a not implemented string property
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_SetDefaultValues (	_in_ XCATHANDLE cat_handle,
						  _in_ XPROGHANDLE prog_handle);
/*!<
  \Description:	Set default values for all the properties of a Catalog item
  \Parameters:
		In:
			cat_handle:		The handle for the catalog
			prog_handle:	The handle of the item to set values for
		Out:
			stat:			status of the calling function
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_SetAddItemProperties (	_in_ XCATHANDLE cat_handle,
						  _in_ XPROGHANDLE prog_handle);
/*!<
  \Description:	Set add item propertiese - general booking properties
  \Parameters:
		In:
			cat_handle:		The handle for the catalog
			prog_handle:	The handle of the item to set values for
		Out:
			stat:			status of the calling function
  \Returns:
\*===========================================================================*/

PUBFUNC XSTATUS XCATALOG_SetProjectFunctions  (_in_ XCATALOG_FUNC_TABLE* table , _in_ XUSHORT db_id);
PUBFUNC XSTATUS CATALOG_GetDefaultLongValue(_in_ XCATALOG_PROP     prop_num,void* val);
PUBFUNC XSTATUS CATALOG_GetDefaultShortValue(_in_ XCATALOG_PROP 	prop_num,void* val);
PUBFUNC XSTATUS CATALOG_GetDefaultCharValue(_in_ XCATALOG_PROP	   prop_num,void* val);
PUBFUNC XSTATUS CATALOG_GetDefaultXI64Value(_in_ XCATALOG_PROP	   prop_num,void* val);

PUBFUNC XSTATUS CATALOG_GetDefaultDataValue(_in_ XCATALOG_PROP	   prop_num,void* val);

PUBFUNC XSTATUS CATALOG_GetDefaultNumberValue(_in_ XCATALOG_PROP	 prop_num,void* val);
PUBFUNC XSTATUS CATALOG_GetDefaultStringValue(_in_ XCATALOG_PROP	 prop_num,void* val);

PUBFUNC XBOOL CATALOG_IsForeignProperty(_in_ XCATALOG_PROP prop_num);
PUBFUNC XSTATUS CATALOG_GetDefaultBoolValue(_in_ XCATALOG_PROP     prop_num,void* val);

#ifdef XTVSER_FEATURE_EMD_SUPPORT
PUBFUNC XBOOL CATALOG_IsPPVRUpdateRequired(_in_ XCATALOG_PROP prop_num);
#endif

#endif /* _PROPUTILS_H_ */
