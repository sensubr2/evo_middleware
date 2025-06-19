/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************/

/*! \file lps_pscadapter.h
 *  \brief LPS Psc Adapter.
 *
 *  Internal interfaces to LPS PSC Adapter
 *
 *  $$Author: $
 *
 */

#ifndef _LPS_PSCADAPTER_H_
#define _LPS_PSCADAPTER_H_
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
XSTATUS PSCAdapter_SecondHandler(void);

XSTATUS PSCAdapter_Init(void);

XSTATUS PSCAdapter_TableUpdateHandler(_in_ ULONG event, _in_ void *payload);

#endif /* _LPS_PSCADAPTER_H_ */

