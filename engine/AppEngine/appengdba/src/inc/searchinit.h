/******************************************************************************
*           Copyright (c) 2012       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Evolution                                           *
*  Task/Module Name    :  GSA                                                 *
*  File Name           :  searchinit.h
*  Author              :  Vamsi U                                             *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Header file  for search component initialization    *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.00  $$Author:   Frank  $$Date:   May 31 2012 10:45:02  $ *
*                                                                             *
******************************************************************************/
#ifndef _SEARCH_INIT_H_
#define _SEARCH_INIT_H_

#define SEARCH_MUTEX_LOCK   SEARCH_LockMutex()
#define SEARCH_MUTEX_UNLOCK SEARCH_UnLockMutex()


/*******************************************************************************
 *                          Public Function Prototypes                         *
 ******************************************************************************/

/*! \brief Method for initalization of Seach Component
 *  Called during the start up
 */

void SEARCH_Initalise(void);

/*
 *  Function to lock Mutex
 */

void SEARCH_LockMutex(void);
/*
 *  Function to Unlock Mutex
 */

void SEARCH_UnLockMutex(void);

#endif /* _SEARCH_INIT_H_ */

