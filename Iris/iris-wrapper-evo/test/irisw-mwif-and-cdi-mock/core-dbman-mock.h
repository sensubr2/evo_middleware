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
*  Project Name        : IRIS-IMPL
*  Task/Module Name    : test
*  File Name           : core-dbman-mock.h
*  Author              : Pravin Chenthilkumar
*  Originated          :
*  Description         : This file declares the MOCK behavior control interface
*                        provided by the mock implementation of CORE DBMAN.
*
******************************************************************************/

#ifndef IRIS_IMPL_TEST_CORE_DBMAN_MOCK_H_
#define IRIS_IMPL_TEST_CORE_DBMAN_MOCK_H_


/******************************************************************************
 *  INCLUDES                                                                  *
 ******************************************************************************/
/* standard C library and POSIX includes */

/* External dependencies */


/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/******************************************************************************/

/**
 * @IRIS_IMPL_TEST_CORE_RTC_MOCK
 *
 *
 * @{
 */


/******************************************************************************
 *  TYPEDEFS AND MACROS                                                       *
 ******************************************************************************/


/******************************************************************************
 *  FUNCTION PROTOTYPES                                                       *
 ******************************************************************************/

void CORE_DBMAN_MOCK_NotifySection(uint8_t* p_section_buffer,
                                uint32_t section_length);

void CORE_DBMAN_MOCK_NotifySectionUpdate(unsigned long section_update_status);

void CORE_DBMAN_MOCK_SetSectionBuffer(uint8_t* p_section_buffer);

#ifdef __cplusplus
}
#endif

#endif /* #ifndef IRIS_IMPL_TEST_CORE_DBMAN_MOCK_H_ */
