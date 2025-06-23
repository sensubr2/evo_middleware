/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************/

/*! \file dvrwrapper.h
 *  \brief DVR Wrapper
 *
 *  Wrapper fucnction to configuring modes for DVR lite box.
 *
 *  \author pranayj
 *  $Revision:   1.0  $$Date:   Aug 13 2009 16:01:58  $
 *
 */

#ifndef _DVRWRAPPER_H_
#define _DVRWRAPPER_H_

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
 typedef enum
    _DVRWRAP_MODE
    {
        DVRWRAP_MODE_NONE = 0,
        DVRWRAP_MODE_LIVE,
        DVRWRAP_MODE_PVR
    }DVRWRAP_MODE;

 /*******************************************************************************
 *                            Typedef Structures                               *
 ***************************************************************************** */

/*******************************************************************************
 *                          Public Function Prototypes                         *
 ***************************************************************************** */
DVRWRAP_MODE DVRWRAP_GetCurrentMode(void);

void DVRWRAP_SetCurrentMode(DVRWRAP_MODE mode);

XSTATUS DVRWRAP_CommitMode(BOOLEAN commit);


#endif /* _DVRWRAPPER_H_ */

