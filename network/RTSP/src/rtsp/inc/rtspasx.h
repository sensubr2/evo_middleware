/*****************************************************************************
*  Copyright (c) 1996-2006  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  DBS HD
*  Task/Module Name    : RTSP
*  File Name           :  rtspasx.h
*  Author              :  Abhishek N
*  Originated          :  
*
*  Description         : RTSP asx parser.
*                               
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  
* 
*
******************************************************************************/
#ifndef RTSP_ASX_H
#define RTSP_ASX_H

/* Playlist Entry Structure */
typedef struct
{
  uint8_t url[MAX_NUMBER_OF_SERVERS][MAX_RTSP_URL_LENGTH];   /* URL */
  uint16_t priority[MAX_NUMBER_OF_SERVERS];                  /* Priority of each server */
  bool seek;                                      /* Trick Modes disabled if FALSE */
  uint16_t no_entries;                                 /* No of servers in the list */
}PLST_ENTRY;



uint16_t RtspASXPlaylistFileParser(uint8_t *pl_buf,uint8_t *entry_no, PLST_ENTRY *pl_entry);
#endif /* RTSP_ASX_H */











