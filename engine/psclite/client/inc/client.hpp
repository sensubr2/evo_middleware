/*****************************************************************************
*  Copyright (c) 2004-2005  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  EPGServices
*  Task/Module Name    :  EPGServices
*  File Name           :  Client.hpp
*  Author              :  aweitman
*  Originated          :  2005/03/14 12:49:46 GMT
*
******************************************************************************/

#ifndef PSC_CLIENT_HPP
#define PSC_CLIENT_HPP

extern "C" {
#include "xtv1_037.h"
}
#include "dbrecord.hpp"
#include "dbtable.hpp"

#define XCLIENT_MAX_CLIENT_NUM 30

enum tClientProperties {
  E_XCLIENT_PROP_IS_OPEN = E_XCLIENT_PROP_LAST + 1,
  E_XCLIENT_PROP_NOTIFY_FUNC,
  E_XCLIENT_PROP_NOTIFY_TYPE,
  E_XCLIENT_PROP_REAL_LAST
};

#define CLIENT_LOOKUP_TABLE_SIZE  E_XCLIENT_PROP_REAL_LAST

#define XCLIENT_EPGENG_CLIENT_NAME "EPGEng"
#define XCLIENT_XSIGNUP_CLIENT_NAME "XSIGNUP"

//-----------------------------------------------------------------------
//Class name: tClient
//Description: Defines a client.
//Base class: 
//---------------------------------------------------------------------
class tClientEntry : public tRecordFields
{
public:
  tClientEntry();

  virtual unsigned short GetNvramEntrySize() {return 0;}
  virtual void LoadNvramEntry(const unsigned char*) {}
  virtual void StoreNvramEntry(unsigned char*) {}
  
  char   clientName_[XCLIENT_MAX_NAME_LEN];
  unsigned long   version_;
  
  bool   isOpen_;

  XCLIENT_notifyFUNC	notifyFunc_;     /* Notify function of client */
  XCLIENT_NOTIFY_TYPE notifyType_;	

  unsigned long  minPriority_;
  unsigned long  maxPriority_;
  unsigned long  bookingPriority_;

  unsigned long  eventMaskAllEvents_;
  unsigned long  eventMaskPrivateItems_;

  // for the moment we are only implementing the application cached data
  unsigned char  appCachedData_[XCLIENT_APP_DATA_CACHED_LEN];


};


//-----------------------------------------------------------------------
//Class name:  tClientDBTable
//Description: Defines the class that holds all the clients
//Base class:  tTable
//---------------------------------------------------------------------
class tClientDBTable : public tTable
{
public:
  static tClientDBTable* Instance();

  void Init();

  // These are from 037 interface
  XSTATUS AddClient(const char *clientName, XCLIENT_ID *clientId);
  XSTATUS OpenClient(XCLIENT_ID clientId, XCLIENT_NOTIFY_TYPE notify_type, XCLIENT_notifyFUNC func);
  XSTATUS CloseClient(XCLIENT_ID clientId);
  XSTATUS IsClientOpen(XCLIENT_ID clientId, bool* pIsOpen);
  XSTATUS SetPropNumber(XCLIENT_ID clientId, XCLIENT_PROP propNum, unsigned long val);
  XSTATUS GetPropNumber(XCLIENT_ID clientId, XCLIENT_PROP propNum, unsigned long *pVal);
  XSTATUS SetPropString(XCLIENT_ID clientId, XCLIENT_PROP  propNum, unsigned char *str);
  XSTATUS GetPropString(XCLIENT_ID clientId, XCLIENT_PROP propNum, unsigned char *pStr);
  XSTATUS SetPropData(XCLIENT_ID clientId, XCLIENT_PROP propNum, const unsigned char *data, unsigned short len);
  XSTATUS GetPropData(XCLIENT_ID clientId, XCLIENT_PROP propNum, unsigned char *data, unsigned short len);
  XSTATUS GetPropertyInfo(XCLIENT_PROP propNum, unsigned short *numItems, XPROP_TYPE *propType);

  XSTATUS FindByName(const char* clientName, XCLIENT_ID* clientId);
  
  XSTATUS NotifyEvent(unsigned short event, unsigned long  id, unsigned long msgParam, XCLIENT_ID clientId);
  
  const tPropertyLookupTable *GetLookupTable() {return &clientLookupTable_;};

protected:
  
  XSTATUS CreateClient(const char* name);
  XSTATUS GetEventGroup(unsigned short event, unsigned long *pEventGroup);

  // This must be only called after creating a new record in the table
  XSTATUS InitNewClient(unsigned short index, const char* clientName);
  
  unsigned short defaultClientId_;

private:
  // records for client table 
  tRecord clientRecords_[XCLIENT_MAX_CLIENT_NUM];
  
  // Lookup table for client records 
  tLookupItem  clientLookupItems_[CLIENT_LOOKUP_TABLE_SIZE];
  tPropertyLookupTable clientLookupTable_;
  
  // memory for client entries
  tClientEntry clientEntries_[XCLIENT_MAX_CLIENT_NUM];

  bool is_initialised_;
};


#endif
