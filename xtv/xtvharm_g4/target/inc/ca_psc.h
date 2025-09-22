/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose:

  ===========================================================================
  VSS file:    $Workfile: Ca_Psc.h $    $Revision: 6 $
  VSS last change:    $Author: Isloutsk $    $Date: 12/01/03 6:02p $    $Modtime: 11/27/03 5:08p $

\*****************************************************************************/

#ifndef H_CA_PSC
#define H_CA_PSC
#include "tv_core.h"
#ifndef MW_MAX_PURCHASE_DATA_SIZE//MW_MAX_PURCHASE_DATA_SIZE ???? no one defines it now!!! <ilya>
#define MW_MAX_PURCHASE_DATA_SIZE   (300)
#endif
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
   CAPSC_PROGRAM_TYPE_DESC_TAG = 1,
   CAPSC_RECORD_STATUS_DESC_TAG = 2
};


typedef enum
{
/* 0 = regular program, 1 = manual record program */
   CAPSC_REGULAR_PROGRAM = 0,
   CAPSC_MANUAL_RECORD_PROGRAM = 1
} E_CAPSC_PROGRAM_TYPE;

typedef enum
{
	/* 0 = program not being recorded, 1 = program being recorded. */
	CAPSC_NON_RECORDING_PROGRAM = 0,
	CAPSC_RECORDING_PROGRAM = 1
} E_CAPSC_RECORD_STATUS;

