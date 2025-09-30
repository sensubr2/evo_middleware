/*****************************************************************************
*  Copyright (c) 2021  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : dai-sdk
*  Task/Module Name    : dai-sdk-player
*  File Name           : dai-player-swtsp.h
*  Author              : Manoharan Anbazhagan
*  Originated          :
*  Description         : This file declares the interface provided by SWTSP
*                        (Software Transport Stream Processor).
*
******************************************************************************/

#ifndef IRIS_MPL_LIVE_SWTSP_TSPUSH_H_
#define IRIS_MPL_LIVE_SWTSP_TSPUSH_H_


/******************************************************************************
 *  INCLUDES                                                                  *
 ******************************************************************************/
#include "iris-mpl-live-injection-mgr.h"


/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/******************************************************************************/

/**
 * @DAI_PLAYER_SWTSP
 *
 *
 * @{
 */


/******************************************************************************
 *  TYPEDEFS AND MACROS                                                       *
 ******************************************************************************/


/******************************************************************************
 *  FUNCTION PROTOTYPES                                                       *
 ******************************************************************************/

/******************************************************************************
 *!
 *  \brief      Initialise resources used by IRIS_MPL_LIVE_TSPUSH implementation
 *
 *  \return     IRIS_IMPL_STATUS_OK if successful
 *              IRIS_IMPL_STATUS_FAILED if there were any failures
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_TSPUSH_Init(void);

/******************************************************************************
 *!
 *  \brief      Releases all resources allocated by IRIS_MPL_LIVE_TSPUSH
 *
 *  \return     IRIS_IMPL_STATUS_OK if successful
 *              IRIS_IMPL_STATUS_FAILED if there were any failures
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_TSPUSH_Term(void);

/*****************************************************************************
 *  Function Name : IRIS_MPL_LIVE_TSPUSH_Create
 ****************************************************************************/
 /*!
 *  \brief          Construct SWTSP
 *
 *  \param[in]      session_handle - active session handle
 *  \param[out]     None.
 *
 *  \return         valid SWTSP_INJECTION pointer if successful
 *                  NULL for any errors
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_TSPUSH_Create(DAI_SESSION_HANDLE session_handle,
                                    INJECTION_MGR_HANDLE *p_inj_mgr_hdl);

/*****************************************************************************
 *  Function Name : IRIS_MPL_LIVE_TSPUSH_Configure
 ****************************************************************************/
 /*!
 *  \brief          Prepare SWTSP and required devices for injection.
 *
 *  \param[in]      None.
 *  \param[out]     None.
 *
 *  \return         DAI_PLAYER_STATUS_OK if successful
 *                  DAI_PLAYER_STATUS_FAILURE for any errors
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_TSPUSH_Configure(INJECTION_MGR_HANDLE inj_mgr_hdl);

/*****************************************************************************
 *  Function Name : IRIS_MPL_LIVE_TSPUSH_Run
 ****************************************************************************/
 /*!
 *  \brief          Run SWTSP and configured devices for injection.
 *
 *  \param[in]      None.
 *  \param[out]     None.
 *
 *  \return         DAI_PLAYER_STATUS_OK if successful
 *                  DAI_PLAYER_STATUS_FAILURE for any errors
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_TSPUSH_Run(INJECTION_MGR_HANDLE inj_mgr_hdl);

/*****************************************************************************
 *  Function Name : IRIS_MPL_LIVE_TSPUSH_Stop
 ****************************************************************************/
 /*!
 *  \brief          Stop SWTSP and configured devices.
 *
 *  \param[in]      None.
 *  \param[out]     None.
 *
 *  \return         DAI_PLAYER_STATUS_OK if successful
 *                  DAI_PLAYER_STATUS_FAILURE for any errors
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_TSPUSH_Stop(INJECTION_MGR_HANDLE inj_mgr_hdl);

/*****************************************************************************
 *  Function Name : IRIS_MPL_LIVE_TSPUSH_Free
 ****************************************************************************/
 /*!
 *  \brief          Free SWTSP and configured devices.
 *
 *  \param[in]      None.
 *  \param[out]     None.
 *
 *  \return         DAI_PLAYER_STATUS_OK if successful
 *                  DAI_PLAYER_STATUS_FAILURE for any errors
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_TSPUSH_Free(INJECTION_MGR_HANDLE inj_mgr_hdl);

/*****************************************************************************
 *  Function Name : IRIS_MPL_LIVE_TSPUSH_Destroy
 ****************************************************************************/
 /*!
 *  \brief          Terminate SWTSP and free all resources
 *
 *  \param[in]      p_swtsp_injection - valid pointer swtsp struct.
 *  \param[out]     None.
 *
 *  \return         DAI_PLAYER_STATUS_OK if successful
 *                  DAI_PLAYER_STATUS_FAILURE for any errors
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_TSPUSH_Destroy(INJECTION_MGR_HANDLE inj_mgr_hdl);

/*****************************************************************************
 *  Function Name : IRIS_MPL_LIVE_TSPUSH_ConfigComponent
 ****************************************************************************/
 /*!
 *  \brief          Set the selected audio and video component data.
 *
 *  \param[in]      p_config_comp_data - ptr of configure component data.
 *  \param[out]     None.
 *
 *  \return         DAI_PLAYER_STATUS_OK if successful
 *                  DAI_PLAYER_STATUS_FAILURE for any errors
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_TSPUSH_ConfigComponent(INJECTION_MGR_HANDLE inj_mgr_hdl,
                                INJMGR_CONFIG_COMP_DATA *p_config_comp_data);

/*****************************************************************************
 *  Function Name : IRIS_MPL_LIVE_TSPUSH_EnableComponent
 ****************************************************************************/
 /*!
 *  \brief          Enable the requested component for injection.
 *
 *  \param[in]      p_comp_data - component data to enable
 *  \param[out]     None.
 *
 *  \return         DAI_PLAYER_STATUS_OK if successful
 *                  DAI_PLAYER_STATUS_FAILURE for any errors
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_TSPUSH_EnableComponent(INJECTION_MGR_HANDLE inj_mgr_hdl,
                                            E_IRIS_MPL_COMP_TYPE comp_type);

/*****************************************************************************
 *  Function Name : IRIS_MPL_LIVE_TSPUSH_DisableComponent
 ****************************************************************************/
 /*!
 *  \brief          Disable the requested component for injection.
 *
 *  \param[in]      p_comp_data - component data to disable.
 *  \param[out]     None.
 *
 *  \return         DAI_PLAYER_STATUS_OK if successful
 *                  DAI_PLAYER_STATUS_FAILURE for any errors
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_TSPUSH_DisableComponent(INJECTION_MGR_HANDLE inj_mgr_hdl,
                                            E_IRIS_MPL_COMP_TYPE comp_type);

/*****************************************************************************
*  Function Name : IRIS_MPL_LIVE_TSPUSH_GetCompStatus
****************************************************************************/
/*!
*  \brief          Get the current status of given component type.
*
*  \param[in]      p_this - SWTSP Injection ptr.
*  \param[in]      comp_type - component type to query status of.
*
*  \return         status of given component type
*
*****************************************************************************/
E_IRIS_MPL_LIVE_COMP_STATUS IRIS_MPL_LIVE_TSPUSH_GetCompStatus(INJECTION_MGR_HANDLE inj_mgr_hdl,
                                            E_IRIS_MPL_COMP_TYPE comp_type);


