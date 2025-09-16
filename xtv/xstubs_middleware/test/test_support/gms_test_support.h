/*****************************************************************************\
  Copyright (c) NDS Limited 2007
  
  P R O P R I E T A R Y & C O N F I D E N T I A L
  
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited.
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  */
/*****************************************************************************\
  \Purpose: 

  
\*****************************************************************************/


#ifndef GMS_TEST_SUPPORT_H
#define GMS_TEST_SUPPORT_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "xtvtypes.h"
#include "xtvser_common.h"
#include "xt_t048.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*! Public GMS XSTATUS values (500 - 599) */
#define XSTATUS_GMS_TIME_MODE_NOT_SUPPORTED		((XSTATUS)(500))	/*!< @brief ERROR -   */

#define GMS_MAX_HANDLE_MSG_FUNCTIONS				10

#define GMS_TIME_MODE_SYS_TIME					1
#define GMS_TIME_MODE_USER_TIME_FIX				2
#define GMS_TIME_MODE_USER_TIME_PROGRESSIVE			3

typedef void (*GMS_INIT_FUNC)(void);
typedef XBOOL (*GMS_HANDLE_MSG_FUNC)( _in_ XMSG * msg);

typedef  XSTATUS (*GMS_CONN_CONFIGURE_CALLBACK)(_in_ XCONNID		conn_id,
						_in_ const XLOCATOR*	src_cfg,                  
						_in_ const XLOCATOR*	dest_cfg,
						_out_ XCONNECTION*	pNew_connection,
						_in_ XCONNECTION	existing_connection,
						_in_ XRESOURCE_TYPE	resource_to_share);

typedef XSTATUS (*GMS_CONN_RUN_CALLBACK)(_in_ XCONNECTION	connection);

typedef XSTATUS (*GMS_CONN_STOP_CALLBACK)(_in_ XCONNECTION	connection,
					  _in_ XSTOP_MODE	stop_mode);

typedef XSTATUS (*GMS_CONN_FREE_CONN_CALLBACK)(_in_ XCONNECTION	connection);

typedef XSTATUS (*GMS_CONN_SET_POS_CALLBACK)(_in_ XCONNECTION	connection,
													_in_ XPOSITION_OFFSET from_where,
													_in_ XDURATION position_milli,
													_in_ XULONG request_tag);

typedef XSTATUS (*GMS_CONN_SET_SPEED_CALLBACK)(_in_ XCONNECTION	connection,
													_in_ XLONG speed,
													_in_ XULONG request_tag);

typedef XSTATUS (*GMS_CONN_GET_POS_CALLBACK)(_in_ XCONNECTION	connection,
													_in_ XULONG request_tag,
													_in_ XDURATION *pPosition_milli);

typedef XSTATUS (*GMS_CONN_SELECT_AV_SERVICE)(_in_ XCONNECTION xconnection , 
													_in_ XLOCATOR *src_cfg);

typedef enum _GMS_STUBS_TYPE
{
	E_GMS_STUBS_TYPE_ASSERT = 0,
	E_GMS_STUBS_TYPE_USER_TEST
} GMS_STUBS_TYPE;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

#ifdef GMS_IN_COMPONENT_MODE
/*===========================================================================*/
/** @brief Initialize the GMS module.
    @return void
*/
PUBFUNC void GMS_Init(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Register init Function, that will be call from the control task.
    @param[in] init_func Init callback Function
    @return void
*/
PUBFUNC void GMS_RegisterInitFunc(_in_ GMS_INIT_FUNC init_func);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Register a dispatcher Function, to receive messages from the control task.
    @param[in] dispatcher  handle msg (dispatcher) callback Function
    @return void
*/
PUBFUNC void GMS_RegisterDispatcherFunc(_in_ GMS_HANDLE_MSG_FUNC dispatcher);
/*===========================================================================*/

#endif /* GMS_IN_COMPONENT_MODE */

/*===========================================================================*/
/** @brief Change the GMS time mode.
    @param[in] time_mode  the new time mode
				GMS_TIME_MODE_SYS_TIME			Time set by system time (real time) 
				GMS_TIME_MODE_USER_TIME_FIX		Time set onlt by user - time dos not progress 
				GMS_TIME_MODE_USER_TIME_PROGRESSIVE	Time progress by system time but can also be change by user
    @return XSTATUS_OK if ok, 
			XSTATUS_GMS_TIME_MODE_NOT_SUPPORTED - the new time mode not supported by GMS  
*/
PUBFUNC XSTATUS GMS_SetTimeMode(_in_ int time_mode);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Freeze the clock. Work only in GMS_TIME_MODE_USER_TIME_PROGRESSIVE mode.
    @return void 
*/
PUBFUNC void GMS_FreezeTime(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Set the new time the clock. Work only in GMS_TIME_MODE_USER_TIME_PROGRESSIVE mode.
	@param[in] sec  
	@param[in] milli  
    @return void 
	@note Work in GMS_TIME_MODE_USER_TIME_FIX, and GMS_TIME_MODE_USER_TIME_PROGRESSIVE modes
*/
PUBFUNC void GMS_TimeJumpForward(_in_ int sec, 	
				 _in_ int milli);
/*===========================================================================*/


/*===========================================================================*/

/* @brief Reset the dispatcher count for every test case. so that 
           every test case starts from the beginning.
       @param[in] void
   @return void
*/

PUBFUNC void GMS_ResetDispatcherCount(void);

/*===========================================================================*/

#endif /* GMS_TEST_SUPPORT_H */

