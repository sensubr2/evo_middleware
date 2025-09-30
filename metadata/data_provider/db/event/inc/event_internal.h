/*****************************************************************************
*  Copyright (c) 2010       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : Evolution Metadata (EMD)
*  Task/Module Name     : SERVICE
*  File Name            : service.h
*  Author               : Pravallika Choudhary T & D.G.Patel
*  Originated           : 22-Aug-2013
*
*  Description          : Handles BAT SDT data population

*******************************************************************************/
#ifndef _EVENT_INTERNAL_H_
#define _EVENT_INTERNAL_H_

/* Loading status of Events */
#define CDB_LD_NONE                                         0
#define CDB_LD_INITIAL                                      1
#define CDB_LD_VERSION_UPDATE_IN_PROGRESS                   2
#define CDB_LD_SUBTABLE_COMPLETE                            3
#define CDB_LD_PF_INITIAL                                   4
#define CDB_LD_CAL_NONE                                     5
#define CDB_LD_CAL_INITIAL                                  6
#define CDB_LD_CAL_SCHEDULE_EITSC                           7
#define CDB_LD_CAL_SCHEDULE_EITSC_IN_PROGRESS               8
#define CDB_LD_CAL_EITSC_SCHEDULE_ACQUIRED                  9
#define CDB_LD_CAL_EITSC_SCHEDULE_REQUEST_FAILED            10
#define CDB_LD_CAL_EITSC_SCHEDULE_REQUEST_FAILED_ALL_RETRY  11
#define CDB_LD_CAL_EITSC_SCHEDULE_RESPONSE_FAILED           12
#define CDB_LD_CAL_EITSC_SCHEDULE_RESPONSE_FAILED_ALL_RETRY 13

/******************************************************************************
 *  Function Name : DBE_OpenDBs
 *****************************************************************************/
 /*!
 *  \brief            TODO
 *
 *  \param[in]        TODO
 *
 *  \pre              TODO
 *
 *  \post             TODO
 *
 *****************************************************************************/
SYSTEM_STATUS DBE_OpenDBs(
                        DBC_DB_ACCESS_TYPE  access_type,
                        sqlite3 **          db_handle);

/******************************************************************************
 *  Function Name : DBE_CloseDBs
 *****************************************************************************/
 /*!
 *  \brief            TODO
 *
 *  \param[in]        TODO
 *
 *  \pre              TODO
 *
 *  \post             TODO
 *
 *****************************************************************************/
SYSTEM_STATUS DBE_CloseDBs(sqlite3 ** db_handle);

/******************************************************************************
 *  Function Name : DBE_InitAccess
 *****************************************************************************/
 /*!
 *  \brief            TODO
 *
 *  \param[in]        TODO
 *
 *  \pre              TODO
 *
 *  \post             TODO
 *
 *****************************************************************************/
SYSTEM_STATUS DBE_InitAccess(void);

/******************************************************************************
 *  Function Name : DBE_AcquireDBAccess
 *****************************************************************************/
 /*!
 *  \brief            TODO
 *
 *  \param[in]        TODO
 *
 *  \pre              TODO
 *
 *  \post             TODO
 *
 *****************************************************************************/
SYSTEM_STATUS DBE_AcquireDBAccess(
                    DBC_DB_ACCESS_TYPE  access_type);

/******************************************************************************
 *  Function Name : DBE_ReleaseDBAccess
 *****************************************************************************/
 /*!
 *  \brief            TODO
 *
 *  \param[in]        TODO
 *
 *  \pre              TODO
 *
 *  \post             TODO
 *
 *****************************************************************************/
SYSTEM_STATUS DBE_ReleaseDBAccess(
                    DBC_DB_ACCESS_TYPE  access_type);

#endif /* _EVENT_INTERNAL_H_ */

