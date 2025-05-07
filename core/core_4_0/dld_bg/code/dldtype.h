/*****************************************************************************
*  Copyright (c) 1996  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    : Download
*  File Name           : dldtype.h
*  Author              : Martin Finn
*  Originated          : dld.h
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   COXD  $$Date:   Oct 10 1996 14:29:52  $
*
******************************************************************************/

#ifndef _DLDTYPE_H
#define _DLDTYPE_H

/* Cantata definitions */
#ifdef CANTATA
#define static
#endif /* #ifdef CANTATA */

/* OS Definitions */
#define OS_MSG_DELAY            (3)               /* Delay between OSQPost's  */
#define NO_OS_TIMEOUT           (0)               /* Wait until get message */

#ifndef DLD_MTH
#define OS_SECONDS              (100)             /* 1s according to OS */
#else
#define OS_SECONDS              (18)              /* 1s according to OS */
#endif /* #ifndef DLD_MTH */

#define DLD_QUEUE_TIMEOUT       (30 * OS_SECONDS) /* Wait 30s for queue */
#define INITIAL_PMT_TIMEOUT     (120)             /* Wait 2h for initial pmt */

/* Invalid S/W, Dld Version Definitions */
#define INVALID_DLD_VERSION     (0xff)
#define INVALID_SW_VERSION      (0x0000)

/* Timing Modifications */
#define CDS_LATENCY             (2)     /* add 2s to broadcaster cds timeout */

/* CheckSignature Status Codes */
#define CHECK_SIGNATURE_VALID           (0)       /* valid signature */
#define CHECK_SIGNATURE_NOT_VALID       (1)       /* invalid signature */
#define CHECK_SIGNATURE_FAILED          (2)       /* function failure */

/* HDIWP Flash Functions Status Codes */
#define HDIWP_FLASH_ERASE_SUCCESS       (2)       /* erase success */
#define HDIWP_FLASH_ERASE_FAILURE       (3)       /* erase failure */
#define HDIWP_FLASH_PROGRAM_SUCCESS     (4)       /* programming success */
#define HDIWP_FLASH_PROGRAM_FAILURE     (5)       /* programming failure */ 

/* DLD_EV_STATUS_OFFSET 0x5800, 16 status codes reserved for events */
#define DLD_STATUS_OFFSET               (0x5810)

/* Status Codes */                              
enum DLD_STATUS_CODES
{
  SUCCESS_STATUS                = DLD_STATUS_OFFSET,    /* 1st normal status */        

  DLD_INITIATED,           
  DLD_ALREADY_ACQUIRED,           
  DLD_PMT_RECEIVED,           
  DLD_PMT_NOT_RECEIVED,           
                                  
  DLD_LISTED,                                                           
  DLD_NOT_LISTED,           
  NEW_CODE_ID,                                              
  DLD_PMT_HEADER_VALID,           
  DLD_PMT_HEADER_NOT_VALID,           

  DLD_ACQUIRED,                      
  DLD_NOT_ACQUIRED,                  
  DLD_REQUIRED,                      
  DLD_NOT_REQUIRED,                  

  CDS_PROCESSED,                     
  CDS_NOT_VALID,                     

  CDS_HEADER_VALID,                  
  CDS_HEADER_NOT_VALID,              
  SW_DESCRIPTOR_VALID,               
  SW_DESCRIPTOR_NOT_VALID,           
  FIAT_SHAMIR_VALID,      
  FIAT_SHAMIR_NOT_VALID,  
  DLD_VERSION_IN_FLASH,              
  CDB_PROGRAMMED,                    
  CDB_PROGRAMMING_FAILURE,           

  DLD_SW_VALID,                      
  DLD_SW_NOT_VALID,                  

  DLD_TIMEDOUT,           
  DLD_TIMER_RUNNING,      
  DLD_TIMER_UNAVAILABLE,  
  DLD_TIMER_STOPPED,      
  DLD_TIMER_NOT_SET,      

  VERIFIER_NOTIFIED,      

  DLD_DIAG_LOCKED,        
  DLD_DIAG_TIMEDOUT,      

  FLASH_HEADER_VALID,     
  FLASH_HEADER_INVALID,   
  FLASH_VALID,            
  FLASH_INVALID,          

  MATCHES_INACTIVE_FLASH, 
  MATCHES_ACTIVE_FLASH,   
  NO_FLASH_MATCH,         
  NO_INACTIVE_FLASH,      

  DBM_TABLE_LOCKED,       
  DBM_TABLE_LOST,         

  CDS_REQUESTED,                     
  CDS_CANCELLED,          

  DLD_SERVICE_ENABLED,               
  DLD_SERVICE_DISABLED,   

  USER_ACCEPTANCE_GRANTED,               
  USER_ACCEPTANCE_NOT_REQUIRED,          
  CDS_FAILURE,                           
  NEW_DLD_PMT,                           
  NEW_START_DLD_EMM,           
  SWITCH_CODE_EMM,             

  USER_ACCEPTANCE_REQUIRED,              
  ACTIVATE_DLD,                          

  TASK_INITIALISED,             

  START_ACQ_DLD_CODE,                    
  RESUME_ACQ_DLD_CODE,                   

  DLD_CODE_ACQUIRED,                     

  NULL_EVENT,                            

  FAILURE_STATUS                                        /* last normal status */
};

#endif /* ifndef _DLDTYPE_H */
