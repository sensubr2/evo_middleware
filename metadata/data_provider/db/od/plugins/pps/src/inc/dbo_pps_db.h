/*****************************************************************************
*  Copyright (c) 2015  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         :   PPM
*  Task/Module Name     :   DBO_PPS
*  File Name            :   dbo_pps_db.h
*  Author               :   Dilip K
*  Originated           :   20/1/2015
*
*  Description          :   This file contains defines required for DBO PPS plugin
*
******************************************************************************/
#ifndef _DBO_PPS_DB_H_
#define _DBO_PPS_DB_H_

#define DBO_PPS_QUERY_SIZE             (1024)

/* Delete Db Queries */
#define DBO_PPS_DELETE_ALL_RECORDS(query_string, table_name) \
                       sprintf(query_string, "DELETE FROM %s;", table_name)

#endif  /* _DBO_PPS_DB_H_ */

