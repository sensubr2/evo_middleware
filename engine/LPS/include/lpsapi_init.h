/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************/

/*! \file lpsapi_init.h
 *  \brief LPS initializaion.
 *
 *  Interfaces to LPS initialization Module
 *
 *  \author Chinnusamy R
 *
 */

#ifndef _LPSAPI_INIT_H_
#define _LPSAPI_INIT_H_


/*******************************************************************************
 *                               Includes                                       *
 *******************************************************************************/


/*******************************************************************************
 *                               Defines                                       *
 *******************************************************************************/
#define LPS_XCLIENT_MSG_GROUP (F_XCLIENT_MSG_GROUP_CATALOG_ADD |\
                                F_XCLIENT_MSG_GROUP_CATALOG_DELETE |\
                                F_XCLIENT_MSG_GROUP_CATALOG_UPDATE |\
                                F_XCLIENT_MSG_GROUP_CATALOG_RECORD |\
                                F_XCLIENT_MSG_GROUP_CATALOG_REMINDER |\
                                F_XCLIENT_MSG_GROUP_CATALOG_AUTOTUNE |\
                                F_XCLIENT_MSG_GROUP_CATALOG_PROPERTY_SET_CHANGED |\
                                F_XCLIENT_MSG_GROUP_XRCM_CONFLICT_OCCURRED) |\
                                F_XCLIENT_MSG_GROUP_XSIGNUP_EVENTS
/*******************************************************************************
 *                            Typedefs                                         *
 ***************************************************************************** */

/*******************************************************************************
 *                            Typedef enumerations                             *
 ***************************************************************************** */

/*! \brief System modes
 *  Defined to mention current recording ability of the system
 */
typedef enum _LPS_SYSTEM_MODE
{
    LPS_SYSTEM_MODE_NONE        = 0,
    LPS_SYSTEM_MODE_LIVE        = 1,
    LPS_SYSTEM_MODE_PVR         = 2
}LPS_SYSTEM_MODE;

/*******************************************************************************
 *                            Typedef Structures                               *
 ***************************************************************************** */

/*******************************************************************************
 *                          Public Function Prototypes                         *
 ***************************************************************************** */

/*! \brief To init LPS internal modules in bootup
 *
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS LPS_API_Init(void);

/*! \brief To initialize the booking with XTV
 *
 *  \param[in] sysmode_to_init
 *
 *  \retval XSTATUS - XSTATUS_OK On success, XSTATUS_ERROR On failure.
 */
XSTATUS LPS_API_InitializeBooking(LPS_SYSTEM_MODE sysmode_to_init);

#ifdef FEATURE_XTV_TWO_STEP_INIT
/*! \brief To uninitialize the booking with XTV, deregistering LPS as a client with LPS
 *
 *  \param[in] sysmode_to_init
 *
 *  \retval XSTATUS - XSTATUS_OK On success, XSTATUS_ERROR On failure.
 */
XSTATUS LPS_API_UninitializeBooking(LPS_SYSTEM_MODE sysmode_to_uninit);
#endif /*FEATURE_XTV_TWO_STEP_INIT*/

/*! \brief To get the registered client id of LPS with XTV
 *
 *  \param[out] *lps_xtv_client_id
 *
 *  \retval XSTATUS - XSTATUS_OK On success, XSTATUS_ERROR On failure.
 */
XSTATUS LPS_API_GetXTVClientID(_out_ XCLIENT_ID *lps_xtv_client_id);

#endif /* _LPSAPI_INIT_H_ */

