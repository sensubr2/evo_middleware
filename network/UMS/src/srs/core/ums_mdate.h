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

#ifndef UMS_MDATE_H_
#define UMS_MDATE_H_

#include "systemtime.h"
#include "systemutil_xml.h"

#include "ums_bm.h"


/** @cond PRIVATE_API */

/** @defgroup UMS_MDATE Multiple Date Module
 * @ingroup UMS_SRS_SERVER
 *
 * This module encapsulates the specification of multiple dates, encoding that
 * specification over UPnP, and recovering the meaning.
 *
 * It supports the following date/time formats specified in Appendix D.2 of
 * the SRS specification.
 *
 * @li date-time e.g. 2011-02-15T15:00:00Z
 * @li day-of-yr-time 02-15T15:00:00Z
 * @li named-day-time e.g. TUET15:00:00Z
 * @li T-labelled-time e.g. T15:00:00Z
 * @li NOW
 *
 */

/** @addtogroup UMS_MDATE
 * @{
 */

/* forward declaration */
struct UMS_BM_Mdate;

/** Converts SYSTEMTIME_CLOCK_CALENDAR day_of_week to UMS MD day */
#define UMS_MD_DAY_OF_WEEK_TO_UMS_DY(day_of_week) ((uint8_t)(1u << (day_of_week)))

/** Create a multi-date specification based on a SYSTEMTIME_TIMEDATE time.
 *
 * @note When the caller has finished with the multi-date specification,
 * #UMS_MD_Destroy should be called.
 *
 * @param[in] timedate - time to convert.
 *
 * @param[in] days - only valid if \p signup_freq is #UMS_BM_FREQ_WEEKLY.
 *                   Specifies days (using OR'd UMS_BM_DAY_XXX values)
 *                   if set to #UMS_BM_DAY_UNDEF then will be set to day specified
 *                   by \p timedate.
 *
 * @param[in] signup_freq - Signup frequency. For a one off occurence this
 * should be set to #UMS_BM_FREQ_ONCE.
 *
 * @return pointer to multi-date specification if successful else NULL.
 */
struct UMS_BM_Mdate *UMS_MD_Create(SYSTEMTIME_TIMEDATE timedate,
                                   uint8_t days,
                                   enum UMS_BM_Freq signup_freq);

/** Parses the supplied upnp string to create a multi-date specification.
 *
 * @note When the caller has finished with the multi-date specification,
 * #UMS_MD_Destroy should be called.
 *
 * @param[in] upnp_string - UPnP string to convert
 *
 * @return pointer to multi-date specification if successful else NULL.
 */
struct UMS_BM_Mdate *UMS_MD_Read(const DOMString upnp_string);

/** Destroys a previously allocated multi-date specification.
 *
 * @param[in] mdate - multi-date specification to destroy.
 *
 * @retval #UMS_STATUS_OK - successfully destroyed multi-date specification.
 *
 * @retval #UMS_STATUS_FAILED - failed to destroy multi-date specification.
 */
SYSTEM_STATUS UMS_MD_Destroy(struct UMS_BM_Mdate *mdate);

/** Tries to merge multi-date specifications.
 *
 * @note For the supplied multi-dates they must have a frequency of
 * #UMS_BM_FREQ_WEEKLY and identical times in terms of hours, minutes and seconds.
 * The days specified by /p mdate will be added to /p target. If this results
 * in all days being set i.e. MON - SUN then  the frequency will be changed to
 * #UMS_BM_FREQ_DAILY in the /p target.
 *
 * @param[in,out] target - target multi-date specification to merge to.
 *
 * @param[in] mdate - multi-date specification to merge from.
 *
 * @retval #UMS_STATUS_OK - successfully merged multi-date specifications.
 *
 * @retval #UMS_STATUS_FAILED - failed to merge multi-date specifications.
 */
SYSTEM_STATUS UMS_MD_Merge(struct UMS_BM_Mdate *target, const struct UMS_BM_Mdate *mdate);

/** Sets the frequency of the multi-date specification to daily.
 *
 * @param[in] mdate - multi-date specification to set to daily.
 *
 * @retval #UMS_STATUS_OK - successfully updated frequency.
 *
 * @retval #UMS_STATUS_FAILED - failed to update frequency.
 */
SYSTEM_STATUS UMS_MD_Daily(struct UMS_BM_Mdate *mdate);

/** Sets the frequency of the multi-date specification to weekly.
 *
 * @note If MON - SUN is supplied, the frequency of the multi-date specification
 * will be set to daily.
 *
 * @param[in] mdate - multi-date specification to set to weekly.
 *
 * @param[in] days - Bitfield of days in the week.
 *
 * @retval #UMS_STATUS_OK - successfully updated frequency.
 *
 * @retval #UMS_STATUS_FAILED - failed to update frequency.
 */
SYSTEM_STATUS UMS_MD_Weekly(struct UMS_BM_Mdate *mdate, uint8_t days);

/** Sets the frequency of the multi-date specification to annually.
 *
 * @note This routine will only accept multi-date specifications set by
 * date-time, day-of-yr-time and 'NOW'.
 *
 * @param[in] mdate - multi-date specification to set to annually.
 *
 * @retval #UMS_STATUS_OK - successfully updated frequency.
 *
 * @retval #UMS_STATUS_FAILED - failed to update frequency.
 */
SYSTEM_STATUS UMS_MD_Annually(struct UMS_BM_Mdate *mdate);

/** Returns the number of strings needed to represent the multi-date specification
 *  in SRS Appendix D.2 format.
 *
 * @param[in] mdate - multi-date specification to encode.
 *
 * @param[out] n - number of strings.
 *
 * @retval #UMS_STATUS_OK - successfully determined number of strings.
 *
 * @retval #UMS_STATUS_FAILED - failed to determine number of strings.
 */
SYSTEM_STATUS UMS_MD_NumStrings(const struct UMS_BM_Mdate *mdate, uint32_t *n);

/** Returns the n'th string that represents the multi-date specification
 * in SRS Appendix D.2 format.
 *
 * @note When the caller has finished with the string, #UMS_SV_free must be called.
 *
 * @param[in] mdate - multi-date specification to encode.
 *
 * @param[in] n - output the n'th string.
 *
 * @param[out] upnp_string - encoded string.
 *
 * @retval #UMS_STATUS_OK - successfully generated string.
 *
 * @retval #UMS_STATUS_FAILED - failed to generate string.
 */
SYSTEM_STATUS UMS_MD_AsString(const struct UMS_BM_Mdate *mdate,
                              uint32_t n,
                              UMS_String *upnp_string);

/** @} */

/** @endcond */

#endif /* UMS_MDATE_H_ */

