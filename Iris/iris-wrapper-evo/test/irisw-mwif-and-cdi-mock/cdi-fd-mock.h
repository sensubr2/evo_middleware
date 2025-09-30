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
*  Project Nam      : IRIS-IMPL
*  Task/Module Name : test
*  File Name        : cdi-fd-mock.h
*  Author           : Pravin Chenthilkumar
*  Originated       :
*  Description      : Provides FAKE fd's for CDI devices used by IRIS-IMPL.
*                     Since we also MOCK all system calls, FAKE fd's are not
*                     problem (they just need to be identifiable).
*
******************************************************************************/

#ifndef CDI_FD_MOCK_H_
#define CDI_FD_MOCK_H_


/******************************************************************************
 *  INCLUDES                                                                  *
 ******************************************************************************/


/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/******************************************************************************/

/**
 * @IRIS_IMPL_TEST_XCON_MOCK
 *
 *
 * @{
 */


/******************************************************************************
 *  TYPEDEFS AND MACROS                                                       *
 ******************************************************************************/
#define DEMUX_OUTPUT_CDI_FD     (99)
#define CHUNK_INPUT_CDI_FD      (98)
#define REMUX_CDI_FD            (97)
#define ESFILTER_CDI_FD         (199)

/******************************************************************************
 *  FUNCTION PROTOTYPES                                                       *
 ******************************************************************************/


#ifdef __cplusplus
}
#endif

#endif /* #ifndef CDI_FD_MOCK_H_ */
