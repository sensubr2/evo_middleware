/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 

  ===========================================================================
  VSS file:    $Workfile:   Ca_Psc.h  $    $Revision:   1.0  $
  VSS last change:    $Author:   satisha  $    $Date:   Sep 22 2006 19:26:26  $    $Modtime:   May 15 2006 09:40:42  $
  
\*****************************************************************************/

#ifndef H_CA_PSC
#define H_CA_PSC

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* CA - PSC private descriptor tags */
enum
{
   CAPSC_PROGRAM_TYPE_DESC_TAG = 1
};


typedef enum
{
/* 0 = regular program, 1 = manual record program */
   CAPSC_REGULAR_PROGRAM,
   CAPSC_MANUAL_RECORD_PROGRAM
} E_CAPSC_PROGRAM_TYPE;

typedef struct
{
   NDS_USHORT year;     /* starts from zero */
   NDS_USHORT month;    /* from 0 to 11 */
   NDS_USHORT day;      /* from 0 to 30 */
   NDS_USHORT hours;    /* from 0 to 23 */
   NDS_USHORT minutes;  /* from 0 to 59 */
   NDS_USHORT seconds;  /* from 0 to 59 */
} CAPSC_DATE_TIME;

typedef struct
{
   NDS_USHORT ca_info_length;
   NDS_BYTE *ca_info;
} CAPSC_MONITOR;

typedef struct
{
   NDS_USHORT   info_length;
   NDS_BYTE     *info;
} CAPSC_PROGRAM_INFO;

/* IPPV_SLOT_DESCRIPTOR */
typedef struct {
   unsigned char   descriptor_tag;
   unsigned char   descriptor_length;
	unsigned char   ca_service_id[4];
   unsigned char   cost[4];
   unsigned char   entitlement_type;
   unsigned char   payment_method;
	unsigned char   account_slot_id[2];
   unsigned char   expiration_date[12]; /* see DATETIME Format */
   unsigned char   purchase_date[12];
   unsigned char   cancellation_date[12];
   unsigned char   viewed;
   unsigned char   cancelled;
	unsigned char   reported;
	unsigned char   analog_taping;
	unsigned char   digital_taping;
} CAPSC_IPPV_SLOT_DESCRIPTOR;

/* CARD SLOT UPDATE DESCRIPTOR */
typedef struct {
	unsigned char    descriptor_tag;
	unsigned char    descriptor_length;
	unsigned char    slot_type;
	unsigned char    slot_number[2];
}CAPSC_CARD_SLOT_UPDATE_DESCRIPTOR;

/* IPPV RECORD HANDLE DESCRIPTOR */
typedef struct {
   unsigned char    descriptor_tag;
   unsigned char    descriptor_length;
   unsigned char    slot_number[2];
   unsigned char    ca_service_id[4];
} CAPSC_IPPV_RECORD_HANDLE_DESCRIPTOR;

/* PROGRAM TYPE DESCRIPTOR  - PSC private*/
typedef struct {
   unsigned char    descriptor_tag;
   unsigned char    descriptor_length;
   unsigned char    xconnection[4];
   unsigned char    type; /* 0 = regular program, 1 = manual record program */
} CAPSC_PROGRAM_TYPE_DESCRIPTOR;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
NDS_STATUS CA_PSC_GetSystemTime (CAPSC_DATE_TIME *system_time);
/*!<
  \Description: verifier asks PSC what time is it
  \Parameters: 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
NDS_STATUS CA_PSC_InitSystemTime (CAPSC_DATE_TIME *system_time);
/*!<
  \Description: PSC sends in initilization real time to verifer
  \Parameters: 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
NDS_STATUS CA_PSC_MonitorService (int start, CAPSC_MONITOR *serv_desc);
/*!<
  \Description: in play start (1) stop (0) call with info
  \Parameters: 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
NDS_STATUS CA_PSC_MonitorServiceRequest (int start, 
										 CAPSC_MONITOR *serv_desc, 
										 CAPSC_PROGRAM_INFO *program_info);
/*!<
  \Description: 
  \Parameters: 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
NDS_STATUS CA_PSC_GetServiceStatus (CAPSC_MONITOR *serv_desc,
                                    int *service_data_length,
                                    char *service_data);
/*!<
  \Description: to monitor if event period is over
  \Parameters: 
  \Returns: 
\*===========================================================================*/

#endif
