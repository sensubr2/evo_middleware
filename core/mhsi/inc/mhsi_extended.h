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
*  Project Name        :MHSI
*  Task/Module Name    :CC
*  File Name           :mhsi_extended.h
*  Author              :
*  Originated          :17/05/2018
*
*  Description         :Registeration for MHSI updates.
*
******************************************************************************/

#ifndef __INC_MHSI_EXTENDED__
#define __INC_MHSI_EXTENDED__

typedef enum _MHSI_DB_STATUS
{
    MHSI_DB_OPEN,
    MHSI_DB_CLOSE
} MHSI_DB_STATUS;

typedef enum _MHSI_DIR_DB_TYPE
{
    MHSI_DIR_DB_BASIC,
    MHSI_DIR_DB_RMD
} MHSI_DIR_DB_TYPE;

typedef enum _MHSI_DB_SCHEDULE_STATUS
{
    MHSI_DB_SCHEDULE_COMPLETED,
    MHSI_DB_SCHEDULE_FAILED
} MHSI_DB_SCHEDULE_STATUS;

typedef void (*MHSIFileStatusCallback)(char *file_name,
                                       char *path,
                                       MHSI_DB_STATUS db_status,
                                       MHSI_DIR_DB_TYPE db_type);

typedef void (*MHSIDBScheduleStatusCallback)(MHSI_DB_SCHEDULE_STATUS DBScheduleStatus, MHSI_DIR_DB_TYPE db_type);

void MHSIAPIRegisterDBStatusHandler(MHSIFileStatusCallback handler);
void MHSIAPIRegisterDBScheduleStatusHandler(MHSIDBScheduleStatusCallback handler);
void MHSI_NotifyDBStatusUpdate(char *file_name, MHSI_DB_STATUS db_status, MHSI_DIR_DB_TYPE db_type);
void MHSI_NotifyDBScheduleStatusUpdate(MHSI_DB_SCHEDULE_STATUS  DBScheduleStatus,
                                         MHSI_DIR_DB_TYPE         db_type);
void MHSIAPICloseDB(const char *file_name, const char *path, MHSI_DIR_DB_TYPE db_category);
void MHSIAPIDBOpened(const char *file_name, const char *path, MHSI_DIR_DB_TYPE db_category);
void RMD_ProcessOpenAck(char *new_dir_name);
void RMD_ProcessCloseAck(char *file_name);

#endif /* __INC_MHSI_EXTENDED__ */
