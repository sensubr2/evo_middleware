/******************************************************************************
*

 *  Copyright (c) 2012  : NDS
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Limited. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.

******************************************************************************

 *! \file apputil.h
 *  \brief Common Utilities module.
 *
 *  This module is responsible for provide common utilities required
 *  for implementation of NGB-J & NGB-H
 *
 *  \author SatishA
 ******************************************************************************/

#ifndef _APPUTIL_H_
#define _APPUTIL_H_

/*!
 *  @brief - The supported Generator types
 */
typedef enum _GENERATOR_TYPE
{
    GENERATOR_TYPE_SESSION_ID,              /* Session Id unique for Global/Auto Search */
    GENERATOR_TYPE_GLOBAL_SEARCH_MANAGER,   /* Manager Id unique for Global Search */
    GENERATOR_TYPE_LAST
} GENERATOR_TYPE;

/*! \brief This method Generates a unique Id for each request for a given type.
 *  \param[in] The Genarator Type.
 *  \param[out] The generator Id.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS APPUTIL_GenerateUniqueId(GENERATOR_TYPE gen_type, ULONG *gen_id);

/*! \brief This method used to convert decimal to BCD
 *  \param[in] Decimal Value
 *  \retval BCD value
 */
ULONG APPUTIL_ConvertDecimalToBCD(ULONG value);

/*! \brief Initialization of the file
 *  \retval None
 */
void APPUTIL_Init(void);

/*! \brief This method copy src to dest based on size including NULL
 *  \param[out] destination
 *  \param[in] source
 *  \param[in] size of destination
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
 STATUS APPUTIL_DvbStrnCpy(UBYTE *dest, const UBYTE *src, USHORT count);

#endif /* _APPUTIL_H_ */

