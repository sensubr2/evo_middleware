/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************/

/*! \file lps_xpush.h
 *  \brief LPS XPUSH.
 *
 *  Interfaces to LPS internal modules for accessing XPUSH data
 *
 *  $$Author: $
 *
 */

#ifndef _LPS_XPUSH_H_
#define _LPS_XPUSH_H_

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


/************************************************************************************/
/* Function:     LPSXPUSH_GetGenreMatchedSignupInfo                                 */
/*                                                                                  */
/* Description:  Populates push signup information                                  */
/*                                                                                  */
/* Returns: XSTATUS XSTATUS_OK - On success ,                                       */
/*              XSTATUS_ERROR otherwise                                             */
/*                                                                                  */
/* Parameters: _in_out_  XTV_COLLECTION_INFO *push_signup_info : signup information */
/*             _in_ XTV_COLLECTION_EVENT_FILTER *xtv_collection_event_filter :      */
/*                                filter which used to check for genre match        */
/*             _out_ BOOLEAN *add_to_list : whether given signup id can be added to */
/*                                            the collection list                   */
/************************************************************************************/
XSTATUS LPSXPUSH_GetGenreMatchedSignupInfo(_in_out_ XTV_COLLECTION_INFO *push_signup_info,
                                _in_ XTV_COLLECTION_EVENT_FILTER *xtv_collection_event_filter,
                                _out_ BOOLEAN *add_to_list);

/************************************************************************************/
/* Function:    LPSXPUSH_Init                                                       */
/*                                                                                  */
/* Description: Initialize XPUSH                                                    */
/*                                                                                  */
/* Returns:     XSTATUS XSTATUS_OK - On success ,                                   */
/*              XSTATUS_ERROR otherwise                                             */
/*                                                                                  */
/* Parameters:  None                                                                */
/************************************************************************************/
XSTATUS LPSXPUSH_Init(void);

/************************************************************************************/
/* Function:    LPSXPUSH_InitGlobals                                                */
/*                                                                                  */
/* Description: Initialize XPUSH module internal global variables                   */
/*                                                                                  */
/* Returns:     None                                                                */
/*                                                                                  */
/* Parameters:  None                                                                */
/************************************************************************************/
void LPSXPUSH_InitGlobals(void);

#endif /* _LPS_XPUSH_H_ */

