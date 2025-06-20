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
*  File Name           :  Client.cpp
*  Author              :  aweitman
*  Originated          :  2005/03/14 12:49:27 GMT
*
******************************************************************************/
#include <string.h>
extern "C" 
{
  #include "debuglog.h"
  #include "dbgtracecwrapper.h"

#ifdef STBS
int _purecall()
{
	return 0;
}
#endif
  
}
#include "client.hpp"

COMPONENT_TYPE(TRACE_CLIENT)

//#define CLI_OFFSET(fieldname)  (((unsigned char*)&clientEntries_[0].##fieldname) - ((unsigned char*)&clientEntries_[0]))
//#define CLI_SIZEOF(fieldname)  (sizeof(clientEntries_[0].##fieldname))
//#define CLI_ADD(prop_name, field_name, t) 
//clientLookupItems_[##prop_name].Init(CLI_OFFSET(##field_name), CLI_SIZEOF(##field_name), t, false, false);
#define CLI_OFFSET(fieldname)  (((unsigned char*)&clientEntries_[0].fieldname) - ((unsigned char*)&clientEntries_[0]))
#define CLI_SIZEOF(fieldname)  (sizeof(clientEntries_[0].fieldname))
#define CLI_ADD(prop_name, field_name, t) \
clientLookupItems_[prop_name].Init(CLI_OFFSET(field_name), CLI_SIZEOF(field_name), t, false, false);


#define CLIENTID_TO_RECID (clientId)  (clientId  & 0xFF)


tClientEntry::tClientEntry()
:isOpen_(false)
{
}

//---------------------------------------------------------------------------
// Class: tClientDBTable
// Method: Init
// Purpose: 
// Arguments:
//---------------------------------------------------------------------------
tClientDBTable* tClientDBTable::Instance()
{
  static tClientDBTable instance;
  if(instance.is_initialised_ == false)
  {
  	instance.Init();
	instance.is_initialised_ = true;
  }
  return &instance;
}//Instance

//---------------------------------------------------------------------------
// Class:     tClientDBTable
// Method:    Init
// Purpose:   Initializes all pointers between static data
// Arguments:
//---------------------------------------------------------------------------
void tClientDBTable::Init()
{
  // Initialize the table
  tTable::Init(clientRecords_, XCLIENT_MAX_CLIENT_NUM, (tCursor *)NULL, 0, (tNvramTable *)NULL);

  // Initialize records
  int i;
  for (i=0; i<XCLIENT_MAX_CLIENT_NUM; i++)
  {
    clientRecords_[i].Init(&clientLookupTable_, &clientEntries_[i], sizeof(tClientEntry));
  }
  
  // Initialize client lookup table
  clientLookupTable_.Init(CLIENT_LOOKUP_TABLE_SIZE, clientLookupItems_);
  
  // Build catalog lookup items  
  CLI_ADD(E_XCLIENT_PROP_ID, uniqueId_, E_LOOKUP_ITEM_TYPE_NUMBER)
  CLI_ADD(E_XCLIENT_PROP_NAME, clientName_, E_LOOKUP_ITEM_TYPE_STRING)
  CLI_ADD(E_XCLIENT_PROP_MAX_PRIORITY, maxPriority_, E_LOOKUP_ITEM_TYPE_NUMBER)
  CLI_ADD(E_XCLIENT_PROP_MIN_PRIORITY, minPriority_, E_LOOKUP_ITEM_TYPE_NUMBER)
  CLI_ADD(E_XCLIENT_PROP_BOOKING_PRIORITY, bookingPriority_, E_LOOKUP_ITEM_TYPE_NUMBER)
  CLI_ADD(E_XCLIENT_PROP_EVENT_MASK_ALL_ITEMS, eventMaskAllEvents_, E_LOOKUP_ITEM_TYPE_NUMBER)
  CLI_ADD(E_XCLIENT_PROP_EVENT_MASK_PRIVATE_ITEMS, eventMaskPrivateItems_, E_LOOKUP_ITEM_TYPE_NUMBER)
  CLI_ADD(E_XCLIENT_PROP_VERSION, version_, E_LOOKUP_ITEM_TYPE_NUMBER)
  CLI_ADD(E_XCLIENT_PROP_APP_DATA_CACHED, appCachedData_, E_LOOKUP_ITEM_TYPE_DATA)
  
  CLI_ADD(E_XCLIENT_PROP_IS_OPEN, isOpen_, E_LOOKUP_ITEM_TYPE_BOOL)
  CLI_ADD(E_XCLIENT_PROP_NOTIFY_FUNC, notifyFunc_, E_LOOKUP_ITEM_TYPE_NUMBER)
  CLI_ADD(E_XCLIENT_PROP_NOTIFY_TYPE, notifyType_, E_LOOKUP_ITEM_TYPE_NUMBER)
  
  // create the default client with all the settings
  CreateClient(XCLIENT_DEFAULT_CLIENT_NAME);
  /*CreateClient(XCLIENT_EPGENG_CLIENT_NAME);
  CreateClient(XCLIENT_XSIGNUP_CLIENT_NAME);*/
}//Init

