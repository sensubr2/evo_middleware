/*****************************************************************************\
Copyright (c) NDS Limited 2005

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
  \Purpose: defines XT-T048 API between XTV services and middleware

\*****************************************************************************/


#ifndef XINIT_H
#define XINIT_H

#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include "xtvtypes.h"	/* common XTV types */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************/
/** @addtogroup x48_init  */
/* @{ */
/* Running Stages definitions section */

/** @brief Running Stages*/
typedef enum XINIT_RUN_STAGE_
{
    E_XINIT_RUN_STAGE_UNDEF = 0, /*!< @brief Undefined value*/

    E_XINIT_RUN_STAGE_DRIVERS_READY , /*!< @brief Drivers are ready. At this point XTV low level components can be initialized. */
    E_XINIT_RUN_STAGE_MW_READY , /*!< @brief MW is ready, but application didn't yet start. At this point XTV high level components can be initialized. */
    E_XINIT_RUN_STAGE_TIME_AVAILABLE , /*!< @brief Time is available in the system. */
    E_XINIT_RUN_STAGE_SI_INFO_AVAILABLE , /*!< @brief Service information is available in the system. */
    E_XINIT_RUN_STAGE_RECORD_PERMITTED, /*!< @brief MW is ready to start recording. */
    E_XINIT_RUN_STAGE_SHUTDOWN, /*!< @brief MW needs to shutdown XTV components. */

    E_XINIT_RUN_STAGE_LAST /*!< @brief Dummy last value. */
} XINIT_RUN_STAGE;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*********************************************************************/
/* Init functions section */
																					/* \XRPC_OFF */
/*===========================================================================*/
/** @brief Called by the MW to initiate XTV running stage.
    @param[in] run_stage The running stage the MW is triggering.
    @param[in] reserved Reserved for future use.
    @return XSTATUS_OK if XTV had finished that running stage successfully and synchronously.
    @return XSTATUS_ASYNCHRONOUS if XTV will execute that stage asynchronously. In this case, once XTV
	had finished, it will call XINIT_XTVServicesMWRunStageComplete()

    @Called_By Middleware
*/
XSTATUS XINIT_MWXTVServicesEnterRunStage(	_in_		XINIT_RUN_STAGE	run_stage,
										_in_		void			*reserved		/* \XRPC IN */ );
/*===========================================================================*/

/*===========================================================================*/
/** @brief Notify MW that XTV had completed its running stage.
    @param[in] run_stage The running stage that XTV had finished executing.
    @param[in] reserved Reserved for future use
   @return void
    @see X48_XTVServicesMWEnterRunStage()

    @Called_By XTV PVR Services
*/
void XINIT_XTVServicesMWRunStageCompleted(	_in_		XINIT_RUN_STAGE	run_stage,
										_in_		void			*reserved		/* \XRPC IN */ );
/*===========================================================================*/

/* @} */

/* \XRPC_ON */
#ifdef __cplusplus
}
#endif

#endif  /* XINIT_H */


