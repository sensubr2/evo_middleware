/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************/

/*! \file lpsapi_xclient.h
 *  \brief wrapper for xtv client APIs.
 *
 *  Interfaces to xtv client APIs, can be extended with new APIs if anymore
 *  fuctionality required from XCLIENT
 *
 *  \author Chinnusamy R
 *  \see xwrap_client.h
 */

#ifndef _LPSAPI_XCLIENT_H_
#define _LPSAPI_XCLIENT_H_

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
 /******************************************************************************
 *                            Typedef Structures                               *
 ***************************************************************************** */

/*! \brief The below Structure will have the parameters which required to register
 *  a client with XTV module
 */
typedef struct _LPS_XCLIENT_PARAMS
{
    XUCHAR *client_name;
    /* The callback function which will be triggered when an event generated which
       is clien interested*/
    XCLIENT_notifyFUNC func;
    /* To mention the event notification group for which client interested */
    XULONG notify_group_mask;
}LPS_XCLIENT_PARAMS;

/*******************************************************************************
 *                          Public Function Prototypes                         *
 ***************************************************************************** */

/*! \brief Registers as a client with XTV module to get the notifications in the
 *         registered callback
 *
 * \param[in] : register_params
 * \param[out] : *xtv_client_id - registered id will be returned to caller
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_RegisterWithXCLIENT(_in_ LPS_XCLIENT_PARAMS *register_params,
    _out_ XCLIENT_ID *xtv_client_id);

/*! \brief Unregisters the client with XTV
 *
 * \param : xtv_client_id
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_UnregisterWithXCLIENT(_in_ XCLIENT_ID xtv_client_id);

#endif /*_LPSAPI_XCLIENT_H_*/

