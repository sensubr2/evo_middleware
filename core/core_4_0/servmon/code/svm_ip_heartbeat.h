/*****************************************************************************
*  Copyright (c) 2013  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        		:  Core version 4.0
*  Task/Module Name    	:  Module to check the heart beat of the Gatway router.
*  File Name           		:  svm_ip_heartbeat.h
*  Author              			:  Sreenath R
*  Originated          		:  17 July 2014
*
*  Description         		:  This module will re initialize the IP stack if the STBs  subsequent ping to the router  is not successful.
*
******************************************************************************/

#ifndef SVM_IP_HEARTBEAT_H
#define SVM_IP_HEARTBEAT_H


/*******************************************************************************
 *
 *  Function Name : ActionNWIPStatusHandler
 *  Description   : This function will be called when there is any change in IP status.
 *
 *  Parameters    : void
 *  Changes       :
 *  Return        : OK
 *
 ******************************************************************************/
STATUS ActionNWIPStatusHandler(SHORT ip_status);

/*******************************************************************************
 *
 *  Function Name : ActionPingPollTimerExpired
 *  Description   : This function will ping the gateway router and trigger a timer to get it called again.
 *                       In case of ping failure the successive ping failure counter will be incremented
 *
 *  Parameters    : [IN]: payload
 *  Changes       :
 *  Return        : OK - On success
 *                    : NOT_OK - On failure
 *
 ******************************************************************************/
STATUS ActionPingPollTimerExpired(void *payload);

/*******************************************************************************
 *
 *  Function Name : ActionPingResponseHandler
 *  Description   : This function will validate the ping response. In case of failure 
 *                       the successive ping failure counter will be incremented
 *
 *  Parameters    : [IN]: payload
 *  Changes       :
 *  Return        : OK
 *
 ******************************************************************************/
STATUS ActionPingResponseHandler(void *payload);

#endif /*SVM_IP_HEARTBEAT_H*/

