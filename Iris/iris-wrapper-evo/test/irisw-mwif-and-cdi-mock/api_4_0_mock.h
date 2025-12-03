/*****************************************************************************
*  Copyright (c) 2023  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : IRIS-IMPL
*  Task/Module Name : test
*  File Name        : api_4_0_mock.h
*  Author           : Pravin Chenthilkumar
*  Originated       :
*  Description      : This file declares the interface provided to control the
*                     behavior of mock CORE API_4_0 interfaces.
*
******************************************************************************/

#ifndef IRIS_IMPL_TEST_CORE_API40_MOCK_H_
#define IRIS_IMPL_TEST_CORE_API40_MOCK_H_


/******************************************************************************
 *  INCLUDES                                                                  *
 ******************************************************************************/
/* standard C library and POSIX includes */

/* External dependencies */
#include "iris-impl-types.h"
#include "iris-mpl-common-types.h"


/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/******************************************************************************/

/**
 * @IRIS_IMPL_TEST_CORE_API40_MOCK
 *
 *
 * @{
 */


/******************************************************************************
 *  TYPEDEFS AND MACROS                                                       *
 ******************************************************************************/
typedef struct _SCD_DESC_0xD1 {
    uint16_t service_count;
    uint16_t* p_service_ids_list;
} SCD_DESC_0xD1;

typedef struct _DVB_NIT_TS_ENTRY {
    uint16_t tsid;
    uint16_t onid;
    SCD_DESC_0xD1 scd_desc_0xd1;
} DVB_NIT_TS_ENTRY;

typedef struct _DVB_NIT_INFO {
    uint16_t network_id;
    uint8_t version_num;        /* 5 bits - maximum value 31 */

    uint16_t ts_count;
    DVB_NIT_TS_ENTRY* p_ts_list;
} DVB_NIT_INFO;

/******************************************************************************
 *  FUNCTION PROTOTYPES                                                       *
 ******************************************************************************/

void ReterieveD1Descriptor(uint8_t setFlag);

IRIS_IMPL_STATUS TriggerNITUpdateNotificationCallback(void);

IRIS_IMPL_STATUS SetNitSectionInfo(DVB_NIT_INFO* p_dvb_nit_info);

void API_MOCK_SetTmsPid(IRIS_TSPID_t tms_pid);


#ifdef __cplusplus
}
#endif

#endif /* #ifndef IRIS_IMPL_TEST_CORE_API40_MOCK_H_ */
