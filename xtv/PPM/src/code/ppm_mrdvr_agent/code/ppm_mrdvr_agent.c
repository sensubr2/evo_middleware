/*****************************************************************************
*  Copyright (c) 2012  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : PPM
*  Task/Module Name    : Handler interfaces Implementation
*  File Name           : ppm_hdlr.c
*  Author              : Dilip Kumar
*  Originated          :
*
*  Description         : Implementation of PPM Handler interfaces.
*
******************************************************************************/

/* Function Definitions */
/******************************************************************************
*
*  Function Name : PPM_MrdvrAgentInitialise
*
******************************************************************************/
/*!
*  \brief         This is Registration of Client with PPM library. Before making
*                 any PPM request client must register. And the registered handle
*                 should be passed to all the PPM request.
*
*  \param[in]     client_name - Name of the client only used for debugging purposes
*  \param[out]    client_handle - The registered Client handle will be returned from
*                                 PPM as output parameter
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
void PPM_MrdvrAgentInitialise(void)
{
}

/******************************************************************************
*
*  Function Name : PPM_MrdvrAgentTerminate
*
******************************************************************************/
/*!
*  \brief         This is Registration of Client with PPM library. Before making
*                 any PPM request client must register. And the registered handle
*                 should be passed to all the PPM request.
*
*  \param[in]     client_name - Name of the client only used for debugging purposes
*  \param[out]    client_handle - The registered Client handle will be returned from
*                                 PPM as output parameter
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
void PPM_MrdvrAgentTerminate(void)
{
}

