/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************/

/*! \file lpsapi_util.h
 *  \brief LPS Utilities Module.
 *
 *  Interfaces to LPS Utilities Module
 *
 *  \author Chinnusamy R
 *
 */

#ifndef _LPSAPI_UTIL_H_
#define _LPSAPI_UTIL_H_

/*******************************************************************************
 *                               Includes                                       *
 *******************************************************************************/
#include "content_util.h"

/*******************************************************************************
 *                               Defines                                       *
 *******************************************************************************/

/*************************************Common Macros******************************/

/* These macros defined to interpret BigEndian payload data without knowledge of CPU arch.*/
#define GET_USHORT_FROM_BE_PAYLOAD(dest, srcbuf) \
        dest = ((USHORT)srcbuf[0] << 8) | ((USHORT)srcbuf[1]);  \
        srcbuf += sizeof(USHORT)

#define GET_ULONG_FROM_BE_PAYLOAD(dest, srcbuf) \
        dest = ((ULONG)srcbuf[0] << 24) | ((ULONG)srcbuf[1] << 16) |  \
               ((ULONG)srcbuf[2] << 8) | ((ULONG)srcbuf[3]); \
               srcbuf += sizeof(ULONG)

#define GET_UBYTE_FROM_PAYLOAD(dest, srcbuf) dest = *srcbuf++

#define APPEND_USHORT_TO_BE_PAYLOAD(buff, shortvalue) \
            *buff++ = (UBYTE)(shortvalue>>8); \
            *buff++ = (UBYTE)(shortvalue)

#define APPEND_ULONG_TO_BE_PAYLOAD(buff, longvalue) \
            *buff++ = (UBYTE)(longvalue>>24); \
            *buff++ = (UBYTE)(longvalue>>16); \
            *buff++ = (UBYTE)(longvalue>>8); \
            *buff++ = (UBYTE)(longvalue)

#define APPEND_UBYTE_TO_PAYLOAD(buff, bytevalue) *buff++ = bytevalue;

/* Maintain a macro for payload_copy which also increments offset alongwith */
#define PAYLOAD_COPY(dest,src,payload_offset,size)  \
        memcpy(dest, src, (size_t)size);            \
        payload_offset+=size;

/*******************************************************************************
 *                            Typedefs                                         *
 ***************************************************************************** */

/*******************************************************************************
 *                            Typedef enumerations                             *
 ***************************************************************************** */

 /*******************************************************************************
 *                            Typedef Structures                               *
 ***************************************************************************** */

/*******************************************************************************
 *                          Public Function Prototypes                         *
 ***************************************************************************** */
 /* For fixing Warning Type - [[-Wmissing-prototypes]] */
#ifdef ENABLE_LP64_SUPPORT
XSTATUS LPS_API_UTIL_GetXtvProgIdFromCU(_in_ UBYTE * content_identifier, _out_ ULONG *prog_id,
                                 _in_ ULONG buffer_length);
#endif
/*! brief Second Handler for LPS used to get the timer information & to update
 * the reminder notifications
 *
 * \param : NONE
 *
 * \retVal : STATUS - OK
 */
STATUS LPS_API_SecondHandler(void);

/*! brief Get the content identifier from given locator
 *
 * \param[in] : *loc
 * \param[out] : *content_identifier
 *
 * \retVal : STATUS - OK
 */
STATUS LPS_API_UTIL_GetContentIdentifierFromLocator(_in_ LOCATOR* loc,
	_out_ UBYTE* content_identifier);

/*! brief Get the content identifier from given xtv program id
 *
 * \param[in] : xtv_program_id
 * \param[out] : *content_identifier
 *
 * \retVal : STATUS - OK
 */
STATUS LPS_API_UTIL_GetContentIdentifierFromProgramId(_in_ ULONG xtv_program_id,
    _out_ UBYTE *content_identifier);

/*! brief Get the locator from content identifier
 *
 * \param[in] : *content_identifier
 * \param[out] : *loc
 *
 * \retVal : STATUS - OK
 */
STATUS LPS_API_UTIL_GetLocatorFromCU(_in_ UBYTE* content_identifier,
	_out_ LOCATOR* loc);

/*! brief get the locator type from content identifier
 *
 * \param[in] : *content_identifier
 * \param[out] : *loc_type
 *
 * \retVal : STATUS - OK
 */
STATUS LPS_API_UTIL_GetLocatorTypeFromCU(_in_ UBYTE* content_identifier,
	_out_ LOCATOR_TYPE *loc_type);

/*! brief get the origin type from content identifier
 *
 * \param[in] : *content_identifier
 * \param[out] : *origin_type
 *
 * \retVal : STATUS - OK
 */
STATUS LPS_API_UTIL_GetOriginTypeFromCU(_in_ UBYTE* content_identifier,
	_out_ CONTENT_ORIGIN_TYPE *origin_type);

/*! brief get the content reference
 *
 * \param[in] : *locator
 * \param[in] : buffer_length
 * \param[out] : *origin_type
 *
 * \retVal : STATUS - OK
 */
STATUS LPS_API_UTIL_GetContentReference(_in_ LOCATOR* locator,
    _out_ UBYTE* content_ref, _in_ ULONG buffer_length);

/*! brief change the endian of a long
 *
 * \param[in_out] : ULONG data
 * \param[in] : UBYTE number of bytes
 *
 */
void LPS_API_UTIL_ChangeEndianLong(_in_out_ ULONG * data , _in_ UBYTE num_bytes);

/*! brief change the endian of a short
 *
 * \param[in_out] : USHORT data
 *
 */
void LPS_API_UTIL_ChangeEndianShort(_in_out_ USHORT * data);

/*! brief change the Year,month & date to Julien date format
 *
 * \param[out] : local_mjd
 * \param[in] : year
 * \param[in] : month
 * \param[in] : day
 *
 */
void
    LPS_API_UTIL_YMDToModJulienDate (_out_ USHORT * local_mjd, _in_ USHORT year,
                                    _in_ UBYTE month, _in_ UBYTE day);


/*! brief : Convert BCD value to Decimal
 *
 *  \note
 *
 * \param : bcd_value   - bcd number to be converte to decimal.
 *
 * \retVal : ULONG      - decimal value
 */
ULONG LPS_API_UTIL_ConvertBCDtoDecimal(ULONG bcd_value);

XSTATUS LPS_API_UTIL_GetSeriesIdFromCU(_in_ UBYTE* content_identifier, _out_ ULONG *series_id,
                                 _in_ ULONG buffer_length);

XSTATUS LPS_API_UTIL_GetSignupIdFromCU(_in_ UBYTE * content_identifier, _out_ ULONG *signup_id,
                                 _in_ ULONG buffer_length);

XSTATUS LPS_API_UTIL_GetGroupFromCU(_in_ UBYTE* content_identifier, _out_  UBYTE* grp_id,
                                 _in_ ULONG buffer_length);

XULONG LPS_API_UTIL_GetXTVEventBookingTypeFromParams( _in_ XULONG xbooking_type,
                                                      _in_ XBOOL is_remind,
                                                      _in_ XBOOL is_record,
                                                      _in_ XBOOL is_manual,
                                                      _in_ XBOOL is_download,
                                                      _in_ XBOOL is_auto_tune);

STATUS LPS_API_UTIL_GetContentInstanceReference(_in_ LOCATOR* locator, 
                                                _in_ CU_GET_CONTENT_REF_TYPE content_ref_type, 
                                                _in_ ULONG buffer_length, _out_ UBYTE* content_ref);

#endif /* _LPSAPI_UTIL_H_ */

