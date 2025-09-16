#ifndef _MIL_XDB_DEBUG_H
#define _MIL_XDB_DEBUG_H
/* PVR Milestones */
/* Version: 0.6   */
#include "mil_xtv_sub_components.h"

#define MS_COMPONENTS_ID	    MS_COMP_XTV  
#define MS_SUB_COMPONENTS_ID	_MIL_G_XDB

typedef enum
{/*Before writing to database*/
 DATABASE_WRITE_LOCKED__DATABASE_d_CLIENT_d_THREAD_ID_d = 1,
 /*Before reading from database*/
 DATABASE_READ_LOCKED__DATABASE_d_CLIENT_d,
/*Writing is finished*/
 DATABASE_WRITE_UNLOCKED__DATABASE_d_CLIENT_d_THREAD_ID_d,
 /*Reading is finished*/
 DATABASE_READ_UNLOCKED__DATABASE_d_CLIENT_d,
 /*Disk is off longer then specified time interval */ 
 WAKEUP_DISK__,
 /*Shutting down, databases are flushed and no longer need power*/
 POWER_SHUTDOWN__,
 /*Create the new database file: begin*/ 
 DATABASE_CREATE_BEGIN__DATABASE_s,
 /*Create of the new database file: finish*/ 
 DATABASE_CREATE_FINISH__DATABASE_s,
/*Update database: begin*/ 
 DATABASE_ROLL_BACK_BEGIN__DATABASE_s_PREV_SCHEMA_d_CUR_SCHEMA_d,
 /*Update database: finish*/ 
 DATABASE_ROLL_BACK_FINISH__DATABASE_s,
/*Update database: begin*/ 
 DATABASE_ROLL_FORWARD_BEGIN__DATABASE_s_PREV_SCHEMA_d_CUR_SCHEMA_d,
 /*Update database: finish*/ 
 DATABASE_ROLL_FORWARD_FINISH__DATABASE_s,
 /*If the record is not in the cache, fetch it*/
 FETCH_RECORD_INTO_CACHE__
} XTV_XDB_MILESTONES;


#endif
