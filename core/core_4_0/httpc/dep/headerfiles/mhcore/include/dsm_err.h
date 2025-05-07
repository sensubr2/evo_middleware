/*****************************************************************************
*  Copyright (c) 1995 - 1999  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Core 3
*  Task/Module Name    :    DSMCC
*  File Name           :    dsm_err.h
*  Author              :    Nick Howroyd
*
*  Description         :    DSMCC Error Codes
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#ifndef DSM_ERR_INCLUDED
#define DSM_ERR_INCLUDED

/* Has to be configured in core_4_0_libraries.mk to enable DSM log
#define DSM_INFO_DEBUG_STRINGS
*/

/****** Defines ******/

/*Error levels */
#define        DSM_ERROR_LEVEL_MASK                   (0xF000)
#define        DSM_NO_ERROR_LEVEL                     (0x0000)
#define        DSM_RECOVERABLE_ERROR                  (0x1000)
#define        DSM_UNRECOVERABLE_ERROR                (0xF000)

/*Error types */
#define        DSM_ERROR_TYPE_MASK                    (0x0FFF)

 /*NAV errors*/
#define        NAV_DBD_FROM_SDT_FAILURE               (0x0001)
#define        NAV_PID_FROM_PMT_FAILURE               (0x0002)
#define        NAV_DSI_SIENQ_FAILURE                  (0x0007)
#define        NAV_DII_SIENQ_FAILURE                  (0x0008)
#define        NAV_MOD_SIENQ_FAILURE                  (0x0009)
#define        NAV_OBJECT_NOT_FOUND_IN_MOD            (0x000a)
#define        NAV_OBJECT_NOT_FOUND_IN_SRG            (0x000b)
#define        NAV_READ_INVALID_OBJ_REF               (0x000c)
#define        NAV_READ_SECTIONS_FAILURE              (0x000d)
#define        NAV_READ_PREMATURE                     (0x000e)
#define        NAV_READ_BUFFER_ERROR                  (0x000f)
#define        NAV_REQUEST_PREMATURE                  (0x0010)
#define        NAV_MULTI_DII_NOT_SUPPORTED            (0x0011)
#define        NAV_UNSCHEDULED_MOD_ARRIVAL            (0x0012)
#define        NAV_UNSCHEDULED_DII_ARRIVAL            (0x0013)
#define        NAV_UNSCHEDULED_DSI_ARRIVAL            (0x0014)
#define        NAV_ENABLED_ALREADY                    (0x0015)
#define        NAV_DSI_TIMEOUT                        (0x0016)
#define        NAV_DII_TIMEOUT                        (0x0017)
#define        NAV_MOD_TIMEOUT                        (0x0018)
#define        NAV_SRG_TIMEOUT                        (0x0019)
#define        NAV_CREATE_OBJECT_REF_FAILURE          (0x001a)
#define        NAV_NO_START_OBJECT                    (0x001b)
#define        NAV_CANCEL_INVALID_OBJ_REF             (0x001c)
#define        NAV_SRG_BUFFER_INVALID                 (0x001d)
#define        NAV_CAROUSEL_NOT_AVAILABLE             (0x001e)

  /*MCM Errors*/
#define        MCM_DSI_SCHED_ACQ_FAILURE              (0x0101)
#define        MCM_DII_SCHED_ACQ_FAILURE              (0x0102)
#define        MCM_MOD_SCHED_ACQ_FAILURE              (0x0103)
#define        MCM_UNSCHEDULED_DII_ACQ                (0x0104)
#define        MCM_UNSCHEDULED_MOD_ACQ                (0x0105)
#define        MCM_CACHE_FULL_ERROR                   (0x0106)
#define        MCM_MSG_NOT_FOUND_IN_CACHE             (0x0107)
#define        MCM_MSG_OPEN_CLOSE_MISMATCH            (0x0108)
#define        MCM_UNSCHEDULED_DII_TIMEOUT            (0x0109)
#define        MCM_UNSCHEDULED_MOD_TIMEOUT            (0x010a)
#define        MCM_READ_PREMATURE                     (0x010b)
#define        MCM_DII_SIENQ_FAILURE                  (0x010c)
#define        MCM_MOD_LOCK_FAILURE                   (0x010d)
#define        MCM_DII_LOCK_FAILURE                   (0x010e)
#define        MCM_DSI_LOCK_FAILURE                   (0x010f)
#define        MCM_CAROUSEL_ID_MISMATCH               (0x0110)
#define        MCM_UNSCHEDULED_DSI_ACQ                (0x0111)
#define        MCM_INCORRECT_MODULE_CACHED            (0x0112)
#define        MCM_INCORRECT_DII_CACHED               (0x0113)
#define        MCM_INCORRECT_VERSION_MOD_ACQUIRED     (0x0114)
#define        MCM_FAILED_TO_QUALIFY_VERSION_NUMBER   (0x0115)

  /*SIEnq Errors*/
