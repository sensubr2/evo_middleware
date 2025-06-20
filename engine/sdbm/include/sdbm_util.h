/*******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file sdbm_util.h
 *  \brief Service Database Manager Utility Module.
 *
 *  Since sdbm module cannot include appbase.h some of the functions from
 *  appbase.h are moved here.
 *
 *  \author Franklin Suvi J
 *  \see appbase.h
 */

#ifndef _SDBMUTIL_H_
#define _SDBMUTIL_H_

#include "locator.h"

typedef enum _LETTER_CASE
{
    LETTER_CASE_UPPER,
    LETTER_CASE_LOWER
}LETTER_CASE;

/*******************************************************************************
 *                          Public Function Prototypes                         *
 ******************************************************************************/

/*! \brief Callback Registration
 *  \param[in] first_srv_ref First Service Reference.
 *  \param[in] second_srv_ref Second Service Reference.
 *  \retval TRUE/FALSE.
 */
BOOLEAN SDBMUTIL_CompareDVBServiceRef (SERVICE_REF *first_srv_ref,
        SERVICE_REF *second_srv_ref);

/*! \brief Returns the absolute difference.
 *  \param[in] value1
 *  \param[in] value2
 *  \retval Absolute difference.
 */
USHORT SDBMUTIL_GetAbsoluteDifference (USHORT value1, USHORT value2);

/* It will convert given string to requested case UPPERCASE/LOWERCASE */
STATUS SDBMUTIL_ChangeCase(UBYTE *s, LETTER_CASE case_type);
#endif