//---------------------------------------------------------------------------
// Class: tClientDBTable
// Method: AddClient
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
XSTATUS tClientDBTable::AddClient(const char * clientName,  XCLIENT_ID *clientId) 
{
  if (clientId == NULL)
    return XSTATUS_PARAM_ERROR;
  
  XSTATUS stat = FindByName(clientName, clientId);
  if (stat == XSTATUS_OK)
    return stat;
  unsigned short recId;
  stat = this->CreateRecord(&recId);
 PSC_DEBUG_DBG(("tClientDBTable::AddClient : CreateRecord : stat = %d",stat));
  if (stat == XSTATUS_OK)
  {
    stat = InitNewClient(recId, clientName);
PSC_DEBUG_DBG(("tClientDBTable::AddClient : InitNewClient : stat = %d",stat));
    if (stat == XSTATUS_OK)
    {
      *clientId = recId;
      return XSTATUS_OK;
    }
  }
  return XSTATUS_ERROR;
}//AddClient

//---------------------------------------------------------------------------
// Class: tClientDBTable
// Method: OpenClient
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
XSTATUS tClientDBTable::OpenClient(XCLIENT_ID clientId
                                  ,XCLIENT_NOTIFY_TYPE notify_type
                                  ,XCLIENT_notifyFUNC func)
{
  XSTATUS stat;
  tRecord *rec = this->GetRecord((unsigned short)clientId);
  if (rec && rec->InUse())
  {
    bool isOpen = false;
    stat = rec->GetPropBool(E_XCLIENT_PROP_IS_OPEN, &isOpen);
    PSC_TRACE_IF_ERROR(("OpenClient: GetPropBool of E_XCLIENT_PROP_IS_OPEN failed client id %d", clientId), stat)
    if (!isOpen)
    {
      stat = rec->SetPropBool(E_XCLIENT_PROP_IS_OPEN, true);
      PSC_TRACE_IF_ERROR(("OpenClient: SetPropBool of E_XCLIENT_PROP_IS_OPEN failed client id %d", clientId), stat)
    }
    else
      PSC_TRACE_WARNING(("Client %d already opened!", clientId))

    stat = rec->SetPropLong(E_XCLIENT_PROP_NOTIFY_TYPE, notify_type);
    stat = rec->SetPropLong(E_XCLIENT_PROP_NOTIFY_FUNC, (long)func);
  }
  
  return XSTATUS_OK;
}

//---------------------------------------------------------------------------
// Class: tClientDBTable
// Method: CloseClient
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
XSTATUS tClientDBTable::CloseClient(XCLIENT_ID clientId)
{
  XSTATUS stat;
  tRecord *rec = this->GetRecord((unsigned short)clientId);
  if (rec && rec->InUse())
  {
    bool isOpen;
    stat = rec->GetPropBool(E_XCLIENT_PROP_IS_OPEN, &isOpen);
    if (stat == XSTATUS_OK && isOpen)
    { 
      // TBD - close associated resources (e.g. catalog handles)
      return rec->SetPropBool(E_XCLIENT_PROP_IS_OPEN, false);
    }
  }
  return XSTATUS_ERROR;  
}//CloseClient

