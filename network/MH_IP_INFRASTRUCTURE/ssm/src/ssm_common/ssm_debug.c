/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.

    Description:


    Change History

    Date        Author      Description
    04/04/06    A. Bolt     Initial File

*************************************************************************/

#include <pthread.h>
#include <errno.h>
//#include "diag_log.h"
#include "ssm_debug.h"

#define DIAG_LOG_uiSegmentId_t unsigned int
#define DIAG_LOG_STATUS_SUCCESS 0x0U
#define false 0
#define true 1
#define DIAG_LOG_INVALID_SEGMENTID   (0x00BEDEADUL)


/**@ brief Global mutex for ssm debug calls */
pthread_mutex_t debugStringMutex = (pthread_mutex_t)PTHREAD_MUTEX_INITIALIZER;

/** @brief Client diagnostics segment id */
DIAG_LOG_uiSegmentId_t g_DiagClientSegId = 0U;

/** @brief Server diagnostics segment id */
DIAG_LOG_uiSegmentId_t g_DiagServerSegId = 0U;

/** @brief Common diagnostics segment id */
DIAG_LOG_uiSegmentId_t g_DiagCommonSegId = DIAG_LOG_INVALID_SEGMENTID;

/** @brief Test diagnostics segment id */
DIAG_LOG_uiSegmentId_t g_DiagTestSegId = 0U;

extern SYSTEMUTIL_CTX_Context g_ssm_server_ctx;

/** @brief Function to set client diagnostic segment id
    @param[in] segmentId
  */
void SSM_DEBUG_SetClientDiagSegId(DIAG_LOG_uiSegmentId_t segmentId)
{
    g_DiagClientSegId = segmentId;
}


/** @brief Function to set server diagnostic segment id
    @param[in] segmentId
  */
void SSM_DEBUG_SetServerDiagSegId(DIAG_LOG_uiSegmentId_t segmentId)
{
    g_DiagServerSegId = segmentId;
}


/** @brief Function to set common diagnostic segment id
    @param[in] segmentId
  */
void SSM_DEBUG_SetCommonDiagSegId(DIAG_LOG_uiSegmentId_t segmentId)
{
    g_DiagCommonSegId = segmentId;
}

/** @brief Function to set test diagnostic segment id
    @param[in] segmentId
  */
void SSM_DEBUG_SetTestDiagSegId(DIAG_LOG_uiSegmentId_t segmentId)
{
    g_DiagTestSegId = segmentId;
}

/** @brief Retrives common diagnostics segment id
  * @return Diagnostics segment id
  */
DIAG_LOG_uiSegmentId_t SSM_DEBUG_GetCommonDiagSegmentId(void)
{
    return g_DiagCommonSegId;
}

/*
 common funcs to cut down klokwork errs
 one day they could be ifdeffed back to their originals
*/
void* SSM_INT_TO_PTR( uint32_t val)
{
    SSM_ptrint convert;
    convert.cvt.val = val;
    return convert.cvt.ptr;
}
uint32_t SSM_PTR_TO_INT( void* ptr)
{
    SSM_ptrint convert;
    convert.cvt.ptr = ptr;
    return convert.cvt.val;
}
#ifndef SSM_COMPONENT_TEST
int SSM_GETERRNO( void )
{
    return errno;
}
void SSM_CLEARERRNO( void )
{
    errno = 0;
}
#endif
#ifdef SSM_COMPONENT_TEST_PRINT
void SSM_COMPONENT_TEST_PRINT_DOCUMENT( char * format,
                                        SYSTEMUTIL_XML_Document_t doc)
{
    if( doc != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
    {
        uint8_t *xml_doc = SYSTEMUTIL_XML_PrintDocument(doc);
        if (xml_doc != NULL)
        {
            printf(format, xml_doc);
            SYSTEMUTIL_XML_FreeDOMString(xml_doc, g_ssm_server_ctx);
        }
    }
}
#endif
