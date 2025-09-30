/*****************************************************************************
*  Copyright (c) 2006  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the licence that you have entered into with NDS Limited.
*  Use of this material without an express licence from NDS Limited
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name        :    VERIFIER
*  Task/Module Name    :    NAMED PARAMETERS
*  File Name           :    DVERNPNC.H
*  Author              :    Julia Rabinovich
*  Creation Date       :    23/11/2006
*  Description         :    File implements native client NP access API.
*
******************************************************************************/
#ifndef DVERNPNC_H
#define DVERNPNC_H

#include "cfg_dflt.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
    int                 action;
    unsigned char       usage_group;
    unsigned short      name;
    int                 length;
    unsigned long       card_slot_handle;
} NP_ITEM_ACTION;

/* NP actions */
#define ADDED           0x01
#define UPDATED         0x02
#define REMOVED         0x03
#define RESET           0x04


#ifndef NPNC_AMS_CLIENT_MIN_NAME    
#define NPNC_AMS_CLIENT_MIN_NAME    0x8100
#endif

#define NPNC_AMS_CLIENT_MAX_NAME    0x8110

#define NPNC_PDS_CLIENT_MIN_NAME    0x8080
#define NPNC_PDS_CLIENT_MAX_NAME    0x8090

#define NPNC_AMS_FS_CLIENT_MIN_NAME NP_IVGSSF_FS_ID_START /* 0x100 */ 
#define NPNC_AMS_FS_CLIENT_MAX_NAME NP_IVGSSF_FS_ID_END   /* 0x17F */ 

#define NPNC_SSF_FORWARD_SCHEMES_CLIENT_MIN_NAME NP_IVGSSF_FS_ID_START   /* 0x100 */ 
#define NPNC_SSF_FORWARD_SCHEMES_CLIENT_MAX_NAME NP_IVGSSF_FS_ID_END     /* 0x17F */

#define NPNC_SSF_REFERENCE_PARAMS_CLIENT_MIN_NAME   CAPRJ_IVGSSF_SCHEDULE_NP_START
#define NPNC_SSF_REFERENCE_PARAMS_CLIENT_MAX_NAME   CAPRJ_IVGSSF_SCHEDULE_NP_END

#define NPNC_SSF_TEST_CLIENT_MIN_NAME   0x100
#define NPNC_SSF_TEST_CLIENT_MAX_NAME   0x1FF

#define NPNC_RTN_CLIENT_MIN_NAME        0x815F
#define NPNC_RTN_CLIENT_MAX_NAME        0x816F

/* This client is allowed to register for the full or partial range defined above via NPNC_AMS_CLIENT_MIN_NAME and NPNC_AMS_CLIENT_MAX_NAME */
#define NPNC_AMS_CLIENT_ID 0x01

/* This client is allowed to register for the full or partial range of Project dependent settings NPs defined above via NPNC_PDS_CLIENT_MIN_NAME and NPNC_PDS_CLIENT_MAX_NAME */
#define NPNC_PDS_CLIENT_ID 0x02

/* This client is allowed to register for the full or partial range defined above via NPNC_AMS_FS_CLIENT_MIN_NAME and NPNC_AMS_FS_CLIENT_MAX_NAME */
#define NPNC_AMS_FS_CLIENT_ID 0x03

#define NPNC_SSF_FORWARD_SCHEMES_CLIENT_ID  0x04
#define NPNC_SSF_REFERENCE_PARAMS_CLIENT_ID 0x05

/*For monitoring NP 0x8160 (RTN)*/
#define NPNC_RTN_CLIENT_ID 0x06

/* NOTE THAT THIS CLIENT ID INTENDED FOR TESTING PURPOSES ONLY AND MAY AFFECT THE OVERALL STB PERFORMANCE UNDER SOME CIRCUMSTANCES */
/* This client is allowed to register for the full or partial range defined above via NPNC_SSF_TEST_CLIENT_MIN_NAME and NPNC_SSF_TEST_CLIENT_MAX_NAME */
#define NPNC_SSF_TEST_CLIENT_ID 0xFF

typedef void NP_NATIVE_CLIENT ( int client_id, NP_ITEM_ACTION *nt );

int NPRegisterNativeClient ( int client_id, NP_NATIVE_CLIENT *func,
                                     unsigned char usage_group,
                                     unsigned short min_name, unsigned short max_name );

int NPUnregisterNativeClient ( int client_id );

int NPNativeClientGetItem ( int client_id, unsigned char usage_group,
                                    unsigned short name,
                                    int *length, char *data );

/* NP return codes */

enum {
    NP_OK,
    NP_UNKNOWN_USAGE_GROUP,
    NP_INSUFFICIENT_MEMORY,
    NP_NAME_NOT_FOUND,
    NP_INVALID_FLAGS,
    NP_ITEM_ALREADY_EXISTS,
    NP_INSUFFICIENT_RIGHTS,
    NP_ERROR = 100
};

#ifdef __cplusplus
}
#endif

#endif /* DVERNPNC_H */
