/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************/

/*! \file lps_tag.h
 *  \brief LPS TAG.
 *
 *  Interfaces to Folder feature
 *
 *  $$Author: $
 *
 */

#ifndef _LPS_TAG_H_
#define _LPS_TAG_H_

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

/*! brief To initializes tag views
 *
 *
 * \retVal : STATUS
 */
STATUS LPSTAG_Initialise(void);

/*! brief Closes the tag views
 *
 *
 * \retVal : STATUS
 */
STATUS LPSTAG_Terminate(void);

/*! brief Checks if the Folder contains the event
 *
 * \param : catalog_handle
 * \param : is_associated - flag which denotes if the event is present
 * \param : program_handle
 * \param : tag_handle -the folder id
 *
 * \retVal : XSTATUS -OK on success, ERROR if an error occurred
 */
XSTATUS LPSTAG_IsEventTaggedToFolder(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _in_ XUSHORT tag_handle,_out_ XBOOL *is_associated);

#endif /* _LPS_TAG_H_ */

