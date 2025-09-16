/*****************************************************************************\
  Copyright (C) 2013  : CISCO Video Technologies Pvt. Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in CISCO Video Technologies Pvt. Ltd. 
  without whose prior written permission its contents must not be published,
  adapted or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
\Implementation details: This file contains an interface functions that 
						 communicates with any other component.
  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/
/*****************************************************************************\
  \Include Derivatives
\*****************************************************************************/
#include "x37_common.h"
#include "rcm_db_provider.h"
#include "rcm_internal_db.h"

/*****************************************************************************\
  \Public Functions bodies
\*****************************************************************************/

/*---------------------------------------------------------------------------*/

/*!<
  \Description: 
  
  \Parameters:
	  \- 
	  
  \Returns: 	XSTATUS_OK on success
			XSTATUS_ERROR on failure
\*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS RCM_DB_PROVIDER_GetEventHndlForEventId(_in_ XCATHANDLE          dbHndl,
                                                        _in_ XPROGRAM_ID         id,
                                                        _out_ XPROGHANDLE*     pEventHndl)
{

	XSTATUS stat = XSTATUS_OK;

    if((XULONG)dbHndl == RCM_INTERNAL_DB_HANDLE)
    {
		stat = RCM_INTERNAL_DB_GetEventHndlForEventId(dbHndl, id, pEventHndl);
    }
    else
    {
        stat = XCATALOG_FindById(dbHndl, pEventHndl, id);
    }

	return stat;
}

/*---------------------------------------------------------------------------*/

/*!<
  \Description: 
  
  \Parameters:
	  \- 
	  
  \Returns: 	XSTATUS_OK on success
			XSTATUS_ERROR on failure
\*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS RCM_DB_PROVIDER_GetPropertyInfo(_in_ XCATHANDLE      dbHndl,
                                                 _in_ XCATALOG_PROP prop_num,
                                                 _out_ XUSHORT*          pDataSize,
                                                 _out_ XPROP_TYPE*          pPropType)
{

	XSTATUS stat = XSTATUS_OK;

    if((XULONG)dbHndl == RCM_INTERNAL_DB_HANDLE)
    {
		stat = RCM_INTERNAL_DB_GetPropertyInfo(dbHndl, prop_num, pDataSize, pPropType);
    }
    else
    {
		stat = XCATALOG_GetPropertyInfo (dbHndl, prop_num, pDataSize, pPropType );
    }
	
	return stat;

}

/*---------------------------------------------------------------------------*/

/*!<
  \Description: 
  
  \Parameters:
	  \- 
	  
  \Returns: 	XSTATUS_OK on success
			XSTATUS_ERROR on failure
\*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS RCM_DB_PROVIDER_SetBool(_in_ XCATHANDLE      dbHndl,
                                         _in_ XPROGHANDLE   eventHndl,
                                         _in_ XCATALOG_PROP prop_num,
                                         _in_ XBOOL              val)
{
	XSTATUS stat = XSTATUS_OK;

    if((XULONG)dbHndl == RCM_INTERNAL_DB_HANDLE)
    {
        stat = RCM_INTERNAL_DB_SetBool(dbHndl, eventHndl, prop_num, val);
    }
    else
    {        
	   stat = XCATALOG_SetPropBool(dbHndl, eventHndl, prop_num, val);
   	}
	
	return stat;

}

/*---------------------------------------------------------------------------*/

/*!<
  \Description: 
  
  \Parameters:
	  \- 
	  
  \Returns: 	XSTATUS_OK on success
			XSTATUS_ERROR on failure
\*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS RCM_DB_PROVIDER_GetBool(_in_ XCATHANDLE      dbHndl,
                                         _in_ XPROGHANDLE   eventHndl,
                                         _in_ XCATALOG_PROP prop_num,
                                         _out_ XBOOL*            pVal)
{

	XSTATUS stat = XSTATUS_OK;

    if((XULONG)dbHndl == RCM_INTERNAL_DB_HANDLE)
    {        
		stat = RCM_INTERNAL_DB_GetBool(dbHndl, eventHndl, prop_num, pVal);
    }
    else
    {        
		stat = XCATALOG_GetPropBool(dbHndl, eventHndl, prop_num, pVal);
    }
	
	return stat;

}

/*---------------------------------------------------------------------------*/

