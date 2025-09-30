/*****************************************************************************
*  Copyright (c) 2020       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Task/Module Name     : Service
*  File Name            : service_statistics.h
*  Author               : Jaison Francis
*  Originated           : 15-Apr-2020
*
*  Description          : Service statistics update.
*
******************************************************************************/

#ifndef _SERVICE_STATISTICS_H_
#define _SERVICE_STATISTICS_H_


/******************************************************************************
*  Function Name : DBS_STAT_StartStatisticsUpdate
******************************************************************************/
/*!

*  \brief         Start the statistics update.
*                 Starts a timer to periodically update the data.
*
*  \param[in]     none.
*
*  \return        Returns status of the request
******************************************************************************/

SYSTEM_STATUS DBS_STAT_StartStatisticsUpdate(void);

/******************************************************************************
*  Function Name : DBS_STAT_StopStatisticsUpdate
******************************************************************************/
/*!

*  \brief         Stop the statistics update.
*                 Stops the periodic timer.
*
*  \param[in]     none.
*
*  \return        Returns status of the request
******************************************************************************/

SYSTEM_STATUS DBS_STAT_StopStatisticsUpdate(void);

/******************************************************************************
*  Function Name : DBS_STAT_UpdateStatisticsData
******************************************************************************/
/*!

*  \brief         Update the statistics data.
*                 Used for context switching from periodic timer.
*
*  \param[in]     none.
*
*  \return        Returns status of the request
******************************************************************************/

SYSTEM_STATUS DBS_STAT_UpdateStatisticsData(void);

#endif /* _SERVICE_STATISTICS_H_ */

