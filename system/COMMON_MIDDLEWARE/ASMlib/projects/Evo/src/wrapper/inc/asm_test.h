/*
   Copyright (c) NDS Limited 2009
   P R O P R I E T A R Y  & C O N F I D E N T I A L
   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the license that you have entered into with NDS Limited.
   Use of this material without an express license from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
*/

#ifndef _ASM_TEST_H_
#define _ASM_TEST_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/*System Component include files*/
#include "systemitc_api.h"
#include "memman_api.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemconfig.h"
#include "systemobject_esi.h"
#include "systemobject_sci.h"

/* project include files */
#include "asm_debug.h"
#include "asm_event.h"
#include "asm_playlist.h"
#include "asm_session.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef enum ASM_TEST_REQUEST
{
    ASM_TEST_REQUEST_UNDEF = 0,
    ASM_TEST_REQUEST_INIT,
    ASM_TEST_REQUEST_RUN,
    ASM_TEST_REQUEST_SHUTDOWN,
    ASM_TEST_REQUEST_END = 0xffff
} ASM_TEST_REQUEST;

/*!
 *  \brief  This enumerates the Asm session states for ASM Test.
 */
typedef enum ASM_TEST_SESSION
{
    ASM_TEST_SESSION_UNDEF = 0,
    ASM_TEST_SESSION_INIT,
    ASM_TEST_SESSION_CREATE,
    ASM_TEST_SESSION_RESUME,
    ASM_TEST_SESSION_ATTACH,
    ASM_TEST_SESSION_SUSPEND,
    ASM_TEST_SESSION_DESTROY,
    ASM_TEST_SESSION_END = 0xffff
} ASM_TEST_SESSION;

/*!
 *  \brief  This enumerates the Deviceman states for ASM Test.
 */
typedef enum ASM_TEST_DEVICEMAN
{
    ASM_TEST_DEVICEMAN_UNDEF = 0,
    ASM_TEST_DEVICEMAN_INIT,
    ASM_TEST_DEVICEMAN_OPEN,
    ASM_TEST_DEVICEMAN_PREPARE,
    ASM_TEST_DEVICEMAN_RUN,
    ASM_TEST_DEVICEMAN_STOP,
    ASM_TEST_DEVICEMAN_FREE,
    ASM_TEST_DEVICEMAN_CLOSE,
    ASM_TEST_DEVICEMAN_TERM,
    ASM_TEST_DEVICEMAN_END = 0xffff
} ASM_TEST_DEVICEMAN;

/** @brief Message structure */
typedef struct ASM_TEST_MSG_
{
    uint16_t    msg_class;
} ASM_TEST_MSG;

/** @brief ASM TEST Message types */
#define E_ASM_TEST_MSG_CLASS_INVALID            0U
#define E_ASM_TEST_MSG_CLASS_ACTION_INIT        1U
#define E_ASM_TEST_MSG_CLASS_ACTION_RUN         2U
#define E_ASM_TEST_MSG_CLASS_ACTION_SHUTDOWN    3U

/** @brief ASM Test Thread Memory Config Values**/
#define ASM_TEST_THREAD_NAME         "ASM_TEST_THREAD"
#define ASM_TEST_POOL_NAME           "ASM_TEST_POOL"
#define ASM_TEST_POOL_MAX_SIZE       (10U*1024U)
#define ASM_TEST_POOL_GROW_SIZE      (5U*1024U)

/** @brief ASM Test Thread Priority and Stacksize*/
#define ASM_TEST_THREAD_STACKSIZE    (8192) /*8K*/
#define ASM_TEST_THREAD_PRIORITY     (5)

/** @brief ASM Test ESI Object Values**/
#define ASM_TEST_MAX_ESI_OBJECTS    (3U)
#define ASM_TEST_MPEG_2_VIDEO_PID   ((uint32_t)2305)    /*PID Value for SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_2_VIDEO*/
#define ASM_TEST_SCTE35_SPLICE_PID  ((uint32_t)5121)    /*PID Value for SYSTEMOBJECT_ESI_STREAM_TYPE_SCTE35_SPLICE_INFO*/
#define ASM_TEST_SCTE35_RULES_PID   ((uint32_t)5377)    /*PID Value for SYSTEMOBJECT_ESI_STREAM_TYPE_SCTE35_RULES*/

