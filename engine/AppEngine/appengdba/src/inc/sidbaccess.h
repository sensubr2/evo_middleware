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
*  Project Name        :  DataProviderEngine                                  *
*  Task/Module Name    :  SI Service Module                                   *
*  File Name           :  sidbaccess.h                                       *
*  Author              :   Frank                                              *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Providing Facility to access SI Database            *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.00  $$Author:   Frank  $$Date:   May 31 2012 10:45:02  $    *
*                                                                             *
******************************************************************************/
#ifndef _SI_DBACCESS_H
#define _SI_DBACCESS_H

/*! \brief Method for initalization of Engine SI DB access
 *  called only in start up.
 *
 */
void SIDBACCESS_Init(void);

/*! \brief Method opens the SI Sqlite Data base
  *  \retval OK On success
 *  \retval NULL On failure.
 */
int SIDBACCESS_Open(void);

/*! \brief Method to Close the SI Sqlite Data base
  *  \retval OK On success
 *  \retval NULL On failure.
 */
int SIDBACCESS_Close(void);

/*! \brief Method to get the DB handle for SI Sqlite Data base
  *  \retval OK On success
 *  \retval NULL On failure.
 */
sqlite3* SIDBACCESS_GetSIDBHandle(void);

#endif /* _SI_DBACCESS_H */

