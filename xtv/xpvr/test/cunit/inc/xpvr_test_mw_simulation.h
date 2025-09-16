/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
/*****************************************************************************\
  \Purpose: 

  
\*****************************************************************************/


/*  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/
#ifndef XPVT_TEST_MW_SIMULATION_H
#define XPVT_TEST_MW_SIMULATION_H
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>

/* project include files */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define PVR_TESTS_MSG_CLASS       666  // class for special pvr msg's (other than the regular xtv_send_msg

#define PVR_TESTS_MSG_TYPE_FUNC      0x7001 // msg's of function calls to MW

#define FMSG XMSG		
#define FMSG_P_FPARAM(_msg) ((_msg)->info.vfp[1]) // pointer in the msg to function parameters struct
#define FMSG_FUNC_NAME(_msg) ((_msg)->info.s[1])  // pointer to index of function name
#define XMW_ConnConfigure_func 1  //  indexes of all xmw functions to be called from pvr. the index is stored in the function
								   //  message at info.s[1]	
#define XMW_ConnRun_func			2
#define XMW_ConnStop_func			3
#define XMW_ConnFree_func		4
#define XMW_SetPos_func				5
#define XMW_SetSpeed_func			6
#define XMW_GetPos_func				7
#define XMW_SelAVSvc_func			8




 
#define FMSG_SOURCE(_msg) ((_msg)->info.s[0])     // Used to make sure xmw function calls are
												  // dealt with in the msg queue only after concurrent
												  // pvr msg's. 0 = pvr, 1= gms 2=MW

/* Struct of function parameters to be sent in function msgs */
typedef struct _PVR_TESTS_MW_FPARAMS
{
			XCONNID		conn_id;
			const XLOCATOR	*src;                  
			const XLOCATOR	*dest;
			XCONNECTION   *pNew_connection;
			XCONNECTION	existing_connection;
			XRESOURCE_TYPE	resource_to_share;
			XLONG speed_or_pos;/*Based on MW api Set_speed or Set_pos*/
			XULONG		request_tag;/*For set_pos & set_speed API*/
} PVR_TESTS_MW_FPARAMS;
























/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief Initializes middle ware simulation including interface to gms component
    @param[in]	none
    @param[out] none
	@return		none
