/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Live Info Parameter Bag Library Extension implementation file

  ===========================================================================
  \File       : liveinfo_pbag.c
  \Created    : July 23, 2007
  \Author     : M.Pfeffer
  ===========================================================================
  \*****************************************************************************/
#include "pvr_common.h"
#include "liveinfo_pbag_extension.h"
#include "liveinfo_pbag.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("LIVEINFO_PBAG", PVR)
/*-------------------------------------------------------------------------------*/
/* constants */

/*-------------------------------------------------------------------------------*/
/* types */


/*-------------------------------------------------------------------------------*/
/* Variables */

/* Pbag Storage */
LIVEINFO_PBAG LiveInfo_Pbag_Data[LIVEINFO_PBAG_MAX];

/*-------------------------------------------------------------------------------*/
/* Function Prototypes */

/* set all bag fields at once */
PRVFUNC void setAllFields(
				LIVEINFO_PBAG		*pPbag,
				XLOCATOR			*pSrc,
				XLOCATOR			*pDest,
				XCONNECTION			xconn,
				XULONG				action,
				XULONG				strategy,
				XPVR_LIVE_STATUS	live_status,
				XLONG 				speed,
				XDURATION 			position_in_ms);

/* mark the specified field as "set" */
PRVFUNC void  setFlag(LIVEINFO_PBAG *pPbag, LIVEINFO_PBAG_FIELD field);

/* check if the specified field is "set" */
PRVFUNC XBOOL getFlag(LIVEINFO_PBAG *pPbag, LIVEINFO_PBAG_FIELD field);

/* validate that the given handle is an active LIVE INFO handle */
PRVFUNC XSTATUS validate(PBAG_HANDLE handle);

/* validate that the give handle is valid and the desired field is "set". then retrieve the pbag. */
PRVFUNC XSTATUS validateForGet(_in_  PBAG_HANDLE handle, _in_  LIVEINFO_PBAG_FIELD field,
							   _in_  void *parm,		 _out_ LIVEINFO_PBAG **ppPbag);

/* retrieve the Pbag associated with the handle, validating that it is a LIVE Info Pbag handle. */
PRVFUNC XSTATUS validateAndRetrievePbag(_in_  PBAG_HANDLE handle, _out_ LIVEINFO_PBAG **ppPbag);
					
/* retrieve without validation */
PRVFUNC XSTATUS retrievePbag(_in_ PBAG_HANDLE handle, LIVEINFO_PBAG **ppPbag);

/* Function Bodies */

/*------------------------------------------------------------*/
/*					Library Extension Functions               */
/*------------------------------------------------------------*/

/* Library Callbacks */
XBOOL LiveInfo_Pbag_Constructor	     (void *pPbag)
{
	XDEBUG_DEFINE_FUNC("LiveInfo_Pbag_Constructor")
	LIVEINFO_PBAG *pLiveInfo_Pbag = pPbag;
	unsigned int pvr_index;
	for (pvr_index = 0; pvr_index < LIVEINFO_PBAG_FIELD_COUNT; pvr_index++)
	{
		pLiveInfo_Pbag->fields.isSet[pvr_index] = XFALSE;
	}

	return XTRUE;
}

/*-------------------------------------------------------------------------------*/
/* User Api */