typedef struct _CAPSC_DATE_TIME
{
   NDS_USHORT year;     /* starts from zero */ /* unsigned char year[2];  - starts from zero */ ///??? short should allways be 2 chars!
   NDS_USHORT month;    /* from 0 to 11 */     /* unsigned char month[2]; - from 0 to 11 */
   NDS_USHORT day;      /* from 0 to 30 */     /* unsigned char day[2]; - from 0 to 30 */
   NDS_USHORT hours;    /* from 0 to 23 */     /* unsigned char hours[2]; - from 0 to 23 */
   NDS_USHORT minutes;  /* from 0 to 59 */     /* unsigned char minutes[2]; - from 0 to 59 */
   NDS_USHORT seconds;  /* from 0 to 59 */     /* unsigned char seconds[2]; - from 0 to 59 */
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

/* RECORD STATUS DESCRIPTOR  - PSC private*/
typedef struct {
   unsigned char    descriptor_tag;
   unsigned char    descriptor_length;
   unsigned char    type; /* 0 = program not being recorded, 1 = program being recorded. */
} CAPSC_RECORD_STATUS_DESCRIPTOR;

/* Card Status Descriptor */
typedef struct {
   unsigned char   descriptor_tag;
   unsigned char   descriptor_length;
   unsigned char   card_type;
   unsigned char   card_status ;
} CAPSC_CARD_STATUS_DESCRIPTOR;

/* Viewing Card Config Descriptor */
typedef struct {
   unsigned char   descriptor_tag;
   unsigned char   descriptor_length;
   unsigned char   card_id[4];
   unsigned char   subscriber_id[4];
   unsigned char   paired;
   unsigned char   card_id_check_digit;
   unsigned char   card_authorized;
} CAPSC_VIEWING_CARD_CONFIG_DESCRIPTOR;

/* Extended Config Info Descriptor */
typedef struct {
   unsigned char    descriptor_tag;
   unsigned char    descriptor_length;
   unsigned char    info_byte_1;
} CAPSC_EXTENDED_CONFIG_INFO_DESCRIPTOR;

/**** cperel : for NEW purchase from disk */

/* APP_ID DESCRIPTOR */
typedef struct {
	unsigned char   descriptor_tag;
	unsigned char   descriptor_length;
	unsigned char   application_id[4];
	unsigned char   provider_id[4];
} CAPSC_APP_ID_DESCRIPTOR;

/* DATA_SOURCE DESCRIPTOR */
typedef struct {
	unsigned char   descriptor_tag;
	unsigned char   descriptor_length;
	unsigned char   x_connection[4];
} CAPSC_DATA_SOURCE_DESCRIPTOR;

/* SERVICE DESCRIPTOR */
typedef struct {
	unsigned char   descriptor_tag;
	unsigned char   descriptor_length;
	unsigned char   service_identifier[16];
} CAPSC_SERVICE_IDENTIFIER_DESCRIPTOR;

/* STREAM_REFERENCE DESCRIPTOR */
typedef struct {
	unsigned char   descriptor_tag;
	unsigned char   descriptor_length;
	unsigned char   stream_num[4];
	unsigned char   stream_type[4];
} CAPSC_STREAM_REFERENCE_DESCRIPTOR;

/* FECM_KEY Descriptor */
typedef struct {
	unsigned char   descriptor_tag;
	unsigned char   descriptor_length;
	unsigned char   fecm_id[4];
} CAPSC_FECM_KEY_DESCRIPTOR;

/* PURCHASE_INFO DESCRIPTOR - for making actions !!!*/
typedef struct {
	unsigned char   descriptor_tag;
	unsigned char   descriptor_length;
	unsigned char   action;
	unsigned char   purchase_option_number;
	unsigned char   payment_method;
	unsigned char   purchase_action_info;
	unsigned char	purchase_action_request_tag[4]; ///??? new field
} CAPSC_PURCHASE_INFO_DESCRIPTOR;

/* PURCHASE_ACTION_REQUEST_ID_DESCRIPTOR */
typedef struct {
	unsigned char   descriptor_tag;
	unsigned char   descriptor_length;
	unsigned char   purchase_action_request_tag[4];
} CAPSC_PURCHASE_ACTION_REQUEST_ID_DESCRIPTOR;



/* NUMBER_OF_PURCHASE_OPTIONS DESCRIPTOR v*/
typedef struct
{
    unsigned char descriptor_tag;
    unsigned char descriptor_length;
    unsigned char ca_module_status;
    unsigned char purchase_problem_byte_0;
    unsigned char number_of_options;
} CAPSC_NUMBER_OF_PURCHASE_OPTIONS_DESCRIPTOR;

/* PURCHASE OPTION NUMBER DESCRIPTOR v*/
typedef struct
{
    unsigned char descriptor_tag;
    unsigned char descriptor_length;
    unsigned char purchase_option_number;
} CAPSC_PURCHASE_OPTION_NUMBER_DESCRIPTOR;  /* Billy: typo */

/* PURCHASE_OPTION_DATA DESCRIPTOR v*/
typedef struct
{
    unsigned char descriptor_tag;
    unsigned char descriptor_length;
    unsigned char entitlement_type;
    unsigned char available_payment_methods[2];
    unsigned char expiration_date[12];  /* see DATETIME Format */
    unsigned char ca_service_id[4];
    unsigned char account_slot_id[2];
} CAPSC_PURCHASE_OPTION_DATA_DESCRIPTOR;

/* PURCHASE PROBLEMS DESCRIPTOR v - ??? new NOT as n3t009.h */
typedef struct
{
    unsigned char descriptor_tag;
    unsigned char descriptor_length;
    unsigned char ca_module_status;
    unsigned char ca_status;
    unsigned char number_of_purchase_problem_bytes;

	/* the old way:*/
    unsigned char purchase_problem_byte[20];
	/*
	??? the new: (only if bit 6 in problem_byte_1 is lit ??)
	unsigned char purchase_problem_byte[15];
    unsigned char number_of_limit_ids;
    unsigned char limit_id[4];
	*/
} CAPSC_PURCHASE_PROBLEMS_DESCRIPTOR;



/* >>> == not in EPG <<< == */


/* MAXIMUM_EXTENSION_DATE_DESCRIPTOR */
typedef struct
{
    unsigned char descriptor_tag;
    unsigned char descriptor_length;
    unsigned char maximum_extension_date[12];
} CAPSC_MAXIMUM_EXTENSION_DATE_DESCRIPTOR;

/* FINAL_EXPIRY_DATE_DESCRIPTOR */
typedef struct
{
    unsigned char descriptor_tag;
    unsigned char descriptor_length;
    unsigned char final_expiry_date[12];
} CAPSC_FINAL_EXPIRY_DATE_DESCRIPTOR;

/* ADDITIONAL_ENTITLEMENT_INFO_DESCRIPTOR -
	has bits for: multi part, OPPV and more */
typedef struct
{
    unsigned char descriptor_tag;
    unsigned char descriptor_length;
    unsigned char additional_entitlement_info_data[20]; ///??? some MAX value
} CAPSC_ADDITIONAL_ENTITLEMENT_INFO_DESCRIPTOR;

/* PURCHASE_PACKET_DESCRIPTOR */
typedef struct {
   unsigned char   descriptor_tag;
   unsigned char   descriptor_length;
   unsigned char   purchase_packet_data[MW_MAX_PURCHASE_DATA_SIZE];
} CAPSC_PURCHASE_PACKET_DESCRIPTOR;


/* RENT_OPTION_DATA_DESCRIPTOR */
typedef struct {
	unsigned char   descriptor_tag;
	unsigned char   descriptor_length;
	unsigned char   rent_duration[4];
} CAPSC_RENT_OPTION_DATA_DESCRIPTOR;

/* PROCESSED_PACKET_DESCRIPTOR */
typedef struct
{
    unsigned char descriptor_tag;
    unsigned char descriptor_length;
    unsigned char processed_packet[MW_MAX_PURCHASE_DATA_SIZE];
} CAPSC_PROCESSED_PACKET_DESCRIPTOR;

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