//---------------------------------------------------------------------------
// Class: tClientDBTable
// Method: IsClientOpen
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
XSTATUS tClientDBTable::IsClientOpen(XCLIENT_ID clientId, bool* pIsOpen)
{
  tRecord *rec = this->GetRecord((unsigned short)clientId);
  if (rec && rec->InUse())
  {
    bool isOpen;
    XSTATUS stat = rec->GetPropBool(E_XCLIENT_PROP_IS_OPEN, &isOpen);
    isOpen ? *pIsOpen = XTRUE : *pIsOpen = XFALSE;
    return stat;
  }
  return XSTATUS_ERROR;  
}//IsClientOpen

//---------------------------------------------------------------------------
// Class: tClientDBTable
// Method: SetPropNumber
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
XSTATUS tClientDBTable::SetPropNumber(XCLIENT_ID clientId, 
                                      XCLIENT_PROP propNum, 
                                      unsigned long val)
{
  tRecord *rec = this->GetRecord((unsigned short)clientId);
  if (rec)
    return rec->SetPropNumber(propNum, val);
  else
    return XSTATUS_ERROR;  
}

//---------------------------------------------------------------------------
// Class: tClientDBTable
// Method: GetPropNumber
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
XSTATUS tClientDBTable::GetPropNumber(XCLIENT_ID clientId, 
                                      XCLIENT_PROP propNum, 
                                      unsigned long *pVal)
{
  tRecord *rec = this->GetRecord((unsigned short)clientId);
  if (rec)
    return rec->GetPropLong(propNum, pVal);
  else
    return XSTATUS_ERROR;
}

//---------------------------------------------------------------------------
// Class: tClientDBTable
// Method: SetPropString
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
XSTATUS tClientDBTable::SetPropString(XCLIENT_ID clientId, 
                                      XCLIENT_PROP  propNum, 
                                      unsigned char *str)
{
  tRecord *rec = this->GetRecord((unsigned short)clientId);
  if (rec)
    return rec->SetPropString(propNum, (char *)str);
  else
    return XSTATUS_ERROR;
}

//---------------------------------------------------------------------------
// Class: tClientDBTable
// Method: GetPropString
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
XSTATUS tClientDBTable::GetPropString(XCLIENT_ID clientId, 
                                      XCLIENT_PROP propNum, 
                                      unsigned char *pStr)
{
  if (pStr == NULL)
    return XSTATUS_PARAM_ERROR;
  tRecord *rec = this->GetRecord((unsigned short)clientId);
  if (rec)
    return rec->GetPropString(propNum, (char *)pStr);
  else
    return XSTATUS_ERROR;
}

//---------------------------------------------------------------------------
// Class: tClientDBTable
// Method: SetPropData
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
XSTATUS tClientDBTable::SetPropData(XCLIENT_ID clientId, 
                                    XCLIENT_PROP propNum, 
                                    const unsigned char *data, 
                                    unsigned short len)
{
  if (data == (const unsigned char *)NULL)
    return XSTATUS_PARAM_ERROR;
  
  tRecord *rec = this->GetRecord((unsigned short)clientId);
  if (rec)
    return rec->SetPropData(propNum, data, &len);
  else
    return XSTATUS_ERROR;
}

//---------------------------------------------------------------------------
// Class: tClientDBTable
// Method: GetPropData
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
XSTATUS tClientDBTable::GetPropData(XCLIENT_ID clientId, 
                                    XCLIENT_PROP propNum, 
                                    unsigned char *data, unsigned short len)
{
  if (data == NULL)
    return XSTATUS_PARAM_ERROR;
  
  tRecord *rec = this->GetRecord((unsigned short)clientId);
  if (rec)
    return rec->GetPropData(propNum, data, &len);
  else
    return XSTATUS_ERROR; 
}

