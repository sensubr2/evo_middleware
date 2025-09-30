/*****************************************************************************
*  Copyright (c) 2010       : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    :Configuration
*  File Name           :ppvr_if.h
*  Author              :
*  Originated          :
*
*  Description         :Configurations for PPVR Component.
*
******************************************************************************/
#ifndef _PPVR_IF_CFG_
#define _PPVR_IF_CFG_

extern DBO_PLUGIN_CLASS g_plugin_class_ppvr;


/******************************************************************************
 *  Function Name : PPVR_API_Init
 *****************************************************************************/
 /*!
 * @Brief          This API will initialize the OD PVR Modules.
 *
 * @Params:        None.
 *
 * @return:
 *          DP_API_STATUS_OK
 *          DP_API_STATUS_NOT_OK
 *
 *****************************************************************************/
extern SYSTEM_STATUS PPVR_API_Init(void);


/******************************************************************************
 *  Function Name :PPVR_StartSearch
 *****************************************************************************/
 /*!
 *  \brief      Start search on local PVR.
 *
 *  \param      handler_param
 *
 *  \return     None. Status send by events.
 *
 *****************************************************************************/
extern void PPVR_StartSearch(void *handler_param);

/******************************************************************************
 *  Function Name :PPVR_AC_StartSearch
 *****************************************************************************/
 /*!
 *  \brief      Start search on local PVR.
 *
 *  \param      handler_param
 *
 *  \return     None. Status send by events.
 *
 *****************************************************************************/
extern void PPVR_AC_StartSearch(void *handler_param);

/******************************************************************************
 *  Function Name :PPVR_AC_StopSearch
 *****************************************************************************/
 /*!
 *  \brief      Start search on local PVR.
 *
 *  \param      handler_param
 *
 *  \return     None. Status send by events.
 *
 *****************************************************************************/
extern void PPVR_AC_StopSearch(void *handler_param);

/******************************************************************************
 *  Function Name :PPVR_AC_DestroySearch
 *****************************************************************************/
 /*!
 *  \brief      Start search on local PVR.
 *
 *  \param      handler_param
 *
 *  \return     None. Status send by events.
 *
 *****************************************************************************/

extern void PPVR_AC_DestroySearch(void *handler_param);

/******************************************************************************
 *  Function Name : PPVR_RetrieveResults
 *****************************************************************************/
 /*!
 *  \brief         Retrieve results from Local PVR.
 *
 *  \param         handler_param
 *
 *  \return        None. Status send by events.
 *
 *****************************************************************************/
extern void PPVR_RetrieveResults(void *handler_param);


/******************************************************************************
 *  Function Name : PPVR_Destroy
 *****************************************************************************/
 /*!
 *  \brief         Destroy retrieved results.
 *
 *  \param         handler_param
 *
 *  \return        None. Status send by events.
 *
 *****************************************************************************/
extern void PPVR_Destroy(void   *handler_param);


/******************************************************************************
 *  Function Name : PPVR_Init
 *****************************************************************************/
 /*!
 * @Brief          This API will initialize the PPVR Plugin Modules.
 *
 * @Params:        None.
 *
 * @return:
 *          DP_API_STATUS_OK
 *          DP_API_STATUS_NOT_OK
 *
 *****************************************************************************/
extern SYSTEM_STATUS PPVR_Init(void);


#endif /* _PPVR_IF_CFG_ */

