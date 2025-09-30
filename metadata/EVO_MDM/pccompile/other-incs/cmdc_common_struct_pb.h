 /*
    Copyright (c) NDS Limited 2011

    P R O P R I E T A R Y & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
 */


/*Yat ToDo Need to convert all the globals into function using static */
#ifndef CMDC_COMMON_STRUCT_PB_H_
#define CMDC_COMMON_STRUCT_PB_H_

#include <system_common.h>
//#include <http_api.h>
//#include <http_api_async.h>
#include <memman_api.h>
#include <systemutil_ctx.h>
#include <systemutil_thread.h>
#include <systemitc_api.h>
#include <systemconfig.h>
#include <systemconfig_common.h>
#include <systemlang.h>
#include <string.h>

#include "cmdc_api.h"
#include "cmdc_api_pb.h"

#define CMDC_REGION_ID_MAX_LEN          64


extern SYSTEMUTIL_THR_Mutex_t       cmdcInitMutex;
extern DIAG_LOG_uiSegmentId_t       cmdcDiagSegId ;

#ifdef PROJECT_DEFINED_CMDC_SERVER_LOCATION
extern uint8_t                      *cmdcInternalServerLocation;
#else
extern uint8_t                      *cmdcInternalServerLocation ;
#endif

#ifndef PROJECT_DEFINED_CMDC_SERVER_LOCATION
#define CMDC_FreeServerLocation()       do {if (cmdcInternalServerLocation){\
                                        CMDC_FREE(cmdcInternalServerLocation); \
                                        cmdcInternalServerLocation = NULL;}} while(0)
#else
#define CMDC_FreeServerLocation()
#endif


extern uint8_t		g_region_id[] ;
extern uint8_t  	g_CMDC_catalogue_id[8] ;
extern uint8_t 		*g_stb_id ;
extern uint8_t          *g_household_id;
extern uint16_t         g_network_id;
extern uint8_t          g_securityScheme;


extern CMDC_API_MonitorErrorCallback       g_monitorErrCallback;
extern SYSTEMUTIL_THR_Mutex_t              cmdcMonitorErrMutex ;

bool  CMDC_IsInitialized(void);
void      CMDC_IncrementInitCounter(void);
void      CMDC_DecrementInitCounter(void);
uint32_t  CMDC_GetInitCounter(void);
uint32_t  CMDC_GetInitCounter(void);

bool  CMDC_IsPbInitialized(void);
void  CMDC_IncrementPbInitCounter(void);
uint32_t  CMDC_GetPbInitCounter(void);
void  CMDC_DecrementPbInitCounter(void);


#if 0
#define CMDC_IsInitialized()            ((cmdcInitCounter > 0U) ? true : false)
#endif
#define CMDC_IsServerLocationSet()      ((cmdcInternalServerLocation != NULL) ? true : false)
#define CMDC_IsClientInfoSet()          (((g_stb_id != NULL) && (g_household_id != NULL))? true : false)


#define CMDC_INTERNAL_STRUCT_PB_DISABLED        0U
#define CMDC_INTERNAL_STRUCT_ENABLED            1U
#define CMDC_INTERNAL_PROPERTY_BAG_ENABLED               2U
#define CMDC_INTERNAL_PROPERTY_STRUCT_PB_ENABLED         3U

uint32_t    CMDC_GetStructOrPropertyBagValue( void );
void        CMDC_SetStructOrPropertyBagValue( uint32_t value);

#endif /* CMDC_COMMON_STRUCT_PB_H_INCLUDE_*/