//---------------------------------------------------------------------------
// Class: tClientDBTable
// Method: GetPropertyInfo
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
XSTATUS tClientDBTable::GetPropertyInfo(XCLIENT_PROP propNum, 
                                        unsigned short *numItems, 
                                        XPROP_TYPE *propType)
{
  if (!numItems || !propType)
    return XSTATUS_PARAM_ERROR;
  
  const tPropertyLookupTable *table = this->GetLookupTable();
  const tLookupItem *item = table->Find(propNum);
  if (item)
  {
    *numItems = 1;
    switch (item->PropType())
    {
    case E_LOOKUP_ITEM_TYPE_CHAR:
      *propType = E_XPROP_TYPE_UCHAR;
      break;
    case E_LOOKUP_ITEM_TYPE_SHORT:
      *propType = E_XPROP_TYPE_USHORT;
      break;
    case E_LOOKUP_ITEM_TYPE_LONG:
      *propType = E_XPROP_TYPE_ULONG;
      break;
    case E_LOOKUP_ITEM_TYPE_BOOL:
      *propType = E_XPROP_TYPE_BOOLEAN;
      break;
    case E_LOOKUP_ITEM_TYPE_STRING:
      *propType = E_XPROP_TYPE_STRING;
      *numItems = item->Size();
      break;
    case E_LOOKUP_ITEM_TYPE_DATA:
      *propType = E_XPROP_TYPE_UCHAR;
      *numItems = item->Size();
      break;
    default:
      *propType = E_XPROP_TYPE_UNDEF;
    }
    return XSTATUS_OK;
  }
  return XSTATUS_ERROR;
}

//---------------------------------------------------------------------------
// Class:    tClientDBTable
// Method:   FindByName
// Purpose:  Returns the index in the collection of the client object that
//           is identified by clientName.
//           If no such client exists, then this function will return
//           XSTATUS_BAD_CLIENT
// Arguments: IN  clientName - NULL terminated name of the client
//            OUT - pClientId - id of the client if found
// Returns:  XSTATUS_OK if found
//           XSTATUS_PARAM_ERROR - if parameter error
//           XSTATUS_BAD_CLIENT - if client is not found
//---------------------------------------------------------------------------
XSTATUS tClientDBTable::FindByName(const char* clientName, XCLIENT_ID* pClientId)
{
  if (pClientId == NULL || clientName == (const char*)NULL)
    PSC_TRACE_IF_ERROR_RETURN(("tClientDBTable::FindByName: NULL out param for client %s", clientName ? clientName : ""), XSTATUS_PARAM_ERROR);

  unsigned short i;
  /* search for the client in array */
  for (i = 0; i < tableSize_; i++ ) 
  {
    if (records_[i].InUse()) 
    {
      if (!strncmp(clientName, clientEntries_[i].clientName_, XCLIENT_MAX_NAME_LEN -1 ))
      {
        *pClientId = i;
        return XSTATUS_OK;        
      }
    }
  }
  
  return XSTATUS_BAD_CLIENT;
}


