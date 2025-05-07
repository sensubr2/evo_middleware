/*****************************************************************************
*  Copyright (c) 2004  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Core
*  Task/Module Name    :    DVBSI
*  File Name           :    oct_tb.h
*  Author              :    Chris Power
*  Creation Date       :    21/06/04
*
*  Description         :    This file contains the Out Of Band Configuration
*                      :    table (OCT) prototypes.
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.0  $$Author:   abhishekn  $$Date:   Apr 12 2007 15:48:18  $
*
******************************************************************************/
#ifndef __OCT_TB_H__
#define __OCT_TB_H__

#ifdef OCT_USED

typedef struct oct_table
{
    const struct oct_table_class *const class;
    TABLE_TYPE type;
    UBYTE locked;
    UBYTE task_id;
#ifdef USE_OSAL_INTERFACE_API
    OSAL_MUTEX mutex;
#else
    OS_EVENT *semaphore;
#endif
    ACQUISITION_CONTROLLER *acquisition_control;
    SUB_TABLE *sub_table;
}OCT_TABLE;

typedef struct oct_table_class
{
    void (*Initialise)(TABLE *self);
    void (*ScheduleTable)(TABLE *self, XCONNECTION xconnection);
    void (*DescheduleTable)(TABLE *self, XCONNECTION xconnection);
    void (*XconnectionCreated)(TABLE *self, XCONNECTION xconnection);
    void (*XconnectionDestroyed)(TABLE *self, XCONNECTION xconnection);
    void (*NewTransportStream)(TABLE *self, TRANSPORT_REF *transport_reference, XCONNECTION xconnection);
    void (*SubTableComplete)(TABLE *self, SUB_TABLE *sub_table);
    SUB_TABLE * (*GetFirstSubTable)(TABLE *self, XCONNECTION xconnection);
    UBYTE (*GetTableId)(TABLE *self, SUB_TABLE *sub_table);
    USHORT (*GetTimeout)(TABLE *self, SUB_TABLE *sub_table);
    USHORT (*GetPid)(SUB_TABLE *self);
#ifdef NORTH_AMERICAN_CABLE
    SUB_TABLE *(*SearchForSubTable)(TABLE *self, TID_EXTENSIONS *tid_ext, SUB_TABLE *offset, XCONNECTION xconnection);
    void (*SetAcqController)(TABLE *self, ACQUISITION_CONTROLLER *new_acq_ctrl);
    ACQUISITION_CONTROLLER *(*GetAcqController)(TABLE *self);
#endif
    TABLE *(*MatchTableId)(USHORT table_id);
    STATUS (*EnableOct)(TABLE *self, USHORT region_id);
    STATUS (*DisableOct)(TABLE *self, USHORT region_id);
}OCT_TABLE_CLASS;

/* out of band configuration table object instantiation */
extern OCT_TABLE oob_configuration_table;
extern OCT_TABLE_CLASS oct_class;

#endif /* OCT_USED */

#endif


