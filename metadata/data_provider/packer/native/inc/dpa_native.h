/*****************************************************************************
*  Copyright (c) 2013       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Data Packer
*  Task/Module Name    : DP
*  File Name           : dpa_native.h
*  Author              : Sharda B
*  Originated          : 26-Nov-2013
*
*  Description         :
*
******************************************************************************/
#ifndef _DPA_NATIVE_H_
#define _DPA_NATIVE_H_

/* TODO: Needs to check and remove this file */

/******************************************************************************
###############################################################################
#                             Defines                                         #
###############################################################################
******************************************************************************/
/* Common Defines */
#define HOURS_IN_DAY            (24)

/*This is the DBID to be used for the event that ends later then the maximum number of days supported*/
/*Last day crossover event*/
#define LDCO_EVENT_DBID                     7

/*This is the DBID to be used for the event that starts in one EIT subtable but ends in the day range of other
EIT subtable*/
/*Subtable crossover event*/
#define STCO_EVENT_DBID                     0

/* Schedule Grid Event parameters */
typedef struct _GRID_EVENT_ALL_INFO
{
  ULONG   ansi_start_time;
  ULONG   event_duration;
  USHORT  event_id;
  UBYTE   event_genre;
  UBYTE   event_content;
  UBYTE   event_rating;
  UBYTE   *event_name /* \XRPC SIZENULL */;  /*Max 30 but should add one for null terminator */
  UBYTE   *event_synopsis;
  UBYTE   *event_extended_description;
  CRID_INFO  crid_info;
} GRID_EVENT_ALL_INFO;


#endif /* !_DPA_NATIVE_H_ */