//---------------------------------------------------------------------------
// Class:    tClientDBTable
// Method:   NotifyEvent
// Purpose:  Sends notification to all clients which are registered for this
//           notification
// Arguments: IN event - the event to propagate
//               id - identifier of the event source (e.g. program_id)
//               msgParam - additional data about event
//               clientId - ID of the client which owns the catalog entry 
//                          where event happened
// Returns: XSTATUS_OK - if event is propagated
//          XSTATUS_ERROR - if the event is unknown (unsupported)
//---------------------------------------------------------------------------
XSTATUS tClientDBTable::NotifyEvent(unsigned short event
                                   ,unsigned long id
                                   ,unsigned long msgParam
                                   ,unsigned long clientId)
{
  XSTATUS stat = XSTATUS_OK;
  unsigned long notifyType;

  XCLIENT_EVENT_MASK eventGroup;
  stat = GetEventGroup(event, &eventGroup);
  if (stat != XSTATUS_OK)
    PSC_TRACE_IF_ERROR_RETURN(("Client::NotifyEvent - ERROR: Can not find group for event %d", event), stat);

  // prepare params for client notify function call
  XCLIENT_notifyParams  notifyParams;
  XCLIENT_notifyFUNC	  notifyFunc;

  notifyParams.reason = event;
  notifyParams.identifier = id;
  notifyParams.result.unsigned_val = msgParam;
  

  unsigned long currentMaskAll, currentMaskPrivate;

  for (int i = 0; i < XCLIENT_MAX_CLIENT_NUM;i++) 
  {
    // only proceed if the client entry is in use and is opened
    if( !records_[i].InUse() )
      continue;

    bool isOpen;
    stat = records_[i].GetPropBool(E_XCLIENT_PROP_IS_OPEN, &isOpen);
    if (stat != XSTATUS_OK || !isOpen)
      continue;

    // do we need to check the range of the notify type here as we anyway 
    // do this test when we "open" a client and set the notify type?
    // Note, notify type cannot change from then on.

    // check that the client has set its notify function
    records_[i].GetPropLong(E_XCLIENT_PROP_NOTIFY_FUNC, (unsigned long *)&notifyFunc);
    records_[i].GetPropLong(E_XCLIENT_PROP_NOTIFY_TYPE, &notifyType);

    // if not, then use the default client's notification function and also in the 
    // case where the notify type is not E_XCLIENT_NOTIFY_TYPE_FUNCTION
    if( !notifyFunc && (notifyType == E_XCLIENT_NOTIFY_TYPE_FUNCTION))
    {
      records_[defaultClientId_].GetPropLong(E_XCLIENT_PROP_NOTIFY_FUNC, (unsigned long *)&notifyFunc);
    }
    if( notifyFunc )
    {
      unsigned long currentClientId;
      records_[i].GetPropLong(E_XCLIENT_PROP_EVENT_MASK_ALL_ITEMS, &currentMaskAll);
      records_[i].GetPropLong(E_XCLIENT_PROP_EVENT_MASK_PRIVATE_ITEMS, &currentMaskPrivate);

      records_[i].GetPropLong(E_XCLIENT_PROP_ID, &currentClientId);
      if( (currentMaskAll & eventGroup) || 
        ((currentClientId == clientId) && (currentMaskPrivate & eventGroup)) ) 
      {
        notifyFunc( i, &notifyParams);
      }
    }
  }

  return stat;
}


//---------------------------------------------------------------------------
// Class:   tClientDBTable
// Method:  InitNewClient
// Purpose: Initializes a new client object with the default settings.  This
//           does not take place within a critical section.
// Arguments: Index in the client collection of the new client to initialize
//---------------------------------------------------------------------------
XSTATUS tClientDBTable::InitNewClient(unsigned short index, const char* clientName)
{
PSC_DEBUG_DBG(("tClientDBTable::InitNewClient : index = %d, tableSize_ = %d",index,tableSize_));
  // check if index is within range
  if(index >= tableSize_)
  {
    return XSTATUS_PARAM_ERROR;
  }

  strncpy(clientEntries_[index].clientName_, clientName, XCLIENT_MAX_NAME_LEN -1);
  clientEntries_[index].version_ = 0;
  clientEntries_[index].eventMaskAllEvents_ = 0;
  clientEntries_[index].eventMaskPrivateItems_ = 0;
  
  memset(clientEntries_[index].appCachedData_, 0, XCLIENT_APP_DATA_CACHED_LEN);
  
  if (strcmp(clientName, XCLIENT_DEFAULT_CLIENT_NAME) != 0)
  {
    // set default settings according to the default client
    clientEntries_[index].maxPriority_ = clientEntries_[defaultClientId_].maxPriority_;
    clientEntries_[index].minPriority_ = clientEntries_[defaultClientId_].minPriority_;
    clientEntries_[index].bookingPriority_ = clientEntries_[defaultClientId_].bookingPriority_;
  } else {
    // TBD - what values to put here - does it matter ?
    clientEntries_[index].maxPriority_ = 0xFFFFFFFF;
    clientEntries_[index].minPriority_ = 0x00000000;
    clientEntries_[index].bookingPriority_ = 0x70000000;
  }

  // set notification information
  clientEntries_[index].notifyFunc_ = 0;
  clientEntries_[index].notifyType_ = E_XCLIENT_NOTIFY_TYPE_NONE;
  clientEntries_[index].isOpen_ = false;

  return XSTATUS_OK;
}