PUBFUNC XSTATUS LiveInfo_Pbag_Destroy(PBAG_HANDLE handle)
{
	XDEBUG_DEFINE_FUNC("LiveInfo_Pbag_Destroy")
	XSTATUS stat = validate(handle);
	if (stat == X_OK)
		stat = Pbag_Destroy(handle);

	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS LiveInfo_Pbag_ValidateHandle(PBAG_HANDLE handle, XBOOL *pIsValid)
{
	XDEBUG_DEFINE_FUNC("LiveInfo_Pbag_ValidateHandle")
	return Pbag_ValidateHandleWithTag(handle, PBAG_TAG_LIVEINFO, pIsValid);
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS LiveInfo_Pbag_CreateFullPbag(
					PBAG_HANDLE			*pHandle,
					XLOCATOR			*pSrc,
					XLOCATOR			*pDest,
					XCONNECTION			xconn,
					XULONG				action,
					XULONG				strategy,
					XPVR_LIVE_STATUS	live_status,
					XLONG 				speed,
					XDURATION 			position_in_ms)
{
	XDEBUG_DEFINE_FUNC("LiveInfo_Pbag_CreateFullPbag")
	LIVEINFO_PBAG *pPbag;
	XSTATUS stat = Pbag_Create(PBAG_TAG_LIVEINFO, pHandle);

	if (stat == X_OK)
		stat = retrievePbag(*pHandle, &pPbag);

	if (stat == X_OK)
		setAllFields(pPbag, pSrc, pDest, xconn, action, strategy, live_status,speed,
				position_in_ms);

	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS LiveInfo_Pbag_GetSrc(_in_  PBAG_HANDLE handle, _out_ XLOCATOR *pSrc)
{
	XDEBUG_DEFINE_FUNC("LiveInfo_Pbag_GetSrc")
	LIVEINFO_PBAG *pPbag;
	XSTATUS stat = validateForGet(handle, LIVEINFO_PBAG_FIELD_SRC, pSrc, &pPbag);

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
	XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";   /* string representing destination */
	XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

	if (stat == X_OK) {

		TYPE2STR_EAPI_XLOCATOR(&pPbag->fields.src, src_str);
		XDEBUG_EXTBEFORE_1(0u, "XMW_LOCATOR_Copy. src:%s", src_str);

		XMW_LOCATOR_Copy(pSrc, &pPbag->fields.src);

		TYPE2STR_EAPI_XLOCATOR(pSrc, dest_str);
		XDEBUG_EXTAFTER_1(0u, "XMW_LOCATOR_Copy. dest:%s", dest_str);
	}

	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS LiveInfo_Pbag_GetDest(_in_  PBAG_HANDLE handle, _out_ XLOCATOR *pDest)
{
	XDEBUG_DEFINE_FUNC("LiveInfo_Pbag_GetDest")
	LIVEINFO_PBAG *pPbag;
	XSTATUS stat = validateForGet(handle, LIVEINFO_PBAG_FIELD_DEST, pDest, &pPbag);

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
	XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";   /* string representing destination */
	XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

	if (stat == X_OK) {

		TYPE2STR_EAPI_XLOCATOR(&pPbag->fields.dest, src_str);
		XDEBUG_EXTBEFORE_1(0u, "XMW_LOCATOR_Copy. src:%s", src_str);

		XMW_LOCATOR_Copy(pDest, &pPbag->fields.dest);

		TYPE2STR_EAPI_XLOCATOR(pDest, dest_str);
		XDEBUG_EXTAFTER_1(0u, "XMW_LOCATOR_Copy. dest:%s", dest_str);
	}

	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS LiveInfo_Pbag_GetXconn(_in_  PBAG_HANDLE handle, _out_ XCONNECTION *pXconn)
{
	XDEBUG_DEFINE_FUNC("LiveInfo_Pbag_GetXconn")
	LIVEINFO_PBAG *pPbag;
	XSTATUS stat = validateForGet(handle, LIVEINFO_PBAG_FIELD_XCONN, pXconn, &pPbag);

	if (stat == X_OK)
		*pXconn = pPbag->fields.xconn;

	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS LiveInfo_Pbag_GetAction(_in_  PBAG_HANDLE handle, _out_ XULONG *pAction)
{
	XDEBUG_DEFINE_FUNC("LiveInfo_Pbag_GetAction")
	LIVEINFO_PBAG *pPbag;
	XSTATUS stat = validateForGet(handle, LIVEINFO_PBAG_FIELD_ACTION, pAction, &pPbag);

	if (stat == X_OK)
		*pAction = pPbag->fields.action;

	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS LiveInfo_Pbag_GetStrategy(_in_  PBAG_HANDLE handle, _out_ XULONG *pStrategy)
{
	XDEBUG_DEFINE_FUNC("LiveInfo_Pbag_GetStrategy")
	LIVEINFO_PBAG *pPbag;
	XSTATUS stat = validateForGet(handle, LIVEINFO_PBAG_FIELD_STRATEGY, pStrategy, &pPbag);

	if (stat == X_OK)
		*pStrategy = pPbag->fields.strategy;

	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS LiveInfo_Pbag_GetStatus(_in_  PBAG_HANDLE handle, _out_ XPVR_LIVE_STATUS *pLive_status)
{
	XDEBUG_DEFINE_FUNC("LiveInfo_Pbag_GetStatus")
	LIVEINFO_PBAG *pPbag;
	XSTATUS stat = validateForGet(handle, LIVEINFO_PBAG_FIELD_LIVE_STATUS, pLive_status, &pPbag);

	if (stat == X_OK)
		*pLive_status = pPbag->fields.live_status;

	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS LiveInfo_Pbag_GetSpeed(_in_  PBAG_HANDLE handle, _out_ XLONG *pSpeed)
{
	XDEBUG_DEFINE_FUNC("LiveInfo_Pbag_GetSpeed")
	LIVEINFO_PBAG *pPbag;
	XSTATUS stat = validateForGet(handle, LIVEINFO_PBAG_FIELD_SPEED, pSpeed, &pPbag);

	if (stat == X_OK)
		*pSpeed = pPbag->fields.speed;

	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS LiveInfo_Pbag_GetPosition(
					_in_  PBAG_HANDLE handle,
					_out_ XLONG *pPosition_in_ms)
{
	XDEBUG_DEFINE_FUNC("LiveInfo_Pbag_GetPosition")
	LIVEINFO_PBAG *pPbag;
	XSTATUS stat = validateForGet(handle,LIVEINFO_PBAG_FIELD_POSITION,pPosition_in_ms,
						&pPbag);

	if (stat == X_OK) {
		*pPosition_in_ms = pPbag->fields.position_in_ms;
	}
	return stat;
}

/*-------------------------------------------------------------------------------*/
/*-------------------------------------------------------------------------------*/

PRVFUNC void setAllFields(
				LIVEINFO_PBAG		*pPbag,
				XLOCATOR			*pSrc,
				XLOCATOR			*pDest,
				XCONNECTION			xconn,
				XULONG				action,
				XULONG				strategy,
				XPVR_LIVE_STATUS	live_status,
				XLONG 				speed,
				XDURATION 			position_in_ms)
{
	XDEBUG_DEFINE_FUNC("setAllFields")

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
	XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";   /* string representing destination */
	XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

	TYPE2STR_EAPI_XLOCATOR(pSrc, src_str);
	XDEBUG_EXTBEFORE_1(0u, "XMW_LOCATOR_Copy. src:%s", src_str);
	
	XMW_LOCATOR_Copy(&pPbag->fields.src, pSrc);
	setFlag(pPbag, LIVEINFO_PBAG_FIELD_SRC);

	TYPE2STR_EAPI_XLOCATOR(&pPbag->fields.src, dest_str);
	XDEBUG_EXTAFTER_1(0u, "XMW_LOCATOR_Copy. dest:%s", dest_str);

	TYPE2STR_EAPI_XLOCATOR(pDest, src_str);
	XDEBUG_EXTBEFORE_1(0u, "XMW_LOCATOR_Copy. src:%s", src_str);

	XMW_LOCATOR_Copy(&pPbag->fields.dest, pDest);
	setFlag(pPbag, LIVEINFO_PBAG_FIELD_DEST);

	TYPE2STR_EAPI_XLOCATOR(&pPbag->fields.dest, dest_str);
	XDEBUG_EXTAFTER_1(0u, "XMW_LOCATOR_Copy. dest:%s", dest_str);

	pPbag->fields.xconn		  = xconn;
	setFlag(pPbag, LIVEINFO_PBAG_FIELD_XCONN);

	pPbag->fields.action	  = action;
	setFlag(pPbag, LIVEINFO_PBAG_FIELD_ACTION);

	pPbag->fields.strategy	  = strategy;
	setFlag(pPbag, LIVEINFO_PBAG_FIELD_STRATEGY);

	pPbag->fields.live_status = live_status;
	setFlag(pPbag, LIVEINFO_PBAG_FIELD_LIVE_STATUS);

	pPbag->fields.speed = speed;
	setFlag(pPbag, LIVEINFO_PBAG_FIELD_SPEED);

	pPbag->fields.position_in_ms = position_in_ms;
	setFlag(pPbag, LIVEINFO_PBAG_FIELD_POSITION);
}

/*-------------------------------------------------------------------------------*/

PRVFUNC void setFlag(LIVEINFO_PBAG *pPbag, LIVEINFO_PBAG_FIELD field)
{
	pPbag->fields.isSet[field] = XTRUE;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC XBOOL getFlag(LIVEINFO_PBAG *pPbag, LIVEINFO_PBAG_FIELD field)
{
	return pPbag->fields.isSet[field];
}

/*-------------------------------------------------------------------------------*/

PRVFUNC XSTATUS validate(PBAG_HANDLE handle)
{
	XDEBUG_DEFINE_FUNC("validate")
	XBOOL isValid;
	XSTATUS stat = Pbag_ValidateHandleWithTag(handle, PBAG_TAG_LIVEINFO, &isValid);
	if ((stat == X_OK) && (isValid == XFALSE))
		stat = XSTATUS_INVALID_HANDLE;

	if (stat != X_OK)
	{
		XDEBUG_WARNING_0(0u,"Invalid handle or wrong tag (not a LIVEINFO pbag)");
	}

	return stat;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC XSTATUS validateForGet(_in_ PBAG_HANDLE handle,	_in_ LIVEINFO_PBAG_FIELD field,
							   _in_ void *parm,			_out_ LIVEINFO_PBAG **ppPbag)
{
	XDEBUG_DEFINE_FUNC("validateForGet")
	XSTATUS stat  = X_OK;

	if (parm == XNULL)
		stat = XSTATUS_NULL_POINTER;

	if (stat == X_OK)
	{
		stat = validateAndRetrievePbag(handle, ppPbag);

		if ((stat == X_OK) && (getFlag(*ppPbag, field) != XTRUE))
			stat = XSTATUS_NOT_INITIALIZED;
	}

	return stat;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC XSTATUS validateAndRetrievePbag(_in_ PBAG_HANDLE handle, LIVEINFO_PBAG **ppPbag)
{
	XSTATUS stat = X_OK;

	stat = validate(handle);
	if (stat == X_OK) {
		stat = retrievePbag(handle, ppPbag);
	}

	return stat;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC XSTATUS retrievePbag(_in_ PBAG_HANDLE handle, LIVEINFO_PBAG **ppPbag)
{
	XSTATUS stat = X_OK;

	*ppPbag = Pbag_GetPbagPtr(handle);
	if (*ppPbag == XNULL) {
		stat = XSTATUS_HANDLE_FAIL;
	}
	return stat;
}