/*****************************************************************************
 *  Function Name : IRIS_MPL_LIVE_TSPUSH_ClockPrimed
 ****************************************************************************/
 /*!
 *  \brief          Notify clock is primed status
 *
 *  \param[in]      Injection handle.
 *  \param[out]     None.
 *
 *  \return         DAI_PLAYER_STATUS_OK if successful
 *                  DAI_PLAYER_STATUS_FAILURE for any errors
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_TSPUSH_ClockPrimed(INJECTION_MGR_HANDLE inj_mgr_hdl);

/*****************************************************************************
 *  Function Name : IRIS_MPL_LIVE_TSPUSH_FramePresented
 ****************************************************************************/
 /*!
 *  \brief          Notify frame presented status
 *
 *  \param[in]      Injection handle.
 *  \param[out]     None.
 *
 *  \return         DAI_PLAYER_STATUS_OK if successful
 *                  DAI_PLAYER_STATUS_FAILURE for any errors
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_TSPUSH_FramePresented(INJECTION_MGR_HANDLE inj_mgr_hdl);


/*****************************************************************************
 *  Function Name : IRIS_MPL_LIVE_TSPUSH_Reset
 ****************************************************************************/
 /*!
 *  \brief          Reset the SWTSP.
 *
 *  \param[in]      None.
 *  \param[out]     None.
 *
 *  \return         DAI_PLAYER_STATUS_OK if successful
 *                  DAI_PLAYER_STATUS_FAILURE for any errors
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_TSPUSH_Reset(INJECTION_MGR_HANDLE inj_mgr_hdl);

/******************************************************************************
 *!
 *  \brief      Disables filtering of LIVE input for given component type
 *
 *  \return     IRIS_IMPL_STATUS_OK if successful
 *              IRIS_IMPL_STATUS_FAILED if there were any failures
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_TSPUSH_DisableInputFiltering(
                                            INJECTION_MGR_HANDLE inj_mgr_hdl,
                                            E_IRIS_MPL_COMP_TYPE comp_type);

/******************************************************************************
 *!
 *  \brief      Enables filtering of LIVE input for given component type
 *
 *  \return     IRIS_IMPL_STATUS_OK if successful
 *              IRIS_IMPL_STATUS_FAILED if there were any failures
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_TSPUSH_EnableInputFiltering(
                                            INJECTION_MGR_HANDLE inj_mgr_hdl,
                                            E_IRIS_MPL_COMP_TYPE comp_type);


/** @} IRIS_MPL_LIVE_SWTSP_TSPUSH */

#ifdef __cplusplus
}
#endif

#endif /* #ifndef IRIS_MPL_LIVE_SWTSP_TSPUSH_H_ */
