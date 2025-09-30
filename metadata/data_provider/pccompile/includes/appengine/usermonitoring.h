/*************************************************************************************
*   
*   Copyright (c) 2006       : NDS - News Digital Systems                       
*                                                                               
*   P R O P R I E T A R Y       C O N F I D E N T I A L                         
*                                                                               
*   The copyright of this document is vested in News Digital Systems Ltd.without 
*   whose prior written permission its contents must not be published,adapted 
*   or reproduced in any form or disclosed or issued to any third party.  
*
**************************************************************************************
*                                                                               
*   Project Name        :  AppEngine
*   Task/Module Name    :  UserMonitoring                                 
*   File Name           :  usermonitoring.c                                      
*   Author              :  Ravichandranr
*   Originated          :                                                        
*   Description         :  Interface to deal with UserMonitoring Module     
*     
**************************************************************************************
*                                                                               
*   Modification History 
*   ---------------------
*   $Revision:               $$Author:                       $$Date:                 $                  
*                                                                               
**************************************************************************************/

#ifndef _USERMONITORING_H_
#define _USERMONITORING_H_

/*below callback function poiner is used to notify the status to native layer*/
typedef STATUS(*USERMONITORING_CALLBACK)(UBYTE status);


/*******************************************************************************
 *
 *  Function Name : ENGAPIUserMonitoringRegisterCallbackHandler
 *  Description   : Registration for UserMonitoring notification  
 *  Parameters    : _in_ USERMONITORING_CALLBACK - Pointer to function for notification 
 *  Returns       : None
 *
********************************************************************************/
void ENGAPIUserMonitoringRegisterCallbackHandler(_in_ USERMONITORING_CALLBACK callback_handler );


/*******************************************************************************
 *
 *  Function Name : ENGAPIUserMonitoringSetOperatingMode
 *  Description   : Method to set the current UserMonitoring Operating Mode 
 *  Parameters    : _in_ UBYTE - User Monitoring operating_mode
 *  Returns       : OK -if successful,ERROR-otherwise
 *
********************************************************************************/
STATUS ENGAPIUserMonitoringSetOperatingMode(_in_ UBYTE operating_mode);


/*******************************************************************************
 *
 *  Function Name : ENGAPIUserMonitoringGetOperatingMode
 *  Description   : Method to get the current UserMonitoring Operating Mode 
 *  Parameters    : _out_ USHORT* - User Monitoring operating_mode
 *  Returns       : OK -if successful,ERROR-otherwise
 *
********************************************************************************/
STATUS ENGAPIUserMonitoringGetOperatingMode(_out_ USHORT* mode);

       

/********** Functions internals to Appengine ***********************************/ 

/********************************************************************************
*
*    Function    :  USERMONITORING_HandleStandby                                                                                                                
*    Description :  Method to Handle the System standby mode  
*    Returns     :  OK - If sucessful,  ERROR-otherwise                                                 
*    Parameters  :  _in_ OPERATING_MODES-system operating mode                                                      
*
********************************************************************************/
STATUS 
    USERMONITORING_HandleStandby(_in_ OPERATING_MODES mode);


/*********************************************************************************
*    Function    :  USERMONITORING_HandleServiceStatus                                                                                                              
*    Description :  Handles the service events status 
*    Returns     :  OK - If sucessful,  ERROR-otherwise                                                 
*    Parameters  :  _in_ ULONG-Current ServiceStatus    
*    
*********************************************************************************/    
STATUS
    USERMONITORING_HandleServiceStatus(_in_ ULONG event);


/******************************************************************************
*
*   Function    :   USERMONITORING_CardStatusHandler
*   Description :   Starts or stops the user monitoring timer based on the card status.
*   Parameters  :   _in_ PL_CA_CARD_STATUS * - Current card status 
*   Returns     :   OK -if successful,ERROR-otherwise
*
******************************************************************************/
STATUS
    USERMONITORING_CardStatusHandler(_in_ PL_CA_CARD_STATUS *pl_card_status);


/******************************************************************************
*
*   Function    :   USERMONITORING_ServiceBlockEMMHandler
*   Description :   Parse the Epg service blocking payload 
*   Parameters  :   _in_ void* - Service blockEMM paylod
*   Returns     :   OK -if successful,ERROR-otherwise
*
******************************************************************************/
STATUS
    USERMONITORING_ServiceBlockEMMHandler(_in_ void* payload);   

/*****************************************************************************
*
*   Function    :   USERMONITORING_UpdateUserMonitoringControl
*   Description :   Updates the usermonitoring settings from nvram
*   Parameters  :   none
*   Returns     :   OK -if successful,ERROR-otherwise.
*
******************************************************************************/
STATUS 
    USERMONITORING_UpdateUserMonitoringControl(void);

/*****************************************************************************
*
*   Function    :   USERMONITORING_HandleStreamType
*   Description :   This function is used to start/stop the usermonitoring timer 
*                   based on stream type        
*   Parameters  :   STREAM_TYPE  stream_type
*   Returns     :   OK -if successful,ERROR-otherwise.
*
******************************************************************************/
STATUS
    USERMONITORING_HandleStreamType(_in_ STREAM_TYPE stream_type);

#endif /* _USERMONITORING_H_ */

