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
*  File Name           : dai-player-swesp.h
*  Author              :
*  Originated          :
*  Description         : This file declares the interface provided by SWESP
*                        (Software Elementary Stream Processor).
*
******************************************************************************/

#ifndef IRIS_MPL_LIVE_SWESP_ESPULL_H_
#define IRIS_MPL_LIVE_SWESP_ESPULL_H_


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
 * @IRIS_MPL_LIVE_SWESP_ESPULL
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
 *  \brief      Initialise resources used by IRIS_MPL_LIVE_ESPULL implementation
 *
 *  \return     IRIS_IMPL_STATUS_OK if successful
 *              IRIS_IMPL_STATUS_FAILED if there were any failures
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_ESPULL_Init(void);

/******************************************************************************
 *!
 *  \brief      Releases all resources allocated by IRIS_MPL_LIVE_ESPULL
 *
 *  \return     IRIS_IMPL_STATUS_OK if successful
 *              IRIS_IMPL_STATUS_FAILED if there were any failures
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_ESPULL_Term(void);

/*****************************************************************************
 *  Function Name : IRIS_MPL_LIVE_ESPULL_Create
 ****************************************************************************/
 /*!
 *  \brief          Construct SWESP
 *
 *  \param[in]      session_handle - active session handle
 *  \param[out]     p_inj_mgr_hdl - Injection manager handle
 *
 *  \return         valid SWTSP_INJECTION pointer if successful
 *                  NULL for any errors
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_ESPULL_Create(DAI_SESSION_HANDLE session_handle,
                                    INJECTION_MGR_HANDLE *p_inj_mgr_hdl);

/*****************************************************************************
 *  Function Name : IRIS_MPL_LIVE_ESPULL_Configure
 ****************************************************************************/
 /*!
 *  \brief          Prepare SWESP and required devices for injection.
 *
 *  \param[in]      None.
 *  \param[out]     None.
 *
 *  \return         DAI_PLAYER_STATUS_OK if successful
 *                  DAI_PLAYER_STATUS_FAILURE for any errors
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_ESPULL_Configure(INJECTION_MGR_HANDLE inj_mgr_hdl);

/*****************************************************************************
 *  Function Name : IRIS_MPL_LIVE_ESPULL_Run
 ****************************************************************************/
 /*!
 *  \brief          Run SWESP and configured devices for injection.
 *
 *  \param[in]      None.
 *  \param[out]     None.
 *
 *  \return         DAI_PLAYER_STATUS_OK if successful
 *                  DAI_PLAYER_STATUS_FAILURE for any errors
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_ESPULL_Run(INJECTION_MGR_HANDLE inj_mgr_hdl);

/*****************************************************************************
 *  Function Name : IRIS_MPL_LIVE_ESPULL_Stop
 ****************************************************************************/
 /*!
 *  \brief          Stop SWESP and configured devices.
 *
 *  \param[in]      None.
 *  \param[out]     None.
 *
 *  \return         DAI_PLAYER_STATUS_OK if successful
 *                  DAI_PLAYER_STATUS_FAILURE for any errors
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_ESPULL_Stop(INJECTION_MGR_HANDLE inj_mgr_hdl);

/*****************************************************************************
 *  Function Name : IRIS_MPL_LIVE_ESPULL_Free
 ****************************************************************************/
 /*!
 *  \brief          Free SWESP and configured devices.
 *
 *  \param[in]      None.
 *  \param[out]     None.
 *
 *  \return         DAI_PLAYER_STATUS_OK if successful
 *                  DAI_PLAYER_STATUS_FAILURE for any errors
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_ESPULL_Free(INJECTION_MGR_HANDLE inj_mgr_hdl);

/*****************************************************************************
 *  Function Name : IRIS_MPL_LIVE_ESPULL_Destroy
 ****************************************************************************/
 /*!
 *  \brief          Terminate SWESP and free all resources
 *
 *  \param[in]      inj_mgr_hdl - valid pointer SWESP struct.
 *  \param[out]     None.
 *
 *  \return         DAI_PLAYER_STATUS_OK if successful
 *                  DAI_PLAYER_STATUS_FAILURE for any errors
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_ESPULL_Destroy(INJECTION_MGR_HANDLE inj_mgr_hdl);

/*****************************************************************************
 *  Function Name : SWESP_ConfigureComponent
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
IRIS_IMPL_STATUS IRIS_MPL_LIVE_ESPULL_ConfigComponent(INJECTION_MGR_HANDLE inj_mgr_hdl,
                                INJMGR_CONFIG_COMP_DATA *p_config_comp_data);

/*****************************************************************************
 *  Function Name : IRIS_MPL_LIVE_ESPULL_EnableComponent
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
IRIS_IMPL_STATUS IRIS_MPL_LIVE_ESPULL_EnableComponent(INJECTION_MGR_HANDLE inj_mgr_hdl,
                                            E_IRIS_MPL_COMP_TYPE comp_type);

/*****************************************************************************
 *  Function Name : IRIS_MPL_LIVE_ESPULL_DisableComponent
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
IRIS_IMPL_STATUS IRIS_MPL_LIVE_ESPULL_DisableComponent(INJECTION_MGR_HANDLE inj_mgr_hdl,
                                            E_IRIS_MPL_COMP_TYPE comp_type);

/*****************************************************************************
*  Function Name : SWESP_GetCompStatus
****************************************************************************/
/*!
*  \brief          Get the current status of given component type.
*
*  \param[in]      p_this - SWESP Injection ptr.
*  \param[in]      comp_type - component type to query status of.
*
*  \return         status of given component type
*
*****************************************************************************/
E_IRIS_MPL_LIVE_COMP_STATUS IRIS_MPL_LIVE_ESPULL_GetCompStatus(INJECTION_MGR_HANDLE inj_mgr_hdl,
                                            E_IRIS_MPL_COMP_TYPE comp_type);

