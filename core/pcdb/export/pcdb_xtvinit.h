/*****************************************************************************
*  Copyright (c) 2009  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name           : PCDB
*  Task/Module Name       :
*  File Name              : PCDB_XTVINIT
*  Author                 : Sahana Vadwa
*  Originated             : 14 Oct 2013
*
*  Description            : This file provides the required XTV INIT interface for accessing the PCDB component 
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

#ifndef _PCDB_XTVINIT_H
#define _PCDB_XTVINIT_H

#ifdef __cplusplus
extern "C" {
#endif

#include "xtvtypes.h"
#include "xtvser_common.h"


/** @addtogroup general_definitions */
/*! @{ */

/*******************************************************************************
*
*  Function Name : PCDB_Init
*
*******************************************************************************/
/*!
    \brief Initialize PCDB

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.

    Called after all modules of XTV are initialized.
*/
XSTATUS PCDB_Init ( void );
/*! @} */

/** @addtogroup general_definitions */
/*! @{ */

/*******************************************************************************
*
*  Function Name : PCDB_Term
*
*******************************************************************************/
/*!
    \brief Shuts down PCDB

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.

*/
XSTATUS PCDB_Term ( void );
/*! @} */

/** @addtogroup general_definitions */
/*! @{ */

/*******************************************************************************
*
*  Function Name : PCDB_Run
*
*******************************************************************************/
/*!
    \brief Starts PCDB configuration. Called after catalog is running.

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.

*/
XSTATUS PCDB_Run ( void );
/*! @} */

/** @addtogroup general_definitions */
/*! @{ */

/*******************************************************************************
*
*  Function Name : PCDB_EnterMode
*
*******************************************************************************/
/*!
    \brief Start specific mode in PCDB.

    \param[in] mode The required mode to start.
    \param[in] action The required action.
    \param[in] cb callback function to call at completetion, in case this EnterMode function is asynchronous.
    \param[in] tag Should be sent as a parameter to the above cb. For the caller-use.

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.
*/
PUBFUNC XSTATUS PCDB_EnterMode(
                            _in_ XSYSTEM_MODE_BITMASK       mode,
                            _in_ XSYSTEM_MODE_ACTION        action,
                            _in_ XINIT_CHANGE_MODE_CALLBACK cb,
                            _in_ XULONG                     tag);
/*! @} */

/** @addtogroup general_definitions */
/*! @{ */

/*******************************************************************************
*
*  Function Name : PCDB_PCAT_XCAT_SyncComplete_Notify
*
*******************************************************************************/
/*!
    \brief Callback from XINIT to notify PCDB of PCAT and XCAT Sync Completion status.

    \param[in] bSyncSuccess Sync Completion status.
*/
void PCDB_PCAT_XCAT_SyncComplete_Notify( _in_ XBOOL bSyncSuccess);

/*! @} */

#ifdef __cplusplus
}
#endif

#endif //_PCDB_XTVINIT_H


