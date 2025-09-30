/*****************************************************************************
*  Copyright (c) 2017       : Cisco Video Technologies India Pvt Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Data Provider
*  Task/Module Name    : DP Ads
*  File Name           : dp_file_server.h
*  Author              : IB-REF Users team
*  Originated          : 05-May-2017
*
*  Description         : This file provides the common data structures and
*                        interfaces required to the internal module
*
******************************************************************************/

#ifndef _DP_FILE_SERVER_H_
#define _DP_FILE_SERVER_H_
/******************************************************************************
*  Function Name : DP_StartFileServer
******************************************************************************/
/*!
*  \brief         This function will start the file server.
*
*  \param[in]     None
*  \param[out]    None
*
*  \return        DP_API_STATUS_OK - successful
*                 DP_API_STATUS_NOT_OK - failure
******************************************************************************/
SYSTEM_STATUS DP_StartFileServer(void);

/******************************************************************************
*  Function Name : DP_StopFileServer
******************************************************************************/
/*!
*  \brief         This function will stop the file server.
*
*  \param[in]     None
*  \param[out]    None
*
*  \return        DP_API_STATUS_OK - successful
*                 DP_API_STATUS_NOT_OK - failure
******************************************************************************/
SYSTEM_STATUS DP_StopFileServer(void);
#endif /*_DP_FILE_SERVER_H_*/