/*****************************************************************************
 *  Function Name : IRIS_MPL_LIVE_ESPULL_ClockPrimed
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
IRIS_IMPL_STATUS IRIS_MPL_LIVE_ESPULL_ClockPrimed(INJECTION_MGR_HANDLE inj_mgr_hdl);

/*****************************************************************************
 *  Function Name : IRIS_MPL_LIVE_ESPULL_Reset
 ****************************************************************************/
 /*!
 *  \brief          Reset the SWESP.
 *
 *  \param[in]      None.
 *  \param[out]     None.
 *
 *  \return         DAI_PLAYER_STATUS_OK if successful
 *                  DAI_PLAYER_STATUS_FAILURE for any errors
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_ESPULL_Reset(INJECTION_MGR_HANDLE inj_mgr_hdl);

/******************************************************************************
 *!
 *  \brief      Disables filtering of LIVE input for given component type
 *
 *  \return     IRIS_IMPL_STATUS_OK if successful
 *              IRIS_IMPL_STATUS_FAILED if there were any failures
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_ESPULL_DisableInputFiltering(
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
IRIS_IMPL_STATUS IRIS_MPL_LIVE_ESPULL_EnableInputFiltering(
                                            INJECTION_MGR_HANDLE inj_mgr_hdl,
                                            E_IRIS_MPL_COMP_TYPE comp_type);

/******************************************************************************
 *!
 *  \brief      Frame presented
 *
 *  \return     IRIS_IMPL_STATUS_OK if successful
 *              IRIS_IMPL_STATUS_FAILED if there were any failures
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_ESPULL_FramePresented (INJECTION_MGR_HANDLE inj_mgr_hdl);



/** @} IRIS_MPl_LIVE_SWESP_ESPULL */

#ifdef __cplusplus
}
#endif

#endif /* #ifndef IRIS_MPl_LIVE_SWESP_ESPULL_H_ */
