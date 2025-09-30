/*****************************************************************************
*  Copyright (c) 2010  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         :
*  Task/Module Name     :
*  File Name            :
*  Author               :
*  Originated           :
*
*  Description          :
*
******************************************************************************/
#ifndef _DBO_CMDC_DB_H_
#define _DBO_CMDC_DB_H_

/**
 * define variables
 */
#define DBO_CMDC_QUERY_SIZE             (1024)

/* Delete specific Db entries for a session */
#define DBO_CMDC_DELETE_RECORDS(query_string, table_name, session_handle) \
                sprintf(query_string, "DELETE FROM %s WHERE SessionHandle=%lu;",\
                        table_name, session_handle)

#endif  /* _DBO_CMDC_DB_H_ */