*/
PUBFUNC void PVR_TESTS_MW_init(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Sets the function parameters struct pointed by pParams with all the input params
    @param[in] pParams				pointer to parameter struct
    @param[in] conn_id				struct params
    @param[in] src_cfg				struct params
    @param[in] pNew_connection		struct params
    @param[in] existing_connection	struct params
    @param[in] resource_to_share	struct params
	@param[out] pParams				pointer to parameter struct
	@return XSTATUS_ERROR			if pParams point to XNULL
	@return XSTATUS_OK				else	
*/
PUBFUNC XSTATUS PVR_TESTS_MW_SetPfparams(_in_ _out_ PVR_TESTS_MW_FPARAMS* pParams,
							   _in_ XCONNID conn_id,
							   _in_ const XLOCATOR* src_cfg,
							   _in_ const XLOCATOR* dest_cfg,
							   _in_ XCONNECTION *pNew_connection,
							   _in_ XCONNECTION existing_connection,
							   _in_ XRESOURCE_TYPE resource_to_share,
							   _in_ XLONG speed_or_pos,
							   _in_ XULONG		request_tag);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Assigns running numbers for new XCONNECTIONs
    @param[in]	pNew_connection		pointer to new XCONNECTION
    @param[out] pNew_connection		pointer to new XCONNECTION
	@return		XSTATUS_ERROR		if pNew_connection point to XNULL
	@return		XSTATUS_OK			else	
*/
PUBFUNC XSTATUS PVR_TESTS_MW_GetNewXconn(_in_ XCONNECTION * pNew_connection);
/*===========================================================================*/

/*===========================================================================*/
/** @brief MW simulator for XMW_CONN_Configure.  Simulates according to 
			scenarios SCENARIO_FLAGS struct
	@param[in] conn_id				ID of the connection to be configured
    @param[in] src_cfg				Source of the connection
    @param[in] dest_cfg				Destination of the connection
    @param[out] pNew_connection		Unique handle that identifies this configuration
    @param[in] existing_connection  Existing xconnection to share a resource	with;
									for non-sharing == #XCONNECTION_INVALID
    @param[in] resource_to_share	bit mask of which type of resource to share. This
 									parameter could be the source of the existing_connection,
									the destination of the existing_connection, or both of them.
    @return #XSTATUS_OK             Upon successful completion.
    @return #XSTATUS_ASYNCHRONOUS	If a notification is expected to follow.
    @return #XSTATUS_IN_USE			If the required resources are in use.
    @return Other #XSTATUS value	if an error occurred.
*/
PUBFUNC XSTATUS PVR_TESTS_MW_ConnConfigure (	_in_ XCONNID		conn_id,
										_in_ const XLOCATOR	*src_cfg,                  
										_in_ const XLOCATOR	*dest_cfg,
										_out_ XCONNECTION   *pNew_connection,
										_in_ XCONNECTION	existing_connection,
										_in_ XRESOURCE_TYPE	resource_to_share);
/*===========================================================================*/

/*===========================================================================*/
/** @brief MW simulator for XMW_CONN_Run.  Simulates according to 
			scenarios SCENARIO_FLAGS struct
	@param[in] connection			Connection to be activated
    @return #XSTATUS_OK				Upon successful completion.
    @return #XSTATUS_ASYNCHRONOUS	If a notification is expected to follow
    @return Other #XSTATUS value	if an error occurred.
*/
PUBFUNC XSTATUS PVR_TESTS_MW_ConnRun (_in_ XCONNECTION connection);
/*===========================================================================*/

/*===========================================================================*/
/** @brief MW simulator for XMW_CONN_Stop.  Simulates according to 
			scenarios SCENARIO_FLAGS struct
	@param[in] connection			Connection to be stopped
    @param[in] stop_mode			How to stop the connection
    @return #XSTATUS_OK				Upon successful completion.
    @return #XSTATUS_ASYNCHRONOUS	If a notification is expected to follow
    @return Other #XSTATUS value	if an error occurred.
*/
PUBFUNC XSTATUS PVR_TESTS_MW_ConnStop (_in_ XCONNECTION    connection,
								 _in_ XSTOP_MODE     stop_mode);
/*===========================================================================*/

/*===========================================================================*/
/** @brief MW simulator for XMW_CONN_FreeConn.  Simulates according to 
			scenarios SCENARIO_FLAGS struct
	@param[in] connection			Connection to be freed
    @return #XSTATUS_OK				Upon successful completion.
    @return Other #XSTATUSvalue		if an error occurred.
*/
PUBFUNC XSTATUS PVR_TESTS_MW_FreeConn (_in_ XCONNECTION	connection);
/*===========================================================================*/

/** @brief MW simulator for XMW_CONN_SetPosition.  Simulates according to 
			scenarios SCENARIO_FLAGS struct
	@param[in] connection			Connection for which pos needs to be set
	@param[in] from_where : The offset type (beginning, current or end)
	  @param[in] position_milli  The position to set, in milliseconds
	 @param[in] request_tag  A tag identifying the request, to be used when returning the response in a notification
    @return #XSTATUS_OK				Upon successful completion.
    @return Other #XSTATUSvalue		if an error occurred.
*/

PUBFUNC XSTATUS PVR_TESTS_MW_SetPos (_in_ XCONNECTION connection,_in_ XPOSITION_OFFSET from_where,_in_ XDURATION position_milli,_in_ XULONG request_tag);
/*===========================================================================*/



/*===========================================================================*/

/** @brief MW simulator for XMW_CONN_SetSpeed.  Simulates according to 
			scenarios SCENARIO_FLAGS struct
	@param[in] connection			Connection for which speed needs to be set
	@param[in] request_tag	Tag identifying the request; to be used when returning the response in a notification
	@return #XSTATUS_OK 			Upon successful completion.
	@return #XSTATUS_ASYNCHRONOUS if a notification is expected to follow
	@return Other #XSTATUS value if an error occurred.
	
*/

PUBFUNC XSTATUS PVR_TESTS_MW_SetSpeed (_in_ XCONNECTION connection,_in_ XLONG speed,_in_ XULONG request_tag);

/*===========================================================================*/
/** @brief MW simulator for XMW_CONN_GetPosition.  Simulates asynchronous call.
	@param[in] connection			Connection for which pos needs to be set
	  @param[out] position_milli  The position to Get, in milliseconds
	 @param[in] request_tag  A tag identifying the request, to be used when returning the response in a notification
    @return #XSTATUS_OK				Upon successful completion.
    @return Other #XSTATUSvalue		if an error occurred.
*/

PUBFUNC XSTATUS PVR_TESTS_MW_GetPos (_in_ XCONNECTION connection, _in_ XULONG request_tag, _out_ XDURATION *position_milli);

/*===========================================================================*/

/*===========================================================================*/
/** @brief Find whether the XMW_SelectAVService is called in the flow.
*/
PUBFUNC XBOOL PVR_TESTS_MW_Get_XMWSelectAVServiceIsCalled(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief reset the value of XMWSelectAVSvc_Is_Called.
*/
PUBFUNC void PVR_TESTS_MW_Set_XMWSelectAVServiceIsCalled(XBOOL val);
/*===========================================================================*/
/*===========================================================================*/
/** @brief Reset the values that has been used in the current test case           
*/
PUBFUNC void PVR_TESTS_MW_terminate(void);

/*===========================================================================*/
#endif
