/*****************************************************************************
*  Copyright (c) 1995 - 2001  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Core Phase 2.5
*  Task/Module Name    :    DSMCC 
*  File Name           :    dsm_pu.h
*  Author              :    Nick Howroyd and Kin Cheung
*
*  Description         :
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  
*
******************************************************************************/

#ifndef	DSM_PU_INCLUDED
#define	DSM_PU_INCLUDED

/******* Defines *********/

#define MAX_OBJECT_KEY_LENGTH               (4)
#define OBJECT_KIND_LENGTH                  (3)

#define DSM_FAILED_TO_ACCESS_DATA           (0x0020)
#define DSM_FAILED_TO_SCHEDULE_ACQUISTION   (0x0021)
#define DSM_INVALID_OBJECT_REF              (0x0022)
#define DSM_OBJECT_NOT_FOUND                (0x0023)
#define DSM_OBJECT_EXHAUSTED                (0x0024)
#define DSM_OBJECT_TYPE_NOT_FOUND           (0x0025)
#define DSM_INSUFFICIENT_MEMORY             (0x0026)
#define DSM_MODULE_NOT_FOUND                (0x0027)
#define DSM_BUFFER_ERROR                    (0x0028)
#define DSM_TRIGGER_NOT_FOUND               (0x0029)

#define FIL_STRING                          ("fil")
#define SRG_STRING                          ("srg")
#define DIR_STRING                          ("dir")
#define STE_STRING                          ("ste")

#define UNHANDLED_OBJECT_KIND               (0)
#define FIL_OBJECT_KIND                     (1)
#define SRG_OBJECT_KIND                     (2)
#define DIR_OBJECT_KIND                     (3)
#define STE_OBJECT_KIND                     (4)

/******* Data structure definitions *********/

typedef struct conn_binder
{
  ULONG trans_id;
  ULONG timeout;
  USHORT assoc_tag;
    
}CONN_BINDER;

typedef struct object_location
{
  UBYTE object_key[MAX_OBJECT_KEY_LENGTH];
  ULONG carousel_id;
  USHORT module_id;
  UBYTE object_key_length;

}OBJECT_LOCATION;

typedef struct iop_ior
{
  CONN_BINDER conn_binder;          
  OBJECT_LOCATION object_location;  

}IOP_IOR;

typedef struct object_data
{
  ULONG object_size;                    /* size of object */
  USHORT data_location;                 /* data start position */
  USHORT data_start_block_num;         /* section where data begins */
  UBYTE object_kind;                    /* kind of object (srg, fil, dir etc)*/

}OBJECT_DATA;


typedef struct module_data
{
  USHORT es_pid;
  UBYTE version;

}MODULE_DATA;

typedef struct dsmcc_object_ref
{
  IOP_IOR	ior;
  OBJECT_DATA obj_data;
  MODULE_DATA mod_data;
  struct dsmcc_object_ref *previous;
  struct dsmcc_object_ref *next;
  OBJ_TAG object_tag;
  MEMORY_TAG object_name_tag;
  BOOLEAN b_awaiting_full_path;
  UBYTE object_name_len;
  UBYTE acq_status;
  UBYTE resolved_path;

}DSMCC_OBJECT_REF;

typedef struct atvef_trigger_data
{
  ULONG version;
  UBYTE payload_len;
}ATVEF_TRIGGER_DATA;

#endif	/*DSM_PU_INCLUDED*/
