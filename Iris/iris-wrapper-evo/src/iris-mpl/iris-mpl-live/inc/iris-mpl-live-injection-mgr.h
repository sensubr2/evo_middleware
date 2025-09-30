/*****************************************************************************
*  Copyright (c) 2023  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : IRIS-IMPL
*  Task/Module Name    : IRIS-MPL-LIVE
*  File Name           : iris-mpl-live-injection-mgr.h
*  Author              : Pravin Chenthilkumar
*  Originated          :
*  Description         :
*
******************************************************************************/

#ifndef IRIS_MPL_LIVE_INJECTION_MGR_H_
#define IRIS_MPL_LIVE_INJECTION_MGR_H_


/******************************************************************************
 *  INCLUDES                                                                  *
 ******************************************************************************/
#include "iris-impl-types.h"
#include "iris-mpl-live-session-handle.h"

#include "iris-mpl-live.h"      /* For E_IRIS_MPL_COMP_ENCODING_TYPE */

#include "iris-mpl-live-device.h"    /* For E_IRIS_MPL_COMP_TYPE */

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/******************************************************************************/

/**
 * @IRIS_IMPL_INJECTION_MGR
 *
 *
 * @{
 */


/******************************************************************************
 *  TYPEDEFS AND MACROS                                                       *
 ******************************************************************************/

/*!< @brief Invalid injection manager handle.*/
#define INJECTION_MGR_HANDLE_INVALID    NULL

/*
 * \brief DAI session handle
 */
typedef void *INJECTION_MGR_HANDLE;

/* * \brief This enum defines IRIS MPL LIVE component status values */
typedef enum _E_IRIS_MPL_LIVE_COMP_STATUS
{
    E_IRIS_MPL_LIVE_COMP_STATUS_INVALID = 0,
    E_IRIS_MPL_LIVE_COMP_STATUS_DISABLED,
    E_IRIS_MPL_LIVE_COMP_STATUS_RUNNING,
    E_IRIS_MPL_LIVE_COMP_STATUS_LAST,
} E_IRIS_MPL_LIVE_COMP_STATUS;

/*
 * \brief This struct defines session event component configure payload
 */
typedef struct _INJMGR_CONFIG_COMP_DATA
{
    E_IRIS_MPL_LIVE_DEVICE_COMP_TYPE comp_type; /* component type */
    E_IRIS_MPL_COMP_ENCODING_TYPE   comp_encode_type; /* component encoding format */
    IRIS_TSPID_t                    comp_pid;         /* component pid to be configure */
    IRIS_TSPID_t                    pcr_pid;          /* pcr pid to be configure */
    IRIS_TSPID_t                    emm_pid;          /* emm pid to be configure */
}INJMGR_CONFIG_COMP_DATA;


typedef IRIS_IMPL_STATUS (* INJECTION_MGR_Init) (void);
typedef IRIS_IMPL_STATUS (* INJECTION_MGR_Term) (void);
typedef IRIS_IMPL_STATUS (* INJECTION_MGR_Create) (DAI_SESSION_HANDLE session_handle,
                                                    INJECTION_MGR_HANDLE *p_inj_mgr_hdl);
typedef IRIS_IMPL_STATUS (* INJECTION_MGR_Configure) (INJECTION_MGR_HANDLE inj_mgr_hdl);
typedef IRIS_IMPL_STATUS (* INJECTION_MGR_Run) (INJECTION_MGR_HANDLE inj_mgr_hdl);
typedef IRIS_IMPL_STATUS (* INJECTION_MGR_Stop) (INJECTION_MGR_HANDLE inj_mgr_hdl);
typedef IRIS_IMPL_STATUS (* INJECTION_MGR_Free) (INJECTION_MGR_HANDLE inj_mgr_hdl);
typedef IRIS_IMPL_STATUS (* INJECTION_MGR_Destroy) (INJECTION_MGR_HANDLE inj_mgr_hdl);

