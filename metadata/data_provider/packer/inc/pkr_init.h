/*****************************************************************************
*  Copyright (c) 2013       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Data Provider
*  Task/Module Name    : Data Packer
*  File Name           : dkr_init.h
*  Author              : Raghu Gundurao Khatokar
*  Originated          : 21-Nov-2013
*
*  Description         : This file provides the public interfaces & enums
*                           required by the internal & external clients
*                           of data provider.
*
******************************************************************************/
#ifndef _PKR_INIT_H_
#define _PKR_INIT_H_

/******************************************************************************
 *  Function Name : PKR_Init
 *****************************************************************************/
 /*!
 *  \brief          This function provides an interface to the client to
 *                  start the initialization of the Data Provider Agent.
 *
 *  \param[IN]      None
 *
 *  \param[OUT]     None
 *
 *  \return         DP_API_STATUS_OK - Upon success.
 *                  DP_API_STATUS_NOT_OK - Otherwise.
 *
 *  \pre            None.
 *
 *  \post           Data Provider is initialized.
 *
 *****************************************************************************/
SYSTEM_STATUS PKR_Init(void);

/******************************************************************************
 *  Function Name : PKR_Term
 *****************************************************************************/
 /*!
 *  \brief          An interface to terminate DP interface. Once all the
 *                  interface are terminated, DP shall destroy all the
 *                  system resources.
 *
 *  \param[IN]      None
 *
 *  \param[OUT]     None
 *
 *  \return         DP_API_STATUS_OK - Upon success.
 *                  DP_API_STATUS_NOT_INITIALIZED - Is DP was not initialized.
 *                  DP_API_STATUS_NOT_OK - Otherwise.
 *
 *  \pre            Data Provider is initialized.
 *
 *  \post           Data Provider is uninitialized.
 *
 *****************************************************************************/
SYSTEM_STATUS PKR_Term(void);

#endif /* _PKR_INIT_H_ */