#define       SIENQ_TAP_USE_NOT_BIOP_OBJECT_USE       (0x0201)
#define       SIENQ_OPEN_DSM_TABLE_FAILURE            (0x0202)
#define       SIENQ_LOCATE_FIRST_SECTION_FAILURE      (0x0203)
#define       SIENQ_LOCATE_DSM_SUB_TABLE_FAILURE      (0x0204)
#define       SIENQ_COMPONENT_ID_NOT_OBJECT_LOCATION  (0x0205)
#define       SIENQ_COMPONENT_ID_NOT_TAG_CONNBINDER   (0x0206)
#define       SIENQ_SELECTOR_NOT_MESSAGE              (0x0207)
#define       SIENQ_TAP_USE_NOT_BIOP_DEL_PARA         (0x0208)
#define       SIENQ_PROFILE_ID_NOT_TAG_BIOP           (0x0209)
#define       SIENQ_MISMATCHED_OBJECT_TYPE            (0x020a)
#define       SIENQ_INVALID_BIOP_HEADER               (0x020b)
#define       SIENQ_SECTION_LOCATION_FAILURE          (0x020c)
#define       SIENQ_UNHANDLED_OBJECT_TYPE             (0x020d)
#define       SIENQ_LAST_SECTION_REACHED              (0x020e)
#define       SIENQ_BUFFER_ERROR                      (0x020f)
#define       SIENQ_SELECTOR_LENGTH_ZERO              (0x0210)
#define       SIENQ_START_NAME_BUFFER_ERROR           (0x0211)

  /*General Errors*/
#define        GEN_UNHANDLED_OS_MSG_RECEIVED          (0x0301)
#define        GEN_UNHANDLED_DVB_MSG_RECEIVED         (0x0302)
#define        GEN_MSG_TIMEOUT_OCCURED                (0x0303)
#define        GEN_LOW_SECTION_MEMORY                 (0x0304)
#define        GEN_DYNAMIC_MEMORY_FAILURE             (0x0305)
#define        GEN_OS_POST_TO_OFS_ERROR               (0x0306)
#define        GEN_OS_POST_READ_ERROR                 (0x0307)
#define        GEN_OS_POST_REQUEST_ERROR              (0x0308)
#define        GEN_OS_POST_DELETE_ERROR               (0x0309)
#define        GEN_OS_SYNC_READ_ERROR                 (0x030a)
#define        GEN_OS_SYNC_VER_ENQ_ERROR              (0x030b)
#define        GEN_OS_POST_ENQ_OBJ_VER_ERROR          (0x030c)
#define        GEN_OS_POST_READ_START_URL             (0x030d)
#define        GEN_OS_SYNC_START_URL_READ_ERROR       (0x030e)

 /*Trigger Handler Errors*/
#define        TRG_DETAILS_SIENQ_FAILURE              (0x0401)
#define        TRG_TRIGGER_SIENQ_FAIL                 (0x0402)
#define        TRG_SCHED_ACQ_FAILURE                  (0x0403)
#define        TRG_DESCHED_ACQ_FAILURE                (0x0404)
#define        TRG_TIMEOUT                            (0x0405)
#define        TRG_UNRECOGNISED_STATE                 (0x0406)


/******* Fn prototyope definitions *********/

extern void DSMError(USHORT error_code);/*(dsmtask.c)*/

#ifdef DSM_INFO_DEBUG_STRINGS
extern void DSMInfo(UBYTE *info);
#endif


#endif /*DSM_ERR_INCLUDED*/

