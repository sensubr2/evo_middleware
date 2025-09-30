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

extern SYSTEMUTIL_THR_Mutex_t       cmdcInitMutex;
extern DIAG_LOG_uiSegmentId_t       cmdcDiagSegId ;
extern SYSTEMUTIL_THR_Mutex_t       cmdcRequestConfgMutex;

extern uint8_t      *g_locationId;
extern uint8_t      *g_deviceType;

#define CMDC_INTERNAL_STRUCT_PB_DISABLED        0U
#define CMDC_INTERNAL_STRUCT_ENABLED            1U
#define CMDC_INTERNAL_PROPERTY_BAG_ENABLED               2U
#define CMDC_INTERNAL_PROPERTY_STRUCT_PB_ENABLED         3U

uint32_t    CMDC_CheckStructOrPropertyBagEnabled( void );
uint32_t    CMDC_GetStructOrPropertyBagValue( void );
void        CMDC_SetStructOrPropertyBagValue( void );


