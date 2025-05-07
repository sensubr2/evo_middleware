/*****************************************************************************
*  Copyright (c) 2003  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Compact Database
*  Task/Module Name    : PCDB
*  File Name           :
*  Author              :  
*  Creation Date       :
*
*  Description         : 
*
******************************************************************************/
#ifndef _PCDB_CONFIG_H_
#define _PCDB_CONFIG_H_

PUBFUNC XSTATUS PCDB_initConfig(void);
PUBFUNC XSTATUS PCDB_ValidateUpdateProperty(
        _in_ XULONG catalogProp,_out_ PCDB_PROP* pcdb_propnum,_in_ XBOOL is_record_entry);

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
extern XULONG PCDB_UPDATE_TIMER_DELAY_IN_MS;
extern XULONG PCDB_MIN_UPDATE_DELAY_IN_MS;
 
extern XUCHAR PCDB_XPUSH_SERIESNAME_DELIM;
extern XUCHAR PCDB_XPUSH_CHAPTER_DELIM;
 
extern XUCHAR PCDB_XPUSH_EPISODE_DELIM;


extern XULONG PCDB_MaxSearchSessions;
//extern XULONG PCDB_MaxUpdateSessions;
//extern XULONG PCDB_MaxRetrieveSessions;

extern XULONG PCDB_MaxSupportedClients;

extern XUCHAR PCDB_DbPath[];
extern XUCHAR  PCDB_VODChannelName[];
extern XUCHAR  PCDB_BTOChannelName[];

extern XULONG  PCDB_NumOfflineCacheSessions;
extern XULONG  PCDB_SearchMaxQueryLen;
extern XBOOL   PCDB_GroupInvalidSignups;
extern XBOOL   PCDB_SignupNameEnabled;


/* tmpfs related config */
extern XUCHAR PCDB_tmpfs_partition_size[];
extern XUCHAR PCDB_tmpfs_partition_name[];

extern XBOOL   PCDB_GroupSingleSeriesEpisode;

/*debug related config*/
//extern XULONG pcdb_DebugLevel;
extern XBOOL bIsQueryPrintEnabled;

extern XCHAR  PCDB_DbName[];
extern XCHAR  PCDB_UpdateDbName[];

extern XULONG  PCDB_VodGroupLevel;
extern XBOOL   PCDB_VodCollectionGroupCollapseEnabled;



#endif /*_PCDB_CONFIG_H_*/
