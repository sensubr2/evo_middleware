/*******************************************************************************
 *           Copyright (c) 2010       : NDS - News Digital Systems             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/
/*! \file dbo_cmdc_if.h
 *  \brief Interfaces exposed from CMDC-Plugin to On-Demand Manager module.
 *
 *  This is the interface to OD-Manager to initialize and use the functionality
 *  exposed from CMDC-Plugin.
 *  \author Nagarjuna Emani
 *
 */
#ifndef _DBO_CMDC_IF_H_
#define _DBO_CMDC_IF_H_


/**
 * extern variables
 */
extern DBO_PLUGIN_CLASS g_dbo_plugin_class_cmdc;


/**
 * external function prototypes
 */
/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_Init
 *  Description   : This function initializes DBO-CMDC component. First this
 *                  creates an ITC queue and then a task which operates on
 *                  this ITC queue.
 *  Parameters    :
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if component initialized succesfully.
 *                  DP_API_STATUS_NOT_OK - otherwise.
 *
 ******************************************************************************/
extern SYSTEM_STATUS DBO_CMDC_Init(void);


#endif  /* _DBO_CMDC_IF_H_ */

