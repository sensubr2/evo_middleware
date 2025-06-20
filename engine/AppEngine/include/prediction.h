/******************************************************************************
*           Copyright (c) 2012       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  FCZ                                                 *
*  Task/Module Name    :  Prediction                                          *
*  File Name           :  Prediction.h                                        *
*  Author              :  Sanjeev                                             *
*  Originated          :                                                      *
*                                                                             *
*  Description         : Interface to deal with next channel tune prediction  *
*                      :                                                      *
*                                                                             *
*******************************************************************************/

#ifndef _PREDICTION_H_
#define _PREDICTION_H_
#define MAX_PREDICTION_CONTEXTS_ALLOWED MAX_NUMBER_OF_FCZ_SESSIONS

/******************************************************************************
Function    :   ENGAPIPredictionGetMaxPredictions

Description :   Retrieve maximum number of predictions allowed for a given prediction type.

Parameters  :   type - Prediction Type

Returns     :   UBYTE - Number of predictions allowed
******************************************************************************/
UBYTE ENGAPIPredictionGetMaxPredictions(UBYTE type);

/******************************************************************************
Function    :   ENGAPIPredictionTune

Description :   Initiate tune request for the given list of predicted channels.

Parameters  : srcLocatorList - List of locators to be tuned to
                     listSize - size of the locator list

Returns     :   XSTATUS_OK if success.
                    XSTATUS_ERROR otherwise.
******************************************************************************/
XSTATUS ENGAPIPredictionTune(LOCATOR *srcLocatorList , USHORT listSize);

/******************************************************************************
Function    :   ENGAPIPredictionTuneRestart

Description :   To close all prediction tune and start again, if the Prediction Timer expires for Parental Channel.

Parameters  :   None

Returns     :   XSTATUS_OK if success.
                    XSTATUS_ERROR otherwise.
******************************************************************************/
XSTATUS ENGAPIPredictionTuneRestart(void);

/******************************************************************************
Function    :   PREDICTION_InitContexts

Description :   Initailize all the contexts used for background processing of predicted contents.
                     This function shall be called from context module, which manages all the contexts.

Parameters  : context_id_list - List of contexts to be initailized
                     number_of_contexts - Number of contexts to be initialized

Returns     :   STATUS - OK in success case else ERROR
******************************************************************************/
STATUS PREDICTION_InitContexts (CONTEXT_ID *context_id_list ,  USHORT number_of_contexts);


/******************************************************************************
Function    :   PREDICTION_HandleLiveTune

Description :   This function is to handle Live tune request from user. It checks if the channel to be tuned 
                      is present in prediction list and is being decoded in background, and initiates context swap.

Parameters :   tune_param - tunining parameter for the channel to be tuned

Returns     :   STATUS - if success returns OK else ERROR
******************************************************************************/
STATUS PREDICTION_HandleLiveTune(EPGE_TUNE_PARAM *tune_param);


/******************************************************************************
Function    :   PREDICTION_HandlePostSwap

Description : Once Prediction and primay context are swaped,
                   1. Send cached notifications for new primary context 
                   2. Start pending prediction request

Parameters  :   context_id1 -
                       context_id2 -

Returns     :None
******************************************************************************/
void PREDICTION_HandlePostSwap(CONTEXT_ID context_id1 , CONTEXT_ID context_id2);


/******************************************************************************
Function    :   PREDICTION_IsPredictionContext

Description :  Function indicates if input context is a prediction context or not.

Parameters  :   contextId

Returns     :   TRUE/FALSE
******************************************************************************/

BOOLEAN PREDICTION_IsPredictionContext(_in_ CONTEXT_ID context_id);


/******************************************************************************
Function    :   PREDICTION_HandleContextNotifications

Description :  Function to handle all notification for prediction context.

Parameters  :   prediction context 
                       events

Returns     :STATUS - if success returns OK else ERROR
******************************************************************************/
STATUS PREDICTION_HandleContextNotifications(_in_ CONTEXT_ID context_id, _in_ ULONG event_type);

/******************************************************************************
Function    :   PREDICTION_EndLive 

Description :   Function to handle EndLive.

Parameters  :   CONTEXT_ID context_id

Returns     :NONE
******************************************************************************/
void PREDICTION_EndLive(_in_ CONTEXT_ID context_id);


/******************************************************************************
Function    :   ENGAPIPredictionShutdown 

Description :   Function to handle ShutDown.

Parameters  :   void

Returns     :NONE
******************************************************************************/
XSTATUS ENGAPIPredictionShutdown(void);
#endif
