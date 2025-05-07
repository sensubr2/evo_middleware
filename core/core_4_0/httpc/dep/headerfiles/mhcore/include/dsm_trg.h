/*****************************************************************************
*  Copyright (c) 2001   : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Core 3
*  Task/Module Name    :    DSMCC
*  File Name           :    dsm_trg.h
*  Author              :    Chris Power
*  Originated          :
*
*  Description         :    Header file for dsm_trg.c
*                            
*                            
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
******************************************************************************/

#ifndef DSM_TRG_INCLUDED
#define DSM_TRG_INCLUDED

/*Defines*/

/**********************************************************
            General
**********************************************************/
#define NDS_TRIG_TABLE_TRIGGER_TYPE_MASK        (0xFE)
#define NDS_TRIG_TABLE_TRIGGER_TYPE_ROTATE      (1)
#define ATVEF                                   (0x00)


/**********************************************************
            NDS Map Loop size definitions
**********************************************************/
#define NDS_TRIG_TABLE_MAP_LOOP_VERSION_LEN     (32)

#define NDS_TRIG_TABLE_ONE_RESERVED_BIT_LEN     (1)
#define NDS_TRIG_TABLE_CONTENT_ID_LEN           (7)
#define NDS_TRIG_TABLE_MAP_LOOP_LEN             (160)

/**********************************************************
            NDS Trigger Loop size definitions
**********************************************************/
#define NDS_TRIG_TABLE_TRIGGER_LOOP_VERSION_LEN     (32)
#define NDS_TRIG_TABLE_TRIGGER_QUALIFIER_LEN        (32)
#define NDS_TRIG_TABLE_TRIGGER_NAME_CHAR_LEN        (8)
#define NDS_TRIG_TABLE_TRIGGER_NPT_VALUE_LEN        (33)
#define NDS_TRIG_TABLE_TRIGGER_PAYLOAD_BYTE_LEN     (8)

/*Typedefs*/

/* Function Prototypes */

#endif

