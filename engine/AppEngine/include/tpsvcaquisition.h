#ifdef FEATURE_DSMCC_TP_SERV_LIST_ACQUISITION

#ifndef _TPSVCAQUISITION_H_
#define _TPSVCAQUISITION_H_

#include "streamstate.h"

#ifdef TPSVC_ENABLE_ALL_PARSED_CONTENT_DBG
#ifndef TPSVC_ENABLE_PARSED_DBG
#define TPSVC_ENABLE_PARSED_DBG
#endif
#endif

#ifdef TPSVC_ENABLE_PARSED_DBG
#define PARSED_DBG(x) printf x; printf("\n");
#else
#define PARSED_DBG(x)
#endif

/*********************************************************************/
/* Function: ENGAPITPSvcAcqHandleSvcListDldTrigger                   */
/*                                                                   */
/* Description: Method hanldes the URL trigger                       */
/*                      :                                            */
/* Parameters: _in_ UBYTE*  url                                       */
/* Returns: STATUS OK : if success else ERROR                        */
/*********************************************************************/
STATUS ENGAPITPSvcAcqHandleSvcListDldTrigger(_in_ UBYTE*  url);

/*********************************************************************/
/* Function: ENGAPITPSvcAcqSetParams                                */
/*                                                                   */
/* Description: Method sets the serv list acq params                 */
/*                      :                                            */
/* Parameters: _in_ BOOLEAN enable                                   */
/*             DELIVERY_DESC *delivery_desc                           */
/*                                                                   */
/* Returns: STATUS OK : if success else ERROR                        */
/*********************************************************************/
STATUS ENGAPITPSvcAcqSetParams(_in_ BOOLEAN enable,_in_ DELIVERY_DESC *delivery_desc);

/*********************************************************************/
/* Function: TPSVCACQ_OFSHandler                                     */
/*                                                                   */
/* Description: Method handles the event posted to AppEngine from OFS*/
/*              regarding ServiceList acqstn                         */
/*                      :                                            */
/* Parameters: _in_ ULONG event                                      */
/*             _in_ void *payload                                    */
/*                                                                   */
/* Returns: STATUS OK : if success else ERROR                        */
/*********************************************************************/
STATUS TPSVCACQ_OFSHandler(_in_ ULONG event, _in_ void *payload);

/*********************************************************************/
/* Function: TPSVCACQ_IsAcqInProgress                                */
/*                                                                   */
/* Description: Method let us know if Service List Acq is started    */
/*                    or not                                         */
/*                                                                   */
/* BOOLEAN: TRUE: Acquisition is in progress                         */
/*          FALSE: Acqusition is not in progress                     */
/*********************************************************************/
BOOLEAN TPSVCACQ_IsAcqInProgress(void);

/*********************************************************************/
/* Function: TPSVCACQ_HandleStreamTransition                         */
/*                                                                   */
/* Description: Method handles the Stream Transition requested while */
/*              tuning to the custom service                         */
/*                      :                                            */
/* Parameters: _in_ STREAM_TYPE stream_type                          */
/*********************************************************************/
void TPSVCACQ_HandleStreamTransition(_in_ STREAM_TYPE stream_type);

/*********************************************************************/
/* Function: TPSVCACQ_InitGlobals                                    */
/*                                                                   */
/* Description: Method initialises the global variables              */
/*                                                                   */
/*********************************************************************/
void TPSVCACQ_InitGlobals(void);

#endif
#endif

