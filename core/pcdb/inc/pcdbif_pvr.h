/*****************************************************************************
*  Copyright (c) 2009  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name           : PCDB
*  Task/Module Name       :
*  File Name              : PCDBIF_PVR
*  Author                 : Sahana Vadwa
*  Originated             :
*
*  Description            : This file provides the required interface for accessing the PCDB component 
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

#ifndef _PCDBIF_PVR_H
#define _PCDBIF_PVR_H

#ifdef __cplusplus
extern "C" {
#endif

#include "xtvtypes.h"
#include "xtvser_common.h"
#include "systemstring.h"
#include "systemutil_dlist.h"


/** @addtogroup Retrieve Results */
/*! @{ */

/*******************************************************************************
*
*  Function Name : PCDB_PVR_StartRetriveResultForProgId
*
*******************************************************************************/
/*!
    \brief This function is used to inform PCDB that clients would start to fetch results for that
      particular program id in pvr mode.

    \param[in] session_handle Handle to the session for which result retrival is started.
    \param[in] program_id id for which result retrival is started.
    \param[in] eCallBk_type, specifies if called from pcdb thread or client thread

    \return XSTATUS_OK on successful execution.
    \return XSTATUS_INVALID_HANDLE wrong session handle.
    \return XSTATUS_PARAM_ERROR wrong program ID / DB not available.
    \return XSTATUS_PCDB_OUT_OF_MEMORY out of memory.
*/
XSTATUS PCDB_PVR_StartRetriveResultForProgId (
                                _in_ const PCDB_SESSION_HANDLE session_handle,
                                _in_ const XPROGRAM_ID         program_id,
                                _in_ PCDB_CALLBACK_TYPE        eCallBk_type);
/*! @} */

#ifdef XTVSER_FEATURE_XTAG
/** @addtogroup Retrieve Results */
/*! @{ */

/*******************************************************************************
*
*  Function Name : PCDB_PVR_StartRetriveResultForTagHdl
*
*******************************************************************************/
/*!
    \brief This function is used to inform PCDB that clients would start to fetch results for that
      particular tag handle in pvr mode.

    \param[in] session_handle Handle to the session for which result retrival is started.
    \param[in] tag_hdl id for which result retrival is started.
    \param[in] eCallBk_type, specifies if called from pcdb thread or client thread

    \return XSTATUS_OK on successful execution.
    \return XSTATUS_INVALID_HANDLE wrong session handle.
    \return XSTATUS_PARAM_ERROR wrong program ID / DB not available.
    \return XSTATUS_PCDB_OUT_OF_MEMORY out of memory.
*/
XSTATUS PCDB_PVR_StartRetriveResultForTagHdl (
                                _in_ const PCDB_SESSION_HANDLE session_handle,
                                _in_ const XULONG              tag_hdl,
                                _in_ PCDB_CALLBACK_TYPE        eCallBk_type);
/*! @} */

/** @addtogroup Retrieve Results */
/*! @{ */

/*******************************************************************************
*
*  Function Name : PCDB_PVR_StopRetriveResultForTagHdl
*
*******************************************************************************/
/*!
    \brief This function is used to inform PCDB that clients would stop to fetch results for that
      particular tag handle in pvr mode.

    \param[in] session_handle Handle to the session for which result retrival is started.
    \param[in] tag_hdl id for which result retrival is started.
    \param[in] eCallBk_type, specifies if called from pcdb thread or client thread

    \return XSTATUS_OK on successful execution.
    \return XSTATUS_INVALID_HANDLE wrong session handle.
    \return XSTATUS_PARAM_ERROR wrong program ID / DB not available.
    \return XSTATUS_PCDB_OUT_OF_MEMORY out of memory.
*/
XSTATUS PCDB_PVR_StopRetriveResultForTagHdl (
                                _in_ const PCDB_SESSION_HANDLE session_handle,
                                _in_ const XULONG              tag_hdl,
                                _in_ PCDB_CALLBACK_TYPE        eCallBk_type);
/*! @} */


#endif
/** @addtogroup Retrieve Results */
/*! @{ */

/*******************************************************************************
*
*  Function Name : PCDB_PVR_StopRetriveResultForProgId
*
*******************************************************************************/
/*!
    \brief This function is used to inform PCDB that clients have completed the result retrival for that
    particular program id.

    \param[in] session_handle Handle to the session for which result retrival is started.
    \param[in] program_id id for which result retrival is started.
    \param[in] eCallBk_type, specifies if called from pcdb thread or client thread

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.
*/

XSTATUS PCDB_PVR_StopRetriveResultForProgId (
                                _in_ const PCDB_SESSION_HANDLE session_handle,
                                _in_ const XPROGRAM_ID         program_id,
                                _in_ PCDB_CALLBACK_TYPE        eCallBk_type);
/*! @} */

/** @addtogroup Retrieve Results */
/*! @{ */

/*******************************************************************************
*
*  Function Name : PCDB_PVR_GetPropData
*
*******************************************************************************/
/*!
    \brief This api is called by clients when they need to retrive the data property of all the search results.

    \param[in] session_handle Handle to the session for which the result is needed.
    \param[in] prop_num Id Property to get.
    \param[in] programId Event for which the property is needed.
    \param[in] pData Data for the requested property
                The length field of the XDATA* parameter that is passed in by the caller is the available space for data as
                allocated by the caller and should not exceed the maximum length of the property.

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.

    This api should be called by clients after calling the api PCDB_StartRetriveResultForProgId for that particular
    program id.
*/
XSTATUS PCDB_PVR_GetPropData (
                            _in_ const PCDB_SESSION_HANDLE session_handle,
                            _in_ XPROGRAM_ID program_id,
                            _in_ PCDB_PROP prop_num,
                            _out_ XDATA *pData);
