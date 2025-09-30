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

/*******************************************************************************
 *                               Defines                                       *
 *******************************************************************************/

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

#endif /* _LPSAPI_UTIL_H_ */