typedef IRIS_IMPL_STATUS (* INJECTION_MGR_ConfigComponent) (INJECTION_MGR_HANDLE inj_mgr_hdl,
                                                            INJMGR_CONFIG_COMP_DATA *p_config_comp_data);
typedef IRIS_IMPL_STATUS (* INJECTION_MGR_EnableComponent) (INJECTION_MGR_HANDLE inj_mgr_hdl,
                                                            E_IRIS_MPL_COMP_TYPE comp_type);
typedef IRIS_IMPL_STATUS (* INJECTION_MGR_DisableComponent) (INJECTION_MGR_HANDLE inj_mgr_hdl,
                                                            E_IRIS_MPL_COMP_TYPE comp_type);
typedef IRIS_IMPL_STATUS (* INJECTION_MGR_HandleFramePresented) (INJECTION_MGR_HANDLE inj_mgr_hdl);
typedef E_IRIS_MPL_LIVE_COMP_STATUS (* INJECTION_MGR_GetCompStatus) (INJECTION_MGR_HANDLE inj_mgr_hdl,
                                                            E_IRIS_MPL_COMP_TYPE comp_type);

typedef IRIS_IMPL_STATUS (* INJECTION_MGR_ClockPrimed) (INJECTION_MGR_HANDLE inj_mgr_hdl);

typedef IRIS_IMPL_STATUS (* INJECTION_MGR_Reset) (INJECTION_MGR_HANDLE inj_mgr_hdl);

typedef IRIS_IMPL_STATUS (* INJECTION_MGR_DisableInputFiltering) (
                                            INJECTION_MGR_HANDLE inj_mgr_hdl,
                                            E_IRIS_MPL_COMP_TYPE comp_type);
typedef IRIS_IMPL_STATUS (* INJECTION_MGR_EnableInputFiltering) (
                                            INJECTION_MGR_HANDLE inj_mgr_hdl,
                                            E_IRIS_MPL_COMP_TYPE comp_type);

typedef struct _INJECTION_MGR_IF
{
    INJECTION_MGR_Init Init;
    INJECTION_MGR_Term Term;

    INJECTION_MGR_Create Create;
    INJECTION_MGR_Configure Configure;
    INJECTION_MGR_Run Run;
    INJECTION_MGR_Stop Stop;
    INJECTION_MGR_Free Free;
    INJECTION_MGR_Destroy Destroy;

    INJECTION_MGR_ConfigComponent ConfigComponent;
    INJECTION_MGR_EnableComponent EnableComponent;
    INJECTION_MGR_DisableComponent DisableComponent;
    INJECTION_MGR_GetCompStatus GetCompStatus;
    INJECTION_MGR_ClockPrimed   ClockPrimed;
    INJECTION_MGR_HandleFramePresented  FramePresented;

    INJECTION_MGR_Reset Reset;

    INJECTION_MGR_DisableInputFiltering DisableInputFiltering;
    INJECTION_MGR_EnableInputFiltering EnableInputFiltering;
}INJECTION_MGR_IF;


/******************************************************************************
 *  FUNCTION PROTOTYPES                                                       *
 ******************************************************************************/

/*****************************************************************************
 *  Function Name : IRIS_MPL_LIVE_INJMGR_GetClassIF
 ****************************************************************************/
 /*!
 *  \brief          Get the interface to object which provides the concrete
 *                  implementation for the abstract interface declared by
 *                  INJECTION_MGR_IF.
 *
 *  \param[out]     p_injmgr_if - interface to concrete injection manager
 *
 *  \return         None
 *
 *****************************************************************************/
void IRIS_MPL_LIVE_INJMGR_GetClassIF(INJECTION_MGR_IF* p_injmgr_if);


/** @} IRIS_MPL_LIVE_INJECTION_MGR */

#ifdef __cplusplus
}
#endif


#endif /* #ifndef IRIS_MPL_LIVE_INJECTION_MGR_H_ */