/*! @} */

/*! @{ */

/*******************************************************************************
*
*  Function Name : PCDB_PVR_GetPropString
*
*******************************************************************************/
/*!
    \brief This api is called by clients when they need to retrive the string property of all the search results.
           will support both system string and plain string

    \param[in] session_handle Handle to the session for which the result is needed.
    \param[in] prop_num Id Property to get.
    \param[in] programId Event for which the property is needed.
    \param[in_out] pStr String contained in the property, need to fill the "string type" in it while calling

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.

    This api should be called by clients after calling the api PCDB_StartRetriveResultForProgId for that particular
    program id.
*/
XSTATUS PCDB_PVR_GetPropString (
                            _in_ const PCDB_SESSION_HANDLE session_handle,
                            _in_ XPROGRAM_ID program_id,
                            _in_ PCDB_PROP prop_num,
                            _in_out_ PCDB_STRING_DATA *pStr);
/*! @} */

/*! @{ */

/*******************************************************************************
*
*  Function Name : PCDB_PVR_GetPropLong
*
*******************************************************************************/
/*!
    \brief This api is called by clients when they need to retrive the long property of all the search results.

    \param[in] session_handle Handle to the session for which the result is needed.
    \param[in] prop_num Id Property to get.
    \param[in] programId Event for which the property is needed.
    \param[in] pVal The value of the given property.

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.

    This api should be called by clients after calling the api PCDB_StartRetriveResultForProgId for that particular
    program id.
*/
PUBFUNC XSTATUS PCDB_PVR_GetPropLong (
                            _in_ const PCDB_SESSION_HANDLE session_handle,
                            _in_ XPROGRAM_ID program_id,
                            _in_ PCDB_PROP prop_num,
                            _out_ XULONG *pVal );
/*! @} */

/*! @{ */

/*******************************************************************************
*
*  Function Name : PCDB_PVR_GetPropShort
*
*******************************************************************************/
/*!
    \brief This api is called by clients when they need to retrive the shiort property of all the search results.

    \param[in] session_handle Handle to the session for which the result is needed.
    \param[in] prop_num Id Property to get.
    \param[in] programId Event for which the property is needed.
    \param[in] pVal The value of the given property.

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.

    This api should be called by clients after calling the api PCDB_StartRetriveResultForProgId for that particular
    program id.
*/
PUBFUNC XSTATUS PCDB_PVR_GetPropShort (
                            _in_ const PCDB_SESSION_HANDLE session_handle,
                            _in_ XPROGRAM_ID program_id,
                            _in_ PCDB_PROP prop_num,
                            _out_ XUSHORT *pVal );
/*! @} */

/*! @{ */

/*******************************************************************************
*
*  Function Name : PCDB_PVR_GetPropChar
*
*******************************************************************************/
/*!
    \brief This api is called by clients when they need to retrive the char property of all the search results.

    \param[in] session_handle Handle to the session for which the result is needed.
    \param[in] prop_num Id Property to get.
    \param[in] programId Event for which the property is needed.
    \param[in] pVal The value of the given property.

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.

    This api should be called by clients after calling the api PCDB_StartRetriveResultForProgId for that particular
    program id.
*/
PUBFUNC XSTATUS PCDB_PVR_GetPropChar (
                            _in_ const PCDB_SESSION_HANDLE session_handle,
                            _in_ XPROGRAM_ID program_id,
                            _in_ PCDB_PROP prop_num,
                            _out_ XUCHAR *pVal );
/*! @} */
/*! @{ */

/*******************************************************************************
*
*  Function Name : PCDB_PVR_GetPropXI64
*
*******************************************************************************/
/*!
    \brief This api is called by clients when they need to retrive the XI64 property of all the search results.

    \param[in] session_handle Handle to the session for which the result is needed.
    \param[in] prop_num Id Property to get.
    \param[in] programId Event for which the property is needed.
    \param[in] pVal The value of the given property.

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.

    This api should be called by clients after calling the api PCDB_StartRetriveResultForProgId for that particular
    program id.
*/

XSTATUS PCDB_PVR_GetPropXI64 (  _in_ const PCDB_SESSION_HANDLE session_handle,
							_in_ XPROGRAM_ID program_id,
							_in_ PCDB_PROP prop_num,
							_out_ XI64 *pVal );
/*! @} */


/*! @{ */

/*******************************************************************************
*
*  Function Name : PCDB_PVR_GetPropBool
*
*******************************************************************************/
/*!
    \brief This api is called by clients when they need to retrive the bool property of all the search results.

    \param[in] session_handle Handle to the session for which the result is needed.
    \param[in] prop_num Id Property to get.
    \param[in] programId Event for which the property is needed.
    \param[in] pVal The value of the given property.

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.

    This api should be called by clients after calling the api PCDB_StartRetriveResultForProgId for that particular
    program id.
*/

XSTATUS PCDB_PVR_GetPropBool (
                            _in_ const PCDB_SESSION_HANDLE session_handle,
                            _in_ XPROGRAM_ID program_id,
                            _in_ PCDB_PROP prop_num,
                            _out_ XBOOL *pVal );
/*! @} */

#ifdef __cplusplus
}
#endif

#endif //_PCDBIF_PVR_H