/*!<
  \Description: 
  
  \Parameters:
	  \- 
	  
  \Returns: 	XSTATUS_OK on success
			XSTATUS_ERROR on failure
\*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS RCM_DB_PROVIDER_GetU8(_in_ XCATHANDLE      dbHndl,
                                           _in_ XPROGHANDLE   eventHndl,
                                           _in_ XCATALOG_PROP prop_num,
                                           _out_ uint8_t*          pVal)
{

	XSTATUS stat = XSTATUS_OK;
	XULONG tempVal = 0;

    if((XULONG)dbHndl == RCM_INTERNAL_DB_HANDLE)
    {        
		stat = RCM_INTERNAL_DB_GetNumber(dbHndl, eventHndl, prop_num, &tempVal);
		*pVal = (uint8_t)tempVal;
    }
    else
    {       
		stat = XCATALOG_GetPropU8(dbHndl, eventHndl, prop_num, pVal);
    }

	return stat;

}

/*---------------------------------------------------------------------------*/

/*!<
  \Description: 
  
  \Parameters:
	  \- 
	  
  \Returns: 	XSTATUS_OK on success
			XSTATUS_ERROR on failure
\*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS RCM_DB_PROVIDER_GetI8(_in_ XCATHANDLE      dbHndl,
                                           _in_ XPROGHANDLE   eventHndl,
                                           _in_ XCATALOG_PROP prop_num,
                                           _out_ int8_t*          pVal)
{

	XSTATUS stat = XSTATUS_OK;
	XULONG tempVal = 0;

    if((XULONG)dbHndl == RCM_INTERNAL_DB_HANDLE)
    {        
		stat = RCM_INTERNAL_DB_GetNumber(dbHndl, eventHndl, prop_num, &tempVal);
		*pVal = (int8_t)tempVal;
    }
    else
    {       
		stat = XCATALOG_GetPropI8(dbHndl, eventHndl, prop_num, pVal);
    }

	return stat;

}

/*---------------------------------------------------------------------------*/

/*!<
  \Description: 
  
  \Parameters:
	  \- 
	  
  \Returns: 	XSTATUS_OK on success
			XSTATUS_ERROR on failure
\*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS RCM_DB_PROVIDER_GetShort(_in_ XCATHANDLE      dbHndl,
                                           _in_ XPROGHANDLE   eventHndl,
                                           _in_ XCATALOG_PROP prop_num,
                                           _out_ XUSHORT*          pVal)
{

	XSTATUS stat = XSTATUS_OK;
	XULONG tempVal = 0;

    if((XULONG)dbHndl == RCM_INTERNAL_DB_HANDLE)
    {        
		stat = RCM_INTERNAL_DB_GetNumber(dbHndl, eventHndl, prop_num, &tempVal);
		*pVal = (XUSHORT)tempVal;
    }
    else
    {       
		stat = XCATALOG_GetPropShort(dbHndl, eventHndl, prop_num, pVal);
    }

	return stat;

}

/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS RCM_DB_PROVIDER_Get32(_in_ XCATHANDLE      dbHndl,
                                           _in_ XPROGHANDLE   eventHndl,
                                           _in_ XCATALOG_PROP prop_num,
                                           _out_ uint32_t*          pVal)
{

	XSTATUS stat = XSTATUS_OK;
	XULONG tempVal = 0;

    if((XULONG)dbHndl == RCM_INTERNAL_DB_HANDLE)
    {        
		stat = RCM_INTERNAL_DB_GetNumber(dbHndl, eventHndl, prop_num, &tempVal);
		*pVal = (uint32_t)tempVal;
    }
    else
    {       
		stat = XCATALOG_GetProp32(dbHndl, eventHndl, prop_num, pVal);
    }

	return stat;

}


/*---------------------------------------------------------------------------*/

