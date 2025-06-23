/*******************************************************************************
 *                  Copyright (c) 2012  : NDS                                  *
 *                                                                             *
 *         P R O P R I E T A R Y        C O N F I D E N T I A L                *
 *                                                                             *
 *  The copyright of this document is vested in NDS Limited. without           *
 *  whose prior written permission its contents must not be published,adapted  *
 *  or reproduced in any form or disclosed or issued to any third party.       *
 ******************************************************************************/

/*! \file sdbmevent.h
 *  \brief This module is resposible for event handling.
 *
 *  \author RavichandranR
 *
 */


#ifndef _SDBMEVENT_H_
#define _SDBMEVENT_H_


/*******************************************************************************
 *                  Public Function Prototypes (Intra Module)                  *
 ******************************************************************************/

/*!
 *
 * \brief This method is responsible for processing of events
 * \param[in] event  - event id
 * \param[in] payload - payload information
 * \return STATUS if success returns OK, otherwise ERROR
 */
STATUS SDBMEVENT_Handler(ULONG event, void *payload);

/*!
 *
 * \brief This method is responsible for Notifying Events to registered Clients
 * \param[in] event  - event id
 * \param[in] payload - payload information
 * \return STATUS if success returns OK, otherwise ERROR
 */
STATUS SDBMEVENT_NotifySIUpdate(ULONG event, void *payload);

#endif /*_SDBM_EVENT_H_*/

