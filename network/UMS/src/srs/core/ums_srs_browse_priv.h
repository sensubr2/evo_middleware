/*
 * Copyright (c) NDS Limited 2012
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in NDS
 * Limited and may not be used except in accordance with the terms of
 * the licence that you have entered into with NDS Limited.  Use of
 * this material without an express licence from NDS Limited shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 */

#ifndef UMS_SRS_BROWSE_PRIV_H_
#define UMS_SRS_BROWSE_PRIV_H_


#include <stdbool.h>
#include <stdint.h>

#include "systemutil_xml.h"

#include "system_common.h"

#include "ums_srs.h"
#include "ums_bm.h"


/** @cond PRIVATE_API */

/** @defgroup UMS_SRSS_BROWSE_PRIV Internal SRSS Browse Interface
 *
 * @ingroup UMS_SRS_SERVER
 *
 * Module containing common SRSS browse internal functions.
 */

/** @addtogroup UMS_SRSS_BROWSE_PRIV
 * @{
 */

/* Forward declaration */
struct UMS_BM_Mdate;

/** Parameters for booking by cdsNonEPG i.e. manual or review buffer bookings */
struct srs_book_by_cdsnonepg
{
    /* common parameters */
    struct UMS_BM_Mdate *start_time;
    uint32_t duration;

    bool is_manual_booking;

    /* manual bookings only */
    SYSTEMLOCATOR_Handle channel;
    bool recurring;
    struct UMS_BM_RecLimits rec_limits;

    /* review buffer bookings only */
    SYSTEMLOCATOR_Handle review_buff_loc;
};

/** Parameters for booking_by series */
struct srs_book_by_series
{
    uint32_t series_id;
    struct UMS_BM_RecLimits rec_limits;
};

/** Parameters for booking_by program code */
struct srs_book_by_prog_code
{
    UMS_String prog_code;
    UMS_String offer_id;
};

/** Record Schedule parameters */
union srs_rs_params
{
    struct srs_book_by_series series;
    struct srs_book_by_prog_code program_code;
    SYSTEMLOCATOR_Handle event;
    struct srs_book_by_cdsnonepg cdsnonepg;
};

/** Parameters needed for constructing SRS RecordSchedule document.
 *
 * \e prog_code in \e params is only valid when \e class_name is #UMS_CAT_SRS_CLASS_PROGRAMCODE.
 * \e series in \e params is only valid when \e class_name is #UMS_CAT_SRS_CLASS_CONTENTID.
 * \e event in \e params is only valid when \e class_name is #UMS_CAT_SRS_CLASS_CDSEPG.
 * \e cdsnonepg in \e params is only valid when \e class_name is #UMS_CAT_SRS_CLASS_CDSNONEPG.
 * If an uncommitted booking was created because of a conflict or because a
 * purchase is required then \e abnormal_tasks_exist will be set to true and
 * \e task_err will indicate the reason.
 */
struct srs_rec_sched_params
{
    enum UMS_CAT_SRS_Class class_name;
    bool signup;
    char srs_obj_id[UMS_SRS_OBJ_ID_BUFF_LEN];
    const UMS_String recording_storage_unit;
    const UMS_String recording_media_type;
    uint32_t task_count;
    const UMS_String title;
    enum UMS_CAT_SRS_ScheduleState scheduleState;
    bool abnormal_tasks_exist;
    enum UMS_CAT_TASK_ERR task_err;
    union srs_rs_params params;
    const UMS_String desired_rec_quality;
};

/** Generates SRS RecordSchedule document.
 *
 * This can be called when e.g. generating CreateRecordSchedule response or
 * BrowseRecordSchedules.
 *
 * The properties added to the SRS document are dependent on /p params e.g.
 * class name to add.
 *
 * @param[in] params - RecordSchedule params needed to determine property values.
 *
 * @param[out] srs_doc - SRS XML doc. containing RecordSchedule.
 */
SYSTEM_STATUS UMS_SRSS_GetRecSchedSrsDoc(const struct srs_rec_sched_params *params,
                                         SYSTEMUTIL_XML_Document_t *srs_doc);

/** @} */

/** @endcond */

#endif /* UMS_SRSS_BROWSE_PRIV_H_*/
