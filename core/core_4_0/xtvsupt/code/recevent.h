/*****************************************************************************
*  Copyright (c) 2001  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core4
*  Task/Module Name    :  XTV. Record
*  File Name           :  recevent.c
*  Author              :  Lee Edwards
*  Originated          :  15/10/03
*
*  Description         :  Internal XTV events to record task.
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   pramodm  $$Date:   Jun 08 2005 19:05:42  $
*
******************************************************************************/ 

#ifndef RECEVENT_HEADER
#define RECEVENT_HEADER

#define REC_EV_OFFSET                       0xA0000000UL

#define REC_EV_NONE                         (REC_EV_OFFSET + 0x01)


#define REC_EV_SYNC_RETURN                  (REC_EV_OFFSET + 0x02)

typedef struct
{
    STATUS status;
} REC_PL_SYNC_RETURN;


#define REC_EV_PROGRAM_DELETE               (REC_EV_OFFSET + 0x03)

typedef struct rec_pl_program_delete
{
  XLOCATOR_FILE *file;
} REC_PL_PROGRAM_DELETE;


#define REC_EV_OPEN_RECORD                  (REC_EV_OFFSET + 0x04)

typedef struct rec_pl_open_record
{
    XCONNECTION xconnection;
}REC_PL_OPEN_RECORD;


#define REC_EV_START_RECORD                 (REC_EV_OFFSET + 0x05)

typedef struct rec_pl_start_record
{
    XCONNECTION xconnection;
}REC_PL_START_RECORD;


#define REC_EV_STOP_RECORD                  (REC_EV_OFFSET + 0x06)

typedef struct rec_pl_stop_record
{
    XCONNECTION xconnection;
}REC_PL_STOP_RECORD;


#define REC_EV_END_RECORD                   (REC_EV_OFFSET + 0x07)

typedef struct rec_pl_end_record
{
    XCONNECTION xconnection;
}REC_PL_END_RECORD;


#define REC_EV_CLOSE_FILE                   (REC_EV_OFFSET + 0x08)

typedef struct rec_pl_close_file
{
    XCONNECTION xconnection;
}REC_PL_CLOSE_FILE;


#define REC_EV_SAVE_PMT                     (REC_EV_OFFSET + 0x09)

typedef struct rec_pl_save_pmt
{
    XCONNECTION xconnection;
    USHORT data_length;
    UBYTE *data;
}REC_PL_SAVE_PMT;

#endif /* RECEVENT_HEADER */