/*!<
  \Description: 
  
  \Parameters:
	  \- 
	  
  \Returns: 	XSTATUS_OK on success
			XSTATUS_ERROR on failure
\*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS RCM_DB_PROVIDER_GetNumber(_in_ XCATHANDLE      dbHndl,
                                           _in_ XPROGHANDLE   eventHndl,
                                           _in_ XCATALOG_PROP prop_num,
                                           _out_ XULONG*          pVal)
{

	XSTATUS stat = XSTATUS_OK;

    if((XULONG)dbHndl == RCM_INTERNAL_DB_HANDLE)
    {        
		stat = RCM_INTERNAL_DB_GetNumber(dbHndl, eventHndl, prop_num, pVal);
    }
    else
    {       
		stat = XCATALOG_GetPropNumber(dbHndl, eventHndl, prop_num, pVal);
    }

	return stat;

}

/*---------------------------------------------------------------------------*/

/*!<
  \Description: 
  
  \Parameters:
	  \- 
	  
  \Returns: 	XSTATUS_OK on success
			XSTATUS_ERROR on failure
\*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS RCM_DB_PROVIDER_GetString(_in_ XCATHANDLE      dbHndl,
                                           _in_ XPROGHANDLE   eventHndl,
                                           _in_ XCATALOG_PROP prop_num,
                                           _out_ XUCHAR*           pVal)
{

	XSTATUS stat = XSTATUS_OK;

    if((XULONG)dbHndl == RCM_INTERNAL_DB_HANDLE)
    {
        stat = RCM_INTERNAL_DB_GetString(dbHndl, eventHndl, prop_num, pVal);
    }
    else
    {       
		stat = XCATALOG_GetPropString(dbHndl, eventHndl, prop_num, pVal);
    }

	return stat;

}

/*---------------------------------------------------------------------------*/

/*!<
  \Description: 
  
  \Parameters:
	  \- 
	  
  \Returns: 	XSTATUS_OK on success
			XSTATUS_ERROR on failure
\*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS RCM_DB_PROVIDER_GetBlob(_in_ XCATHANDLE      dbHndl,
                                         _in_ XPROGHANDLE   eventHndl,
                                         _in_ XCATALOG_PROP prop_num,
                                         _out_ XDATA*            pVal)
{

	XSTATUS stat = XSTATUS_OK;

    if((XULONG)dbHndl == RCM_INTERNAL_DB_HANDLE)
    {        
		stat = RCM_INTERNAL_DB_GetBlob(dbHndl, eventHndl, prop_num, pVal);
    }
    else
    {        
		stat = XCATALOG_GetPropData(dbHndl, eventHndl, prop_num, pVal);
    }

	return stat;

}

/*---------------------------------------------------------------------------*/
/*!<
  \Description: 
  
  \Parameters:
	  \- 
	  
  \Returns: 	XSTATUS_OK on success
			XSTATUS_ERROR on failure
\*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS RCM_DB_PROVIDER_GetApproxRemainingEventSize(_in_ XCATHANDLE dbHndl,
												_in_ XPROGHANDLE eventHndl,
												_out_ XULONG * size)
{

	XSTATUS stat = XSTATUS_OK;

    if((XULONG)dbHndl == RCM_INTERNAL_DB_HANDLE)
    {
		stat = RCM_INTERNAL_UTIL_GetApproxRemainingEventSize(dbHndl, eventHndl, size);
    }
    else
    {   
		stat = XCATALOG_GetApproxRemainProgSize(dbHndl, eventHndl, size);
    }

	return stat;

}