/** @brief ASM Test RULE and SPLICE Handles**/
#define ASM_TEST_SFM_SECTION_RULE_REQUEST_HANDLE   (10) /*Rule request handle used while getting rule section data*/
#define ASM_TEST_SFM_SECTION_SPLICE_REQUEST_HANDLE (11) /*Splice request handle used while getting splice section data*/

/*************************************************************************************************************/
/********************************ASM Test RULE and SPLICE Section dump data***********************************/
/*************************************************************************************************************/
#define ASM_TEST_SFM_RULE_SECTION_LENGTH    (67U)       /*Rule section Length*/
static uint8_t AsmTestRuleSectionData[ASM_TEST_SFM_RULE_SECTION_LENGTH] = {
                                                0xfc,0x30,0x40,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0xff,0xf0,0x30,
                                                0xff,0x0,0x0,0x0,0x1,0x2,0xf0,0x1f,0x0,0x1e,0x61,0xdc,0x4c,
                                                0x1f,0x1,0x0,0x1e,0x0,0xf,0x1,0x1,0x1,0x0,0x0,0x25,0x80,0x7f,
                                                0xf0,0x0,0xf0,0x0,0xf0,0x0,0xf0,0x4,0x2,0x2,0x0,0x1,0x1,0xf0,
                                                0x6,0x1,0x4,0x12,0x40,0x24,0x0,0x0,0x0,0x21,0x1f,0xe0,0x53
                                            };


#define ASM_TEST_SFM_SPLICE_SECTION_LENGTH  (50U)       /*Splice section Length*/
static uint8_t AsmTestSpliceSectionData[ASM_TEST_SFM_SPLICE_SECTION_LENGTH] = {
                                                0xfc,0x30,0x2f,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0xff,0xf0,0x14,
                                                0x5,0x1e,0x61,0xdc,0x4c,0x7f,0xef,0xfe,0x9e,0x86,0x8f,0xc5,
                                                0xfe,0x0,0x29,0x32,0xe0,0x0,0x0,0x0,0x0,0x0,0xa,0x0,0x8,0x43,
                                                0x55,0x45,0x49,0x1e,0x61,0xdc,0x4c,0xdd,0x35,0x84,0x54
                                              };
/************************************************************************************************************/
/*********************************************************************/
/*                          ASM TEST APIs                            */
/*********************************************************************/

/*===========================================================================*/
/**  @brief function to trigger rule and splice section callback
***  @Paramin SCTE35RequestHandle  - used to identify the request is for rule or splice.
***  @retval ASM_COMMON_STATUS_OK on success.
*/
void ASM_TEST_MPL_Session_ProcessSCTE35SectiondataClbk(ASM_SFM_SECTION_REQUEST_HANDLE SCTE35RequestHandle);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief function to Delete the rules and splice section data
***  @retval void
*/
SYSTEM_STATUS ASM_TEST_SFM_API_MPEG_DeleteSection(void);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief function to Get the rule and splice section data
***  @Paramin hSectionRequest  - used to identify the request is for rule or splice.
***  @paramout section_length  - length of rule or splice section data
***  @paramout section_data    - rule or splice section data
***  @retval ASM_COMMON_STATUS_OK on success, ASM_COMMON_STATUS_FAILURE on failure
*/
SYSTEM_STATUS ASM_TEST_SFM_API_MPEG_GetSection(ASM_SFM_SECTION_REQUEST_HANDLE hSectionRequest,
                                               uint32_t *section_length,
                                               uint8_t **section_data);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Get Media connection
***  @retval MCM_MEDIACONN_HANDLE
*/
MCM_MEDIACONN_HANDLE ASM_TEST_Get_MediaConnection(void);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Create the ASM session and Performs Deviceman States
*
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*
*/
SYSTEM_STATUS ASM_TEST_Request(ASM_TEST_REQUEST action);

/*===========================================================================*/


#endif      /* _ASM_TEST_H_ */

