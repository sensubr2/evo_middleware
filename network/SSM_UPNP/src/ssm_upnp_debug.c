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
#include "diag_log.h"
#include "ssm_upnp_debug_private.h"

#if 0
/**@ brief Global mutex for ssm debug calls */
pthread_mutex_t debugStringMutex = PTHREAD_MUTEX_INITIALIZER;
#endif

/* @brief SSM UPNP XML context */
extern SYSTEMUTIL_CTX_Context g_SSM_UPNP_xml_ctx;

/** @brief SSM UPNP diagnostics segment id */
DIAG_LOG_uiSegmentId_t g_DiagSsmUpnpSegId = 0U;

/** @brief SSM UPNP diagnostics segment id */
DIAG_LOG_uiSegmentId_t g_DiagSsmUpnpExtraSegId = 0U;



void SSM_UPNP_SetUpnpDiagSegId(DIAG_LOG_uiSegmentId_t segmentId)
{
    g_DiagSsmUpnpSegId = segmentId;
}

void SSM_UPNP_SetUpnpDiagExtraSegId(DIAG_LOG_uiSegmentId_t segmentId)
{
    g_DiagSsmUpnpExtraSegId = segmentId;
}

/*
 common funcs to cut down klokwork errs
 one day they could be ifdeffed back to their originals
*/
void* SSM_UPNP_INT_TO_PTR( uint32_t val)
{
    SSM_ptrint convert;
    convert.cvt.val = val;
    return convert.cvt.ptr;
}
uint32_t SSM_UPNP_PTR_TO_INT( void* ptr)
{
    SSM_ptrint convert;
    convert.cvt.ptr = ptr;
    return convert.cvt.val;
}
#ifdef RELEASE
int SSM_UPNP_GETERRNO( void )
{
    /* no debug */
    return 0;
}
void SSM_UPNP_CLEARERRNO( void )
{
    /* no debug */
}
#else
int SSM_UPNP_GETERRNO( void )
{
    return errno;
}
void SSM_UPNP_CLEARERRNO( void )
{
    errno = 0;
}
#endif
#ifdef SSM_COMPONENT_TEST_PRINT
void SSM_UPNP_COMPONENT_TEST_PRINT_DOCUMENT( const char * format,
                                        SYSTEMUTIL_XML_Document_t doc)
{
    if( doc != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
    {
        uint8_t *xml_doc = SYSTEMUTIL_XML_DocumenttoString(doc, g_SSM_UPNP_xml_ctx);
        if (xml_doc != NULL)
        {
            printf(format, xml_doc);
            SYSTEMUTIL_XML_FreeDOMString(xml_doc, g_SSM_UPNP_xml_ctx);
        }
    }
}
#endif