//---------------------------------------------------------------------------
// Class:     tClientDBTable
// Method:    GetEventGroup
// Purpose:   Returns the group to which the event belongs
// Arguments: IN event - the event number
//            OUT pEventGroup - group ID to which event belongs
// Returns:   XSTATUS_OK - if params are correct
//---------------------------------------------------------------------------
XSTATUS tClientDBTable::GetEventGroup(unsigned short event
                                     ,unsigned long *pEventGroup)
{
  if( !pEventGroup )
    return XSTATUS_PARAM_ERROR;

  switch(event) 
  {
    case E_XCATALOG_NOTIFY_PROGRAM_DELETED:
      *pEventGroup = F_XCLIENT_MSG_GROUP_CATALOG_DELETE;
      break;

    case E_XCATALOG_NOTIFY_PROGRAM_ADDED:
      *pEventGroup = F_XCLIENT_MSG_GROUP_CATALOG_ADD;
      break;

    case E_XCATALOG_NOTIFY_PROGRAM_UPDATED:
      *pEventGroup = F_XCLIENT_MSG_GROUP_CATALOG_UPDATE;
      break;

    case E_XCATALOG_NOTIFY_PROGRAM_REMINDER:
      *pEventGroup = F_XCLIENT_MSG_GROUP_CATALOG_REMINDER;
      break;

    case E_XCATALOG_NOTIFY_PROGRAM_RECORD_START:
    case E_XCATALOG_NOTIFY_PROGRAM_RECORD_STOP:  
      *pEventGroup = F_XCLIENT_MSG_GROUP_CATALOG_RECORD;
      break;
/*    case E_XCATALOG_NOTIFY_PROGRAM_AUTOTUNE_START:
    case E_XCATALOG_NOTIFY_PROGRAM_AUTOTUNE_STOP:  
      *pEventGroup = F_XCLIENT_MSG_GROUP_CATALOG_AUTOTUNE;
      break;*/
    case E_XPVR_NOTIFY_CREATED_LIVE:
    case E_XPVR_NOTIFY_START_LIVE:
    case E_XPVR_NOTIFY_STOP_LIVE:
    case E_XPVR_NOTIFY_DESTROYED_LIVE:
    case E_XPVR_NOTIFY_ENABLE:
    case E_XPVR_NOTIFY_LIVE_SNATCHED:
    case E_XPVR_NOTIFY_TUNING_STATE_CHANGED:
      *pEventGroup = F_XCLIENT_MSG_GROUP_PVR_TUNE;
      break;

/*    case E_XCONFLICT_NOTIFY_OCCURRED:
      *pEventGroup = F_XCLIENT_MSG_GROUP_CONFLICT_OCCURRED;
      break;

    case E_XCONFLICT_NOTIFY_RESOLVED:
      *pEventGroup = F_XCLIENT_MSG_GROUP_CONFLICT_RESOLVED;
      break;
*/
    default:
      *pEventGroup = F_XCLIENT_MSG_GROUP_NONE;
      break;
  } 

  return XSTATUS_OK;
}

//---------------------------------------------------------------------------
// Class:     tClientDBTable
// Method:    CreateDefaultClient
// Purpose:   Creates default client in the beginning
// Arguments:  
//---------------------------------------------------------------------------
XSTATUS tClientDBTable::CreateClient(const char* name)
{
  unsigned long clientId;
  if (XSTATUS_OK == AddClient(name, &clientId))
  {
    defaultClientId_ = (unsigned short) clientId;
    clientEntries_[defaultClientId_].isOpen_ = true;
    return XSTATUS_OK;
  }

  PSC_TRACE_ERROR(("Failed to create %s client",name));
  return XSTATUS_ERROR;
}//CreateDefaultClient
