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
*  Task/Module Name    :  Event Module                                        *
*  File Name           :  eventdbaccess.h                                    *
*  Author              :  Frank                                               *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Header file  for provide data handles for event DB  *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.00  $$Author:   Frank  $$Date:   May 31 2012 10:45:02  $    *
*                                                                             *
******************************************************************************/
#ifndef _EVENT_DBACCESS_H
#define _EVENT_DBACCESS_H

#define EVENT_DB_EI_MAX_NUMBER_OF_DAYS      (4)

/*! \brief Method for initalization of Engine Event DB access
 *  called only in start up.
 *
 */
void EVENTDBACCESS_Init(void);

/*! \brief Method opens the Event Sqlite Data base
 *  \retval OK On success
 *  \retval NULL On failure.
 */
int EVENTDBACCESS_Open(void);

/*! \brief Method opens the global search Sqlite Data base Handle
 *  \retval OK On success
 *  \retval NULL On failure.
 */
int EVENTDBACCESS_OpenGSA(void);


/*! \brief Method to Close the Event Sqlite Data base
 *  \retval OK On success
 *  \retval NULL On failure.
 */
int EVENTDBACCESS_Close(void);

/*! \brief Method to get the DB handle for Event Sqlite Data base
 *  \param[in] day_index - the day index offset (0, 1, 2, ...)
 *  \retval OK On success
 *  \retval NULL On failure.
 */
sqlite3* EVENTDBACCESS_GetEventDBHandle(USHORT day_index);

/*! \brief Method to get the GSA DB handle for Event Sqlite Data base
 *  \retval Handle
 */
sqlite3* EVENTDBACCESS_GetEventDBHandleGSA(void);

#endif

