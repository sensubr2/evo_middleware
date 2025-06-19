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
*  File Name           :  CatalogDBTable.cpp
*  Author              :  mrochkin
*  Originated          :  2005/03/20 15:02:53 GMT
*
******************************************************************************/
#include <stdio.h>
#include <string.h>
#include <time.h>

extern "C" 
{  
#include "type.h"
#include "xtype.h"
#include "tv_core.h"
#include "apitype.h"
#include "apiinit.h"
#include "apinvram.h"
#include "apiofs.h"
#include "x37_prop.h"  
#include "debuglog.h"
#include "dbgtracecwrapper.h"
}

#include "nvramdb.hpp"
#include "flashdb.hpp"
#include "dbrecord.hpp"
#include "dbindex.hpp"
#include "catalogdbtable.hpp"
#include "catalogutils.hpp"
#include "catalogstates.hpp"

COMPONENT_TYPE(TRACE_DB)

#define CATALOG_XLOCATOR_EVENT_SIZE sizeof(XLOCATOR_EVENT)

#define CATALOG_ENTRY_SIZE (\
    CATALOG_ENTRY_PROGRAM_ID_SIZE         +\
    CATALOG_ENTRY_START_TIME_SIZE         +\
    CATALOG_ENTRY_DURAION_SIZE            +\
    CATALOG_ENTRY_CA_SERV_DATA_SIZE       +\
    CATALOG_ENTRY_RATING_SIZE             +\
    CATALOG_ENTRY_RECURRING_STRATEGY_SIZE +\
    CATALOG_ENTRY_SIGNUP_ENTRY_ID_SIZE    +\
      CATALOG_XLOCATOR_EVENT_SIZE           +\
    CATALOG_ENTRY_EVENT_TITLE_SIZE        +\
    CATALOG_ENTRY_EPISODE_TITLE_SIZE      +\
    CATALOG_ENTRY_EVENT_DESCRIPTION_SIZE  +\
    CATALOG_ENTRY_EVENT_STATUS_SIZE       +\
    CATALOG_ENTRY_EXT_EVENT_STATUS_SIZE   +\
    CATALOG_ENTRY_FAILURE_REASON_SIZE     +\
    CATALOG_ENTRY_BOOKING_TYPE_SIZE       +\
    CATALOG_ENTRY_PRE_ROLL_SIZE           +\
    CATALOG_ENTRY_POST_ROLL_SIZE          +\
    CATALOG_ENTRY_UCRID_SIZE              +\
    CATALOG_ENTRY_PSEUDO_CHANNEL_SIZE     +\
    CATALOG_ENTRY_WIN_PRICE_SIZE          +\
    CATALOG_ENTRY_PRIORITY_SIZE           +\
    CATALOG_ENTRY_CLIENT_ID_SIZE          +\
    CATALOG_ENTRY_PARENTAL_STATUS_SIZE    +\
    CATALOG_ENTRY_FFS_SLOT_SIZE           +\
    CATALOG_ENTRY_PRIVATE_DATA_SIZE        \
)

#ifdef USE_FFS
    #define CATALOG_NVRAM_ENTRY_SIZE (\
    CATALOG_ENTRY_PROGRAM_ID_SIZE         +\
    CATALOG_ENTRY_START_TIME_SIZE         +\
    CATALOG_ENTRY_DURAION_SIZE            +\
    CATALOG_ENTRY_CA_SERV_DATA_SIZE       +\
    CATALOG_ENTRY_RATING_SIZE             +\
    CATALOG_ENTRY_RECURRING_STRATEGY_SIZE +\
    CATALOG_ENTRY_SIGNUP_ENTRY_ID_SIZE    +\
      CATALOG_XLOCATOR_EVENT_SIZE           +\
    CATALOG_ENTRY_EVENT_TITLE_SIZE        +\
    CATALOG_ENTRY_EVENT_STATUS_SIZE       +\
    CATALOG_ENTRY_EXT_EVENT_STATUS_SIZE   +\
    CATALOG_ENTRY_FAILURE_REASON_SIZE     +\
    CATALOG_ENTRY_BOOKING_TYPE_SIZE       +\
    CATALOG_ENTRY_PRE_ROLL_SIZE           +\
    CATALOG_ENTRY_POST_ROLL_SIZE          +\
    CATALOG_ENTRY_UCRID_SIZE              +\
    CATALOG_ENTRY_PSEUDO_CHANNEL_SIZE     +\
    CATALOG_ENTRY_PRIORITY_SIZE           +\
    CATALOG_ENTRY_CLIENT_ID_SIZE          +\
    CATALOG_ENTRY_PARENTAL_STATUS_SIZE    +\
    CATALOG_ENTRY_WIN_PRICE_SIZE          +\
    CATALOG_ENTRY_FFS_SLOT_SIZE           +\
    CATALOG_ENTRY_PRIVATE_DATA_SIZE       \
    )
    #define CATALOG_FLASH_ENTRY_SIZE (\
    CATALOG_ENTRY_EPISODE_TITLE_SIZE      +\
    CATALOG_ENTRY_EVENT_DESCRIPTION_SIZE  +\
    CATALOG_ENTRY_CHANNEL_NAME_SIZE       \
    )
#else
    #define CATALOG_NVRAM_ENTRY_SIZE (\
    CATALOG_ENTRY_PROGRAM_ID_SIZE         +\
    CATALOG_ENTRY_START_TIME_SIZE         +\
    CATALOG_ENTRY_DURAION_SIZE            +\
    CATALOG_ENTRY_CA_SERV_DATA_SIZE       +\
    CATALOG_ENTRY_RATING_SIZE             +\
    CATALOG_ENTRY_RECURRING_STRATEGY_SIZE +\
    CATALOG_ENTRY_SIGNUP_ENTRY_ID_SIZE    +\
      CATALOG_XLOCATOR_EVENT_SIZE           +\
    CATALOG_ENTRY_EVENT_TITLE_SIZE        +\
    CATALOG_ENTRY_EVENT_STATUS_SIZE       +\
    CATALOG_ENTRY_EXT_EVENT_STATUS_SIZE   +\
    CATALOG_ENTRY_FAILURE_REASON_SIZE     +\
    CATALOG_ENTRY_BOOKING_TYPE_SIZE       +\
    CATALOG_ENTRY_PRE_ROLL_SIZE           +\
    CATALOG_ENTRY_POST_ROLL_SIZE          +\
    CATALOG_ENTRY_UCRID_SIZE              +\
    CATALOG_ENTRY_PSEUDO_CHANNEL_SIZE     +\
    CATALOG_ENTRY_PRIORITY_SIZE           +\
    CATALOG_ENTRY_CLIENT_ID_SIZE          +\
    CATALOG_ENTRY_PARENTAL_STATUS_SIZE    +\
    CATALOG_ENTRY_WIN_PRICE_SIZE          +\
    CATALOG_ENTRY_FFS_SLOT_SIZE           +\
    CATALOG_ENTRY_PRIVATE_DATA_SIZE         \
    )

/* removed in above 
     + \
CATALOG_ENTRY_EPISODE_TITLE_SIZE      +\
CATALOG_ENTRY_EVENT_DESCRIPTION_SIZE  +\
CATALOG_ENTRY_CHANNEL_NAME_SIZE       \
*/
#endif

#define MANUAL_RECORD_BIT_OFFSET 0
#define CA_VIEW_BITS_OFFSET 1
#define HISTORY_BIT_OFFSET 3
#define SCHEDULE_CHANGED_BIT_OFFSET 4
#define DUMMY_BIT_OFFSET 5
#define PPV_BIT_OFFSET 6
#define XPLANNER_FLAGS_SCHEDULER_PURCHASES_OFFSET 7
#define XPLANNER_FLAGS_SCHEDULE_HISTORY_OFFSET 8
#define CA_ENTITLED_OFFSET 9
#define ADULT_OFFSET 10

#define DOUBLE_BIT_VALUE(value, bits) ((value>>bits)&0x03)
#define SET_BIT_VALUE(val,bits)  (( ((unsigned char)val) << bits ) & ( 1 << bits ))
#define SET_DOUBLE_BIT_VALUE(value, bits) ((value << bits) & (0x03 << bits))

#define CAT_OFFSET(fieldname)  (((unsigned char*)&catalogEntries_[0].fieldname) - ((unsigned char*)&catalogEntries_[0]))
#define CAT_SIZEOF(fieldname)  (sizeof(catalogEntries_[0].fieldname))
#define CAT_ADD(prop_name, field_name, lookupItemType, changes_affected, is_persistent, ffs_field) \
  catalogLookupItems_[prop_name].Init(CAT_OFFSET(field_name), CAT_SIZEOF(field_name), lookupItemType, changes_affected, is_persistent,ffs_field);


int SorterNone(tRecord *rec1, tRecord *rec2)
{
  UNUSED_ARG(rec1);
  UNUSED_ARG(rec2);
  return 0;
}

int SorterByStartTime(tRecord *rec1, tRecord *rec2)
{
  unsigned long time1, time2;
  rec1->GetPropLong(E_XCATALOG_PROP_START_TIME, &time1);
  rec2->GetPropLong(E_XCATALOG_PROP_START_TIME, &time2);
  
  unsigned long pseudoChannel1, pseudoChannel2; 
  rec1->GetPropLong(E_XCATALOG_PROP_LOGICAL_CHANNEL, &pseudoChannel1);
  rec2->GetPropLong(E_XCATALOG_PROP_LOGICAL_CHANNEL, &pseudoChannel2);

  if (time1 > time2) 
    return 1;
  else if (time1 == time2) 
  {
    if (pseudoChannel1 > pseudoChannel2)
      return 1;
    else if (pseudoChannel1 == pseudoChannel2)
      return 0;
    else
      return -1;
  }
  else 
    return -1;
}

int SortedAlphabetically(tRecord *rec1, tRecord *rec2)
{
  char eventName1[MW_MAX_EVENT_NAME];
  char eventName2[MW_MAX_EVENT_NAME];

  rec1->GetPropString(E_XCATALOG_PROP_EVENT_NAME, eventName1);
  rec2->GetPropString(E_XCATALOG_PROP_EVENT_NAME, eventName2);

  return strncmp(eventName1, eventName2, MW_MAX_EVENT_NAME);
}

int SorterExtendedStartTime(tRecord *rec1, tRecord *rec2)
{
  unsigned long value1 = 0;
  unsigned long value2 = 0;
  unsigned long time1, time2;
  
  rec1->GetPropLong(E_XCATALOG_PROP_START_TIME, &time1);
  rec2->GetPropLong(E_XCATALOG_PROP_START_TIME, &time2);

#ifdef RECORD_EXTENSIONS
  rec1->GetPropLong(E_XCATALOG_PROP_START_TIME_EXTENSION, &value1); 
  rec2->GetPropLong(E_XCATALOG_PROP_START_TIME_EXTENSION, &value2); 
#endif

  if (time1+ MILLI2SECONDS(value1) > time2+MILLI2SECONDS(value2)) return 1;
  else if (time1+ MILLI2SECONDS(value1) == time2+MILLI2SECONDS(value2)) return 0;
  else return -1;
}

int SorterTitleAZ(tRecord *rec1, tRecord *rec2)
{
  int result = SortedAlphabetically(rec1,rec2);

  if (result == 0)
    return SorterByStartTime(rec1, rec2);
  
  return result;
}

int SorterTitleAZGroup(tRecord *rec1, tRecord *rec2)
{
  UNUSED_ARG(rec1);
  UNUSED_ARG(rec2);

  return 0;
}

int SorterTitleZA(tRecord *rec1, tRecord *rec2)
{
  int result = -(SortedAlphabetically(rec1,rec2));

  if (result == 0)
    return SorterByStartTime(rec1, rec2);
  
  return result;
}

int SorterTitleZAGroup(tRecord *rec1, tRecord *rec2)
{
  UNUSED_ARG(rec1);
  UNUSED_ARG(rec2);

  return 0;
}


int SortedDayNew(tRecord *rec1, tRecord *rec2)
{
  int result;

  unsigned long time1, time2;
  rec1->GetPropLong(E_XCATALOG_PROP_START_TIME, &time1);
  rec2->GetPropLong(E_XCATALOG_PROP_START_TIME, &time2);

  if (time1 > time2) 
    result = -1;
  else if (time1 == time2) 
    result =0;
  else 
    result = 1;

  if (result == 0)
    result =  SortedAlphabetically(rec1,rec2);

  if (result == 0)
  {
    unsigned long value1 = 0;
    unsigned long value2 = 0;

    rec1->GetPropLong(E_XCATALOG_PROP_LOGICAL_CHANNEL, &value1); 
    rec2->GetPropLong(E_XCATALOG_PROP_LOGICAL_CHANNEL, &value2); 

    if (value1 > value2) result = 1;
    else if (value1 == value2) result = 0;
    else result =  -1;
  }

  return result;
}

int SortedDayOld(tRecord *rec1, tRecord *rec2)
{
  int result;
  unsigned long time1, time2;
  rec1->GetPropLong(E_XCATALOG_PROP_START_TIME, &time1);
  rec2->GetPropLong(E_XCATALOG_PROP_START_TIME, &time2);

  if (time1 > time2) 
    result = 1;
  else if (time1 == time2) 
    result =0;
  else 
    result = -1;

  if (result == 0)
    result =  SortedAlphabetically(rec1,rec2);

  if (result == 0)
  {
  //  result = SorterChannelHigh(rec1, rec2);
    unsigned long value1 = 0;
    unsigned long value2 = 0;

    rec1->GetPropLong(E_XCATALOG_PROP_LOGICAL_CHANNEL, &value1); 
    rec2->GetPropLong(E_XCATALOG_PROP_LOGICAL_CHANNEL, &value2); 

    if (value1 > value2) result = 1;
    else if (value1 == value2) result = 0;
    else result =  -1;
  }

  return result;
}

int SortedDayNewGroup(tRecord *rec1, tRecord *rec2)
{
  UNUSED_ARG(rec1);
  UNUSED_ARG(rec2);

  return 0;
}

int SortedDayOldGroup(tRecord *rec1, tRecord *rec2)
{
  UNUSED_ARG(rec1);
  UNUSED_ARG(rec2);

  return 0;
}

int SorterChannelHigh(tRecord *rec1, tRecord *rec2)
{
  int result = 0;
  unsigned long value1 = 0;
  unsigned long value2 = 0;

  rec1->GetPropLong(E_XCATALOG_PROP_LOGICAL_CHANNEL, &value1); 
  rec2->GetPropLong(E_XCATALOG_PROP_LOGICAL_CHANNEL, &value2); 

  if (value1 > value2) result = -1;
  else if (value1 == value2) result = 0;
  else result =  1;

  if (result == 0)
    result = SortedAlphabetically(rec1,rec2);

  return result;
}

int SorterChannelHighGroup(tRecord *rec1, tRecord *rec2)
{
  UNUSED_ARG(rec1)
  UNUSED_ARG(rec2)
  return 0;
}

int SorterChannelLow(tRecord *rec1, tRecord *rec2)
{
  int result = 0;
  unsigned long value1 = 0;
  unsigned long value2 = 0;

  rec1->GetPropLong(E_XCATALOG_PROP_LOGICAL_CHANNEL, &value1); 
  rec2->GetPropLong(E_XCATALOG_PROP_LOGICAL_CHANNEL, &value2); 

  if (value1 > value2) result = 1;
  else if (value1 == value2) result = 0;
  else result = -1;

  if (result == 0)
    result = SortedAlphabetically(rec1,rec2);
  
  return result;
}

int SorterChannelLowGroup(tRecord *rec1, tRecord *rec2)
{
  UNUSED_ARG(rec1);
  UNUSED_ARG(rec2);
  
  return 0;
}

int SorterPriceHigh(tRecord *rec1, tRecord *rec2)
{
  int result = 0;
  unsigned long value1 = 0;
  unsigned long value2 = 0;

  rec1->GetPropLong(E_XCATALOG_PROP_WIN_PRICE, &value1); 
  rec2->GetPropLong(E_XCATALOG_PROP_WIN_PRICE, &value2); 

  if (value1 > value2) result = -1;
  else if (value1 == value2) result = 0;
  else result = 1;

  if (result == 0)
    result = SortedAlphabetically(rec1,rec2);
  
  return result;
}

int SorterPriceHighGroup(tRecord *rec1, tRecord *rec2)
{
  UNUSED_ARG(rec1);
  UNUSED_ARG(rec2);

  return 0;
}

int SorterPriceLow(tRecord *rec1, tRecord *rec2)
{
  int result = 0;
  unsigned long value1 = 0;
  unsigned long value2 = 0;

  rec1->GetPropLong(E_XCATALOG_PROP_WIN_PRICE, &value1); 
  rec2->GetPropLong(E_XCATALOG_PROP_WIN_PRICE, &value2); 

  if (value1 > value2) result = -1;
  else if (value1 == value2) result = 0;
  else result = 1;

  if (result == 0)
    result = SortedAlphabetically(rec1,rec2);
  
  return result;
}

int SorterPriceLowGroup(tRecord *rec1, tRecord *rec2)
{
  UNUSED_ARG(rec1);
  UNUSED_ARG(rec2);

  return 0;
}

int SorterByTimerTime(tRecord *rec1, tRecord *rec2)
{
  unsigned long time1, time2;
  time1 = tCatalogUtils::GetNotificationTime(rec1);
  time2 = tCatalogUtils::GetNotificationTime(rec2);
  if (time1 > time2) return 1;
  else if (time1 == time2) return 0;
  else return -1;
}

int SorterByDuration(tRecord *rec1, tRecord *rec2)
{
  unsigned long dur1, dur2;
  rec1->GetPropLong(E_XCATALOG_PROP_DURATION, &dur1);
  rec2->GetPropLong(E_XCATALOG_PROP_DURATION, &dur2);
  if (dur1 > dur2) return 1;
  else if (dur1 == dur2) return 0;
  else return -1;
}

int SorterByLastDigit(tRecord *rec1, tRecord *rec2)
{
  unsigned long time1, time2;
  rec1->GetPropLong(E_XCATALOG_PROP_START_TIME, &time1);
  rec2->GetPropLong(E_XCATALOG_PROP_START_TIME, &time2);
  time1 %= 10;
  time2 %= 10;
  if (time1 > time2) return 1;
  else if (time1 == time2) return 0;
  else return -1;
}

int SorterBySemsHandle(tRecord *rec1, tRecord *rec2)
{
  unsigned long value1 = 0;
  unsigned long value2 = 0;

  rec1->GetPropLong(E_XCATALOG_PROP_SEMS_HANDLE, &value1); 
  rec2->GetPropLong(E_XCATALOG_PROP_SEMS_HANDLE, &value2); 

  if (value1 < value2) return -1;
  else if (value1 == value2) return 0;
  else return 1;
}


// returns 1 if rec1 > rec2, -1 if rec2 > rec1
int SorterTunerPriorityHigh(tRecord *rec1, tRecord *rec2)
{
  unsigned long prior1, prior2;
  XPROGRAM_ID prog_id1, prog_id2;
  unsigned long chan1, chan2;
  unsigned long start_time1, start_time2;
  unsigned long book_type1, book_type2;
  bool is_ippv1, is_ippv2;

  rec1->GetPropLong(E_XCATALOG_PROP_PRIORITY, &prior1);
  rec2->GetPropLong(E_XCATALOG_PROP_PRIORITY, &prior2);
  
  if (prior1 < prior2) return 1;
  if (prior1 > prior2) return -1;
  
  // get E_XCATALOG_PROP_EXPLICIT (same for both, otherwise had had different priorities)
  // just in case have same priorities but only one is explicit:
  rec1->GetPropLong(E_XCATALOG_PROP_BOOKING_TYPE, &book_type1);
  rec2->GetPropLong(E_XCATALOG_PROP_BOOKING_TYPE, &book_type2);
  
  if((book_type1==F_XBOOKING_TYPE_EXPLICIT && book_type2!=F_XBOOKING_TYPE_EXPLICIT) 
    || (book_type2==F_XBOOKING_TYPE_EXPLICIT && book_type1!=F_XBOOKING_TYPE_EXPLICIT))
      PSC_TRACE_RETURN_ERROR(("SorterTunerPriorityHigh: Explicit item has lower priority than implicit"),1);
 
  //compare by secondary priority
  switch(book_type1){
  case F_XBOOKING_TYPE_EXPLICIT:

    // if only one is PPV it is higher
    rec1->GetPropBool(E_XCATALOG_PROP_IPPV, &is_ippv1);
    rec2->GetPropBool(E_XCATALOG_PROP_IPPV, &is_ippv2);
    if(is_ippv1 && !is_ippv2)
      return 1;
    if(is_ippv2 && !is_ippv1)
      return -1;

    // compare program id's - last booked(greater prog_id) is higher
    rec1->GetPropLong(E_XCATALOG_PROP_PROGRAM_ID, &prog_id1);
    rec2->GetPropLong(E_XCATALOG_PROP_PROGRAM_ID, &prog_id2);
    if(prog_id1 > prog_id2) 
      return 1 ;
    else
      return -1;

  case F_XBOOKING_TYPE_RECURRING:
  case F_XBOOKING_TYPE_PULL:
  case F_XBOOKING_TYPE_SERIES:
  case F_XBOOKING_TYPE_FIND:
    // smaller start_time
  rec1->GetPropLong(E_XCATALOG_PROP_START_TIME, &start_time1);
  rec2->GetPropLong(E_XCATALOG_PROP_START_TIME, &start_time2);
  if(start_time1 < start_time2) return 1 ;
  if(start_time1 > start_time2) return -1;
  
    // lower channel number
    rec1->GetPropLong(E_XCATALOG_PROP_LOGICAL_CHANNEL, &chan1);
    rec2->GetPropLong(E_XCATALOG_PROP_LOGICAL_CHANNEL, &chan2);
    if(chan1 < chan2) 
      return 1;
    else 
      return -1;
    
  default:
    // compare program id's - last booked(greater prog_id) is higher
    rec1->GetPropLong(E_XCATALOG_PROP_PROGRAM_ID, &prog_id1);
    rec2->GetPropLong(E_XCATALOG_PROP_PROGRAM_ID, &prog_id2);
    if(prog_id1 > prog_id2) 
      return 1 ;
    else
      return -1;
  }
}

int SorterTunerPriority(tRecord *rec1, tRecord *rec2)
{
  // the result is multiplied by -1 because the sort should be done in descending order
  return -(SorterTunerPriorityHigh(rec1, rec2));
}

/////////////////////////////////////////////////////////////////////////////////

//---------------------------------------------------------------------------
// Method: Filter5
// Purpose: This filter filter out any record with duraton more then 5 sec
// Arguments:
//---------------------------------------------------------------------------
bool Filter5 (tRecord *rec, unsigned long data) 
{
  UNUSED_ARG(data)

  unsigned long val;
  rec->GetPropLong(E_XCATALOG_PROP_DURATION, &val);
  return (val >= 5);
}

//---------------------------------------------------------------------------
// Method: FilterNone
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
bool FilterNone(tRecord *rec, unsigned long data)
{
  UNUSED_ARG(data)
  UNUSED_ARG(rec)

  return true;
}

//---------------------------------------------------------------------------
// Method: FilterClient
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
bool FilterClient(tRecord *rec, unsigned long data)
{
  UNUSED_ARG(data)

  unsigned long clientId = XCLIENT_ILLEGAL_ID;

  rec->GetPropLong(E_XCATALOG_PROP_BOOKING_CLIENT_ID, &clientId);

  return (clientId == data);
}//FilterClient

//---------------------------------------------------------------------------
// Method: FilterViewed
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
bool FilterViewed(tRecord* rec, unsigned long data)
{
  UNUSED_ARG(data)

  bool viewed = false;

  rec->GetPropBool(E_XCATALOG_PROP_CA_VIEWED, &viewed);

  return viewed;
}//FilterViewed

bool FilterHistory(tRecord *rec, unsigned long data)
{
  UNUSED_ARG(data)

  bool planner_history = false;
  rec->GetPropBool(E_XCATALOG_PROP_PLANNER_HISTORY, &planner_history);

  return (tCatalogUtils::HistoryItem(rec) 
    //& planner_history
         );
}

bool FilterIPPV(tRecord* rec, unsigned long data)
{
  UNUSED_ARG(data)

  bool planner_ppv = false;
  rec->GetPropBool(E_XCATALOG_PROP_PLANNER_PURCHASES, &planner_ppv);

  return (tCatalogUtils::IPPVItem(rec) 
    & planner_ppv
         );
}

bool FilterToDo(tRecord* rec, unsigned long data)
{
  UNUSED_ARG(data)

  return tCatalogUtils::ToDoItem(rec);
}

bool FilterManualRecord(tRecord* rec, unsigned long data)
{
  UNUSED_ARG(data)

  bool manual = false;

  rec->GetPropBool(E_XCATALOG_PROP_MANUAL_RECORD, &manual);

  return manual;
}

bool FilterTimerNeeded(tRecord *rec, unsigned long data)
{
  UNUSED_ARG(data)

  return tCatalogUtils::TimeoutNeeded(rec);
}

bool FilterNonExplicit(tRecord* rec, unsigned long data)
{
  UNUSED_ARG(data)

  return tCatalogUtils::NonExplicitItem(rec);
}

bool FilterToDoNonPPV(tRecord* rec, unsigned long data)
{
  UNUSED_ARG(data)

  return (tCatalogUtils::ToDoItem(rec) && !tCatalogUtils::IPPVItem(rec));
}

bool FilterTemporaryItem(tRecord* rec, unsigned long data)
{
  UNUSED_ARG(data)
      
  if (rec->Status() == E_RECORD_STATUS_TEMPORARY)
    return true;

  return false;
}

bool FilterBooked(tRecord* rec, unsigned long data)
{
  UNUSED_ARG(data)

  XBOOKING_STRATEGY strategy = tCatalogUtils::BookingStrategy(rec);
  
  //if it in booking state and still not history
  if (((strategy == F_XBOOKING_STRATEGY_AUTOTUNE) || (strategy == F_XBOOKING_STRATEGY_REMIND)) && !tCatalogUtils::HistoryItem(rec))
    return true;
  else
    return false;
}

bool FilterRemind(tRecord* rec, unsigned long data)
{
  UNUSED_ARG(data)
  bool is_event_expired = false;

  XBOOKING_STRATEGY strategy = tCatalogUtils::BookingStrategy(rec);
  
  if((strategy == F_XBOOKING_STRATEGY_REMIND))
  {
     is_event_expired = tCatalogUtils::EventExpired(rec);
     if(is_event_expired == true)
     {
     	return false;
     }
     else
     {
     	return true;
     }
       
  }
  else
  {
  	return false;
  }
    
}

bool FilterScheduleEvent(tRecord* rec, unsigned long data)
{
  return !FilterManualRecord(rec, data);
}

bool FilterSoftwareDownload(tRecord* rec, unsigned long data)
{
  UNUSED_ARG(data)

  XBOOKING_STRATEGY strategy = tCatalogUtils::BookingStrategy(rec);
  
  return (strategy == F_XBOOKING_STRATEGY_SOFTWARE_DOWNLOAD) ? true : false;
}

bool FilterNotCanceled(tRecord* rec, unsigned long data)
{
  UNUSED_ARG(data)

  return !(tCatalogUtils::CanceledItem(rec));
}

bool FilterAutotune(tRecord* rec, unsigned long data)
{
  UNUSED_ARG(data)

  XBOOKING_STRATEGY strategy = tCatalogUtils::BookingStrategy(rec);
  
  return (strategy == F_XBOOKING_STRATEGY_AUTOTUNE) ? true : false;
}

bool FilterHidden(tRecord* rec, unsigned long data)
{
  UNUSED_ARG(rec)
  UNUSED_ARG(data)
  return true;//we don't implement this property. (all items)
}

bool FilterTunerConflict(tRecord* rec, unsigned long data)
{
  UNUSED_ARG(rec)
  UNUSED_ARG(data)
  return true;//we don't implement this property. (all items)
}

bool FilterTunerConflictUnexpectedAtReminderPeriod(tRecord* rec, unsigned long data)
{
  unsigned long confStartTime,
    confEndTime,
    recStartTime, 
    recEndTime,
    duration;
    unsigned long preroll = 0;
    unsigned long postroll = 0;
  
  XPROGRAM_ID recProgId, confProgId = data;
  tInternalCatalogStates::tValue rec_status = tInternalCatalogStates::INVALID_STATE;

  bool isTemp = false;
  rec->GetPropBool(E_XCATALOG_PROP_TEMP, &isTemp);
  if(isTemp)
    return false;

  // check state of the rec
  rec->GetPropLong(E_XCATALOG_PROP_EVENT_STATUS, (unsigned long*)&rec_status);
    
  switch(rec_status) {
    case tInternalCatalogStates::AUTOTUNE_REMINDED:
    case tInternalCatalogStates::REMIND_REMINDED:
        break;
    default:
        return false;
  }

  rec->GetPropLong(E_XCATALOG_PROP_PROGRAM_ID, &recProgId);
  if(confProgId==recProgId)
    return false;
  
  tRecord* confRec = tCatalogDBTable::Instance()->GetRecord((unsigned short)confProgId);

  isTemp = false;
  confRec->GetPropBool(E_XCATALOG_PROP_TEMP, &isTemp);
  if(isTemp)
    return false;
  
  // get start_time, pre_roll/post_roll and duration of conflict initiated prog_id
  confRec->GetPropLong(E_XCATALOG_PROP_START_TIME, &confStartTime);
  confRec->GetPropLong(E_XCATALOG_PROP_DURATION, &duration);
#ifdef RECORD_EXTENSIONS
  confRec->GetPropLong(E_XCATALOG_PROP_START_TIME_EXTENSION,&preroll);
  confRec->GetPropLong(E_XCATALOG_PROP_END_TIME_EXTENSION,&postroll);
#endif

  confEndTime = confStartTime + MILLI2SECONDS(duration) + MILLI2SECONDS(postroll);
  confStartTime = confStartTime - MILLI2SECONDS(preroll);

  // get start_time, pre_roll/post_roll and duration of this record
  rec->GetPropLong(E_XCATALOG_PROP_START_TIME, &recStartTime);
  rec->GetPropLong(E_XCATALOG_PROP_DURATION, &duration);
#ifdef RECORD_EXTENSIONS
  rec->GetPropLong(E_XCATALOG_PROP_START_TIME_EXTENSION,&preroll);
  rec->GetPropLong(E_XCATALOG_PROP_END_TIME_EXTENSION,&postroll);
#endif
  recEndTime = recStartTime + MILLI2SECONDS(duration) + MILLI2SECONDS(postroll);
  recStartTime = recStartTime - MILLI2SECONDS(preroll);

// TBD
  //if ( recStartTime < confEndTime) 
  if(recStartTime < confEndTime && recEndTime > confStartTime)
    return true;
  else
    return false;

}

bool FilterTunerConflictBooking(tRecord* rec, unsigned long data)
{
  unsigned long confStartTime, 
    confEndTime, 
    recStartTime, 
    recEndTime,
    duration;
    unsigned long preroll = 0;
    unsigned long postroll = 0;
  
  XPROGRAM_ID recProgId, confProgId = data;
  tInternalCatalogStates::tValue rec_status = tInternalCatalogStates::INVALID_STATE;

  bool isTemp = false;
  rec->GetPropBool(E_XCATALOG_PROP_TEMP, &isTemp);
  if(isTemp)
    return false;

  rec->GetPropLong(E_XCATALOG_PROP_PROGRAM_ID, &recProgId);
  //PSC_TRACE_INFO(("***********FilterTunerConflictBooking: confProgId %x recProgId %x", confProgId, recProgId))
  if(confProgId==recProgId)
    return false;
  
  // check state of the rec
  rec->GetPropLong(E_XCATALOG_PROP_EVENT_STATUS, (unsigned long*)&rec_status);
    
  switch(rec_status) {
  case tInternalCatalogStates::INITIAL_AUTOTUNE:
  case tInternalCatalogStates::INITIAL_REMIND:
  case tInternalCatalogStates::AUTOTUNE_BOOKED:
  case tInternalCatalogStates::REMIND_BOOKED:
  case tInternalCatalogStates::AUTOTUNE_REMINDED:
  case tInternalCatalogStates::REMIND_REMINDED:
  case tInternalCatalogStates::AUTOTUNED:
  case tInternalCatalogStates::AUTOTUNE_NOTIFIED:
    break;
  default:
    return false;
  }

  tRecord* confRec = tCatalogDBTable::Instance()->GetRecord((unsigned short)confProgId);

  isTemp = false;
  confRec->GetPropBool(E_XCATALOG_PROP_TEMP, &isTemp);
  if(isTemp)
    return false;

  // get start_time, pre_roll/post_roll and duration of conflict initiated prog_id
  confRec->GetPropLong(E_XCATALOG_PROP_START_TIME, &confStartTime);
  confRec->GetPropLong(E_XCATALOG_PROP_DURATION, &duration);
#ifdef RECORD_EXTENSIONS
  confRec->GetPropLong(E_XCATALOG_PROP_START_TIME_EXTENSION,&preroll);
  confRec->GetPropLong(E_XCATALOG_PROP_END_TIME_EXTENSION,&postroll);
#endif
  confEndTime = confStartTime + MILLI2SECONDS(duration) + MILLI2SECONDS(postroll);
  confStartTime = confStartTime - MILLI2SECONDS(preroll);

  // get start_time, pre_roll/post_roll and duration of this record
  rec->GetPropLong(E_XCATALOG_PROP_START_TIME, &recStartTime);
  rec->GetPropLong(E_XCATALOG_PROP_DURATION, &duration);
#ifdef RECORD_EXTENSIONS
  rec->GetPropLong(E_XCATALOG_PROP_START_TIME_EXTENSION,&preroll);
  rec->GetPropLong(E_XCATALOG_PROP_END_TIME_EXTENSION,&postroll);
#endif
  recEndTime = recStartTime + MILLI2SECONDS(duration) + MILLI2SECONDS(postroll);
  recStartTime = recStartTime - MILLI2SECONDS(preroll);


//  if (( recStartTime >= confStartTime && recStartTime < confEndTime ) 
//    || (recEndTime > confStartTime && recEndTime <= confEndTime) 
//    || (recStartTime < confStartTime && recEndTime > confEndTime))
  if(recStartTime < confEndTime && recEndTime > confStartTime)
    return true;
  else
    return false;

}

// immediate to add checking if status!=autotune_failed,reminder_failed!!

bool FilterTunerConflictImmediate(tRecord* rec, unsigned long data)
{

 unsigned long confStartTime, 
    confEndTime,
    recStartTime, 
    recEndTime,
    duration;
    unsigned long preroll = 0;
    unsigned long postroll = 0;
  
  XPROGRAM_ID recProgId, confProgId = data;
  tInternalCatalogStates::tValue rec_status = tInternalCatalogStates::INVALID_STATE;

  bool isTemp = false;
  rec->GetPropBool(E_XCATALOG_PROP_TEMP, &isTemp);
  if(isTemp)
    return false;

  rec->GetPropLong(E_XCATALOG_PROP_PROGRAM_ID, &recProgId);
  if(confProgId==recProgId)
    return false;
  
  // check state of the rec
  rec->GetPropLong(E_XCATALOG_PROP_EVENT_STATUS, (unsigned long*)&rec_status);
    
  switch(rec_status) {
  case tInternalCatalogStates::INITIAL_AUTOTUNE:
  case tInternalCatalogStates::INITIAL_REMIND:
  case tInternalCatalogStates::AUTOTUNE_BOOKED:
  case tInternalCatalogStates::REMIND_BOOKED:
  case tInternalCatalogStates::AUTOTUNE_REMINDED:
  case tInternalCatalogStates::REMIND_REMINDED:
  case tInternalCatalogStates::AUTOTUNED:
  case tInternalCatalogStates::AUTOTUNE_NOTIFIED:
    break;
  default:
    return false;
  }

  tRecord* confRec = tCatalogDBTable::Instance()->GetRecord((unsigned short)confProgId);

  isTemp = false;
  confRec->GetPropBool(E_XCATALOG_PROP_TEMP, &isTemp);
  if(isTemp)
    return false;

  // get start_time, pre_roll/post_roll and duration of conflict initiated prog_id
  confRec->GetPropLong(E_XCATALOG_PROP_START_TIME, &confStartTime);
  confRec->GetPropLong(E_XCATALOG_PROP_DURATION, &duration);
#ifdef RECORD_EXTENSIONS
  confRec->GetPropLong(E_XCATALOG_PROP_START_TIME_EXTENSION,&preroll);
  confRec->GetPropLong(E_XCATALOG_PROP_END_TIME_EXTENSION,&postroll);
#endif
  
  confEndTime = confStartTime + MILLI2SECONDS(duration) + MILLI2SECONDS(postroll);
  confStartTime = confStartTime - MILLI2SECONDS(preroll);


  // get start_time, pre_roll/post_roll and duration of this record
  rec->GetPropLong(E_XCATALOG_PROP_START_TIME, &recStartTime);
  rec->GetPropLong(E_XCATALOG_PROP_DURATION, &duration);
#ifdef RECORD_EXTENSIONS
  rec->GetPropLong(E_XCATALOG_PROP_START_TIME_EXTENSION,&preroll);
  rec->GetPropLong(E_XCATALOG_PROP_END_TIME_EXTENSION,&postroll);
#endif
  recEndTime = recStartTime + MILLI2SECONDS(duration) + MILLI2SECONDS(postroll);
  recStartTime = recStartTime - MILLI2SECONDS(preroll);


  //if ( (recStartTime <= confStartTime && recEndTime > confStartTime) 
  //  || (recStartTime > confStartTime && recStartTime < confEndTime) ) 
  if(recStartTime < confEndTime && recEndTime > confStartTime)
    return true;
  else
    return false;

}

bool FilterTunerConflictBookingHigherPriority(tRecord* rec, unsigned long data)
{
  unsigned long confStartTime, 
    confEndTime,
    recStartTime, 
    recEndTime,
    duration;
    unsigned long preroll = 0;
    unsigned long postroll = 0;

  XPROGRAM_ID recProgId, confProgId = data;
  tInternalCatalogStates::tValue rec_status = tInternalCatalogStates::INVALID_STATE;

  bool isTemp = false;
  rec->GetPropBool(E_XCATALOG_PROP_TEMP, &isTemp);
  if(isTemp)
    return false;

  rec->GetPropLong(E_XCATALOG_PROP_PROGRAM_ID, &recProgId);
  if(confProgId==recProgId)
    return false;
  
  // check state of the rec
  rec->GetPropLong(E_XCATALOG_PROP_EVENT_STATUS, (unsigned long*)&rec_status);
    

 switch(rec_status) {
  case tInternalCatalogStates::INITIAL_AUTOTUNE:
  case tInternalCatalogStates::INITIAL_REMIND:
  case tInternalCatalogStates::AUTOTUNE_BOOKED:
  case tInternalCatalogStates::REMIND_BOOKED:
  case tInternalCatalogStates::AUTOTUNE_REMINDED:
  case tInternalCatalogStates::REMIND_REMINDED:
  case tInternalCatalogStates::AUTOTUNED:
  case tInternalCatalogStates::AUTOTUNE_NOTIFIED:
    break;
  default:
    return false;
  }

  tRecord* confRec = tCatalogDBTable::Instance()->GetRecord((unsigned short)confProgId);

  isTemp = false;
  confRec->GetPropBool(E_XCATALOG_PROP_TEMP, &isTemp);
  if(isTemp)
    return false;

  // get start_time, pre_roll/post_roll and duration of conflict initiated prog_id
  confRec->GetPropLong(E_XCATALOG_PROP_START_TIME, &confStartTime);
  confRec->GetPropLong(E_XCATALOG_PROP_DURATION, &duration);
#ifdef RECORD_EXTENSIONS
  confRec->GetPropLong(E_XCATALOG_PROP_START_TIME_EXTENSION,&preroll);
  confRec->GetPropLong(E_XCATALOG_PROP_END_TIME_EXTENSION,&postroll);
#endif
  confEndTime = confStartTime + MILLI2SECONDS(duration) + MILLI2SECONDS(postroll);
  confStartTime = confStartTime - MILLI2SECONDS(preroll);

  // get start_time, pre_roll/post_roll and duration of this record
  rec->GetPropLong(E_XCATALOG_PROP_START_TIME, &recStartTime);
  rec->GetPropLong(E_XCATALOG_PROP_DURATION, &duration);
#ifdef RECORD_EXTENSIONS
  rec->GetPropLong(E_XCATALOG_PROP_START_TIME_EXTENSION,&preroll);
  rec->GetPropLong(E_XCATALOG_PROP_END_TIME_EXTENSION,&postroll);
#endif

  recEndTime = recStartTime + MILLI2SECONDS(duration) + MILLI2SECONDS(postroll);
  recStartTime = recStartTime - MILLI2SECONDS(preroll);

  // if rec starts during event's run and has higher priority 
  if( recStartTime >= confStartTime && recStartTime < confEndTime ){
    // compare priorities
    if(SorterTunerPriorityHigh(rec, confRec) > 0)
      return true;
    else
      return false;
  }
  // if rec starts before the event, ends after the event starts, has higher priority and
  // is predicted to be running
  if(recStartTime < confStartTime && recEndTime > confStartTime){
    // compare priorities
    if(SorterTunerPriorityHigh(rec, confRec) < 0)
      return false;
    else{
      /*
      // check if rec is predicted to be running recursively
      XBOOL is_conflicted;
      int result = XCONFLICT_Check(recProgId, E_XCONFLICT_TYPE_TUNER_BOOKING_HIGHER_PRIORITY,&is_conflicted);
      PSC_TRACE_IF_ERROR_RETURN(("FilterTunerConflictBookingHigherPriority: XCONFLICT_Check failed"),result);
      if(is_conflicted==XFALSE){
        return true;
      }
      else{
        
        // check if rec will be stopped before confRec starts
        XCONHANDLE conHandle;
        XCATHANDLE catHandle;
        int result = XCONFLICT_Open(&conHandle, recProgId, E_XCONFLICT_TYPE_TUNER_BOOKING_HIGHER_PRIORITY,E_XSORT_TIME);
        PSC_TRACE_IF_ERROR_RETURN(("FilterTunerConflictBookingHigherPriority: XCONFLICT_Open failed"),result);
        result = XCONFLICT_GetCatalog(conHandle,&catHandle);
        PSC_TRACE_IF_ERROR_RETURN(("FilterTunerConflictBookingHigherPriority: XCONFLICT_GetCatalog failed"),result);
        // check if the earliest starting program starts earlier than the confRec start_time
        // TBD - is there sorting function by start_time+pre_roll??
        XPROGHANDLE earliestRec;
        unsigned long earliestStartTime, earliestPreroll;
        result = XCATALOG_FindFirstType(catHandle, E_XSORT_TIME, &earliestRec);
        PSC_TRACE_IF_ERROR_RETURN(("FilterTunerConflictBookingHigherPriority: XCATALOG_FindFirstType failed"),result);
        result = XCONFLICT_Close(conHandle);
        PSC_TRACE_IF_ERROR_RETURN(("FilterTunerConflictBookingHigherPriority: XCONFLICT_Close failed"),result);
        result = XCATALOG_GetPropNumber(catHandle, earliestRec,E_XCATALOG_PROP_START_TIME, &earliestStartTime);  
        PSC_TRACE_IF_ERROR_RETURN(("FilterTunerConflictBookingHigherPriority: XCATALOG_GetPropNumber failed"),result);
        result = XCATALOG_GetPropNumber(catHandle, earliestRec,E_XCATALOG_PROP_START_TIME_EXTENSION, &earliestPreroll);  
        PSC_TRACE_IF_ERROR_RETURN(("FilterTunerConflictBookingHigherPriority: XCATALOG_GetPropNumber failed"),result);
        earliestStartTime = SECONDS2MILSECONDS(earliestStartTime) - MINUTES2MILSECONDS(earliestPreroll);
        if(earliestStartTime<=confStartTime)
        {
          // rec will be stopped before confRec starts so there will be no conflict
          return false;
        }
        else{
          // at the confRec start_time the rec will be still running s.t. Rec will not start
          return true;
        } 
      }*/
    return true;
    }

  }
  return false;
}


bool FilterHiddenOnly(tRecord* rec, unsigned long data)
{
  UNUSED_ARG(rec)
  UNUSED_ARG(data)

  return false;//we don't implement this property. (no items)
}

bool FilterSemsMonitor(tRecord* rec, unsigned long data)
{
  UNUSED_ARG(data)

  MW_SEMS_HANDLE semsHandle = 0;

  rec->GetPropLong(E_XCATALOG_PROP_SEMS_HANDLE, (unsigned long*)&semsHandle);

  return semsHandle != MW_SEMS_HANDLE_INVALID;

}

bool FilterNeedSemsMonitoring(tRecord* rec, unsigned long data)
{
  UNUSED_ARG(data)

  return tCatalogUtils::NeedSemsMonitoring(rec);
}

bool FilterChannelObjectId(tRecord* rec, unsigned long data)
{
  XLOCATOR_EVENT loc_event = {0};
  XSTATUS result = XSTATUS_OK;
  unsigned short real_size = sizeof(XLOCATOR_EVENT);
  result = rec->GetPropData(E_XCATALOG_PROP_LOCATOR_EVENT,(unsigned char*)&loc_event, &real_size);
  if (result!= XSTATUS_OK)
    return false;
  
#ifdef METRO
  unsigned long channel_object_id;  
  tCatalogUtils::net2host(loc_event.service_id, 2, channel_object_id);
  if (channel_object_id == data)
#elif defined DTV
  if (loc_event.channel_object_id == data)
#endif
  {
    return true;
  }
  return false;
}

bool FilterIPPVNoAdult(tRecord* rec, unsigned long data)
{
  bool adult_prog = false;
#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
  rec->GetPropBool(E_XCATALOG_PROP_IS_ADULT, &adult_prog);
#endif
  return ( FilterIPPV(rec,data) 
    & !adult_prog
         );
}

bool FilterHistoryNoAdult(tRecord* rec, unsigned long data)
{
  bool adult_prog = false;
#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
  rec->GetPropBool(E_XCATALOG_PROP_IS_ADULT, &adult_prog);
#endif

  return ( FilterHistory(rec,data) 
    & !adult_prog
         );
}

bool FilterToDoNoAdult(tRecord* rec, unsigned long data)
{
  bool adult_prog = false;
#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
  rec->GetPropBool(E_XCATALOG_PROP_IS_ADULT, &adult_prog);
#endif

  return ( FilterToDo(rec,data) 
    & !adult_prog
         );
}


//////////////////////////////////////////////////////////////////////////////////////////

//---------------------------------------------------------------------------
// Class: tCatalogDBTable
// Method: tCatalogDBTable
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
tCatalogDBTable::tCatalogDBTable()
:tTable()
{
}//tCatalogDBTable

//---------------------------------------------------------------------------
// Class: tCatalogDBTable
// Method: Instance
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
tCatalogDBTable* tCatalogDBTable::Instance() 
{
  static tCatalogDBTable instance;

  return &instance;
}//Instance

//---------------------------------------------------------------------------
// Class: tCatalogDBTable
// Method: Init
// Purpose: This function is called to initialize all memory references between 
//          catalog table and its contained objects 
// Arguments:
//---------------------------------------------------------------------------
void tCatalogDBTable::Init()
{
  int i;
#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
  PSC_TRACE_INFO(("tCatalogDBTable: CATALOG_ENTRY_SIZE => %d", CATALOG_ENTRY_SIZE));
#endif
  // Initialize the table
#ifdef USE_FFS
  tTable::Init(catalogRecords_, CATALOG_TABLE_SIZE, 
    catalogCursors_, CATALOG_CURSORS_NUMBER, tNvramTable::GetCatalogTable(), tFlashTable::GetCatalogTable());
#else
tTable::Init(catalogRecords_, CATALOG_TABLE_SIZE, 
    catalogCursors_, CATALOG_CURSORS_NUMBER, tNvramTable::GetCatalogTable(), NULL);
#endif
  // Initialize cursors and indices
  for (i=0; i<CATALOG_CURSORS_NUMBER; i++)
  {
    catalogIndices_[i].Init(CATALOG_TABLE_SIZE, catalogIndexMem_[i].reverseMap_, 
      catalogIndexMem_[i].sortedIndices_, &catalogCursors_[i]);
    catalogCursors_[i].Init(&catalogIndices_[i], tCatalogDBTable::Instance());
  }

  // Initialize records
  for (i=0; i<CATALOG_TABLE_SIZE; i++)
  {
    catalogRecords_[i].Init(&catalogLookupTable_, &catalogEntries_[i], sizeof(tCatalogEntry));
  }

  // Initialize catalog lookup table
  catalogLookupTable_.Init(CATALOG_LOOKUP_TABLE_SIZE, catalogLookupItems_);

  // Build catalog lookup items
  CAT_ADD(E_XCATALOG_PROP_PROGRAM_ID, uniqueId_, E_LOOKUP_ITEM_TYPE_NUMBER, false, true, false)//from record fields
  CAT_ADD(E_XCATALOG_PROP_START_TIME,   startTime_, E_LOOKUP_ITEM_TYPE_NUMBER, true, true, false)
  CAT_ADD(E_XCATALOG_PROP_DURATION,     duration_,  E_LOOKUP_ITEM_TYPE_NUMBER, true, true, false)
  CAT_ADD(E_XCATALOG_PROP_CA_SERV_DATA, caServData_, E_LOOKUP_ITEM_TYPE_DATA, true, true, false)
  CAT_ADD(E_XCATALOG_PROP_CA_SERV_DATA_LENGTH, caDataLen_, E_LOOKUP_ITEM_TYPE_NUMBER, false, false, false)
  CAT_ADD(E_XCATALOG_PROP_SLOT_NUMBER, nvramSlot_, E_LOOKUP_ITEM_TYPE_NUMBER, false, false, false)//from record fields
  CAT_ADD(E_XCATALOG_PROP_INTERNAL_PURCHASE_TAG, purchaseTag_, E_LOOKUP_ITEM_TYPE_NUMBER, true, false, false)
  CAT_ADD(E_XCATALOG_PROP_RATING, rating_, E_LOOKUP_ITEM_TYPE_NUMBER, true, true, false)
  CAT_ADD(E_XCATALOG_PROP_MANUAL_RECORD_FREQUENCY, recurringStrategy_, E_LOOKUP_ITEM_TYPE_NUMBER, true, true, false)
  CAT_ADD(E_XCATALOG_PROP_SIGNUP_ENTRY_ID, signupEntryId_, E_LOOKUP_ITEM_TYPE_NUMBER, true, true, false)
  CAT_ADD(E_XCATALOG_PROP_LOCATOR_EVENT, locatorEvent_, E_LOOKUP_ITEM_TYPE_DATA, true, true, false)
  CAT_ADD(E_XCATALOG_PROP_EVENT_NAME, eventTitle_, E_LOOKUP_ITEM_TYPE_STRING, false, true, false)
#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
  #ifdef USE_FFS
  CAT_ADD(E_XCATALOG_PROP_EPISODE_TITLE, episodeTitle_, E_LOOKUP_ITEM_TYPE_STRING, false, true, true)//ffs field
  CAT_ADD(E_XCATALOG_PROP_EXT_EVENT_DESCR, eventDescription_, E_LOOKUP_ITEM_TYPE_DATA, false, true, true)//ffs field
  #else
  CAT_ADD(E_XCATALOG_PROP_EPISODE_TITLE, episodeTitle_, E_LOOKUP_ITEM_TYPE_STRING, false, true, false)//ffs field
  CAT_ADD(E_XCATALOG_PROP_EXT_EVENT_DESCR, eventDescription_, E_LOOKUP_ITEM_TYPE_DATA, false, true, false)//ffs field
  #endif
#endif
  CAT_ADD(E_XCATALOG_PROP_EVENT_STATUS, eventStatus_, E_LOOKUP_ITEM_TYPE_NUMBER, true, true, false)
//ext event status 2 bytes/////////////////////////////////////////////////////////////////////
  CAT_ADD(E_XCATALOG_PROP_MANUAL_RECORD, manualRecord_, E_LOOKUP_ITEM_TYPE_BOOL, true, true, false)
  CAT_ADD(E_XCATALOG_PROP_INTERNAL_CA_VIEWED, caViewed_, E_LOOKUP_ITEM_TYPE_NUMBER, false, true, false)
  CAT_ADD(E_XCATALOG_PROP_HISTORY, history_, E_LOOKUP_ITEM_TYPE_BOOL, false, true, false)
  CAT_ADD(E_XCATALOG_PROP_SCHEDULE_CHANGED, scheduleChanged_, E_LOOKUP_ITEM_TYPE_BOOL, false, true, false)
  CAT_ADD(E_XCATALOG_PROP_TEMP, dummy_, E_LOOKUP_ITEM_TYPE_BOOL, false, true,false)
  //CAT_ADD(E_XCATALOG_PROP_DUMMY, dummy_, E_LOOKUP_ITEM_TYPE_BOOL, false, true,false)
  CAT_ADD(E_XCATALOG_PROP_IPPV, ippv_, E_LOOKUP_ITEM_TYPE_BOOL, true, true, false)
  CAT_ADD(E_XCATALOG_PROP_PLANNER_PURCHASES, planner_purchases_, E_LOOKUP_ITEM_TYPE_BOOL, true, true, false)
  CAT_ADD(E_XCATALOG_PROP_PLANNER_HISTORY, planner_history_, E_LOOKUP_ITEM_TYPE_BOOL, true, true, false)
#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
  CAT_ADD(E_XCATALOG_PROP_CA_ENTITLED, ca_entitled_, E_LOOKUP_ITEM_TYPE_BOOL, true, true, false)
  CAT_ADD(E_XCATALOG_PROP_IS_ADULT, adultProgram_, E_LOOKUP_ITEM_TYPE_BOOL, true, true, false)
#endif
//////////////////////////////////////////////////////////////////////////////////////////  
  
  CAT_ADD(E_XCATALOG_PROP_RECORD_REASON, failure_reason_, E_LOOKUP_ITEM_TYPE_NUMBER, false, true, false)
  CAT_ADD(E_XCATALOG_PROP_BOOKING_TYPE, bookingType_, E_LOOKUP_ITEM_TYPE_NUMBER, true, true, false)
#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
  #ifdef USE_FFS
  CAT_ADD(E_XCATALOG_PROP_CATEGORIES, categories_, E_LOOKUP_ITEM_TYPE_DATA, false, true, true)//ffs field
  #else
   CAT_ADD(E_XCATALOG_PROP_CATEGORIES, categories_, E_LOOKUP_ITEM_TYPE_DATA, false, true, false)//ffs field
  #endif
#endif

#ifdef RECORD_EXTENSIONS
  CAT_ADD(E_XCATALOG_PROP_START_TIME_EXTENSION, preRollTime_, E_LOOKUP_ITEM_TYPE_NUMBER, true, true, false)
  CAT_ADD(E_XCATALOG_PROP_END_TIME_EXTENSION, postRollTime_, E_LOOKUP_ITEM_TYPE_NUMBER, true, true, false)
#endif
  CAT_ADD(E_XCATALOG_PROP_UCRID, ucrid_, E_LOOKUP_ITEM_TYPE_NUMBER, false, true, false)
  CAT_ADD(E_XCATALOG_PROP_LOGICAL_CHANNEL, pseudoChannel_, E_LOOKUP_ITEM_TYPE_NUMBER, true, true, false)
  //CAT_ADD(serviceName_)
  CAT_ADD(E_XCATALOG_PROP_PRIORITY, priority_, E_LOOKUP_ITEM_TYPE_NUMBER, true, true, false)
  CAT_ADD(E_XCATALOG_PROP_BOOKING_CLIENT_ID, clientId_, E_LOOKUP_ITEM_TYPE_NUMBER, true, true, false)
  CAT_ADD(E_XCATALOG_PROP_WIN_PRICE, winPrice_, E_LOOKUP_ITEM_TYPE_NUMBER, true, true, false)
//  CAT_ADD(E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE, scheduleInfoAvailable_, E_LOOKUP_ITEM_TYPE_BOOL, false, false, false)
//  CAT_ADD(E_XCATALOG_PROP_SHOW_ITEM, showItem_, E_LOOKUP_ITEM_TYPE_BOOL, false, false, false)
  CAT_ADD(E_XCATALOG_PROP_PPV_HISTORY_LINK, ppvHistoryLink_,E_LOOKUP_ITEM_TYPE_NUMBER, false, false, false)
  CAT_ADD(E_XCATALOG_PROP_SEMS_HANDLE, semsHandle_,E_LOOKUP_ITEM_TYPE_NUMBER, true, false, false)
#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
  CAT_ADD(E_XCATALOG_PROP_OVERRIDE_PARENTAL_STATUS, parentalStatus_, E_LOOKUP_ITEM_TYPE_NUMBER, true, true, false)
#endif
  CAT_ADD(E_XCATALOG_PROP_FFS_SLOT, ffsSlot_, E_LOOKUP_ITEM_TYPE_NUMBER, true, true, false)

#ifdef USE_FFS
  CAT_ADD(E_XCATALOG_PROP_CHANNEL_NAME, channelName_, E_LOOKUP_ITEM_TYPE_STRING, true, true, true)//ffs field
#else
  CAT_ADD(E_XCATALOG_PROP_CHANNEL_NAME, channelName_, E_LOOKUP_ITEM_TYPE_STRING, true, true, false)//ffs field
#endif
  CAT_ADD(E_XCATALOG_PROP_PRIVATE_DATA, privateData_, E_LOOKUP_ITEM_TYPE_DATA, true, true, false)

  if (PSC_NVRAM_ENTRY_ACTUAL_SIZE-1 != CATALOG_NVRAM_ENTRY_SIZE)
  {
    PSC_TRACE_FATAL(("tCatalogDBTable: Catalog NVRAM entry size mismatch. actual size %d, catalog size % d", PSC_NVRAM_ENTRY_ACTUAL_SIZE-1, CATALOG_NVRAM_ENTRY_SIZE));
  }
  
  #ifdef USE_FFS
  if (PSC_FLASH_ENTRY_ACTUAL_SIZE-1 != CATALOG_FLASH_ENTRY_SIZE)
  {
    PSC_TRACE_FATAL(("tCatalogDBTable: Catalog FLASH entry size mismatch. actual size %d, catalog size % d", PSC_FLASH_ENTRY_ACTUAL_SIZE-1, CATALOG_FLASH_ENTRY_SIZE));
  }
  #endif

  unsigned short value;
  unsigned short dataSize = sizeof(value);

  XSTATUS result = tNvramDb::GetField(E_CATALOG_UNIQUE_COUNTER, &value, &dataSize);
  PSC_TRACE_IF_ERROR(("tCatalogDBTable: tNvramDb::GetField E_CATALOG_UNIQUE_COUNTER failed"), result)

  uniqueCounter_ = value;
}//Init

//---------------------------------------------------------------------------
// Class: tCatalogDBTable
// Method: GetSorter
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
tSorterFunc tCatalogDBTable::GetSorter(int num) 
{
  switch (num) 
  {
  case E_XSORT_NONE:
    return &SorterNone;
  case E_XSORT_TIME:
    return &SorterByStartTime;
  case E_XSORT_TUNER_PRIORITY:
    return &SorterTunerPriority;
  case E_XSORT_TUNER_PRIORITY_HIGH:
    return &SorterTunerPriorityHigh;
  case E_XSORT_ALPHABETICALLY:
    return &SortedAlphabetically;
  case E_XSORT_TIME_EXTENDED:
    return &SorterExtendedStartTime;
  case E_XSORT_TITLE_AZ:
    return &SorterTitleAZ;
  case E_XSORT_TITLE_AZ_GROUP:
    return &SorterTitleAZGroup;
  case E_XSORT_TITLE_ZA:
    return &SorterTitleZA;
  case E_XSORT_TITLE_ZA_GROUP:
    return &SorterTitleZAGroup;
  case E_XSORT_DATE_NEW:
    return &SortedDayNew;
  case E_XSORT_DATE_NEW_GROUP:
    return &SortedDayNewGroup;
  case E_XSORT_DATE_OLD:
    return &SortedDayOld;
  case E_XSORT_DATE_OLD_GROUP:
    return &SortedDayOldGroup;
  case E_XSORT_CHANNEL_HIGH:
    return &SorterChannelHigh;
  case E_XSORT_CHANNEL_HIGH_GROUP:
    return &SorterChannelHighGroup;
  case E_XSORT_CHANNEL_LOW:
    return &SorterChannelLow;
  case E_XSORT_CHANNEL_LOW_GROUP:
    return &SorterChannelLowGroup;
  case E_XSORT_PRICE_HIGH:
    return &SorterPriceHigh;
  case E_XSORT_PRICE_HIGH_GROUP:
    return &SorterPriceHighGroup;
  case E_XSORT_PRICE_LOW:
    return &SorterPriceLow;
  case E_XSORT_PRICE_LOW_GROUP:
    return &SorterPriceLowGroup;
////////////////////////////////////////////
  case E_CATALOG_SORT_BY_TIMER_TIME:
    return &SorterByTimerTime;
  case E_CATALOG_SORT_BY_DURATION:
    return &SorterByDuration;
  case E_CATALOG_SORT_BY_LAST_DIGIT_OF_START_TIME:
    return &SorterByLastDigit;
  case E_CATALOG_SORT_SEMS_HANDLE:
    return &SorterBySemsHandle;
  default:
    return NULL;
  }

}//GetSorter

/*
//---------------------------------------------------------------------------
// Class:     tCatalogDBTable
// Method:    GetRecordNvramSlot
// Purpose:   Looks for NVRAM slot for a record
// Arguments: IN recId - record ID for which new slot is required
//            OUT - allocated slot (if succeeded)
// Returns:   XSTATUS_OK - if slot is successfully allocated
//            XSTATUS_ERROR - if slot allocation has failed
//---------------------------------------------------------------------------
XSTATUS tCatalogDBTable::GetRecordNvramSlot(tArrayIndex recId, unsigned short *slot) 
{
  XSTATUS result = XSTATUS_OK;

  tRecord *record = GetRecord(recId);
  if (!record) PSC_TRACE_RETURN_ERROR(("tCatalogDBTable: Invalid recordId"), XSTATUS_ERROR);
  
  unsigned char purchase_tag = PSC_PURCHASE_TAG_INVALID;
  result = record->GetPropChar( E_XCATALOG_PROP_INTERNAL_PURCHASE_TAG, &purchase_tag);
  PSC_TRACE_IF_ERROR_RETURN(("tCatalogDBTable: GetPropChar E_XCATALOG_PROP_INTERNAL_PURCHASE_TAG failed"), result);
    
  if (purchase_tag != PSC_PURCHASE_TAG_INVALID)
  {
    *slot = purchase_tag;
    return XSTATUS_OK;
  }
  
  result = nvramTable_->GetFreeSlot(slot, PSC_DB_PURCHASE_ENTRIES);
  PSC_TRACE_IF_ERROR_RETURN(("tCatalogDBTable: GetFreeSlot"), result);

  return XSTATUS_OK;
}//tCatalogDBTable
*/

//---------------------------------------------------------------------------
// Class: tCatalogDBTable
// Method: GetRecordFFSSlot
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
XSTATUS tCatalogDBTable::GetRecordFFSSlot(tArrayIndex recId, unsigned short *slot)
{
  *slot = INVALID_FFS_SLOT;
  tRecord *record = GetRecord(recId);
  if (!record) PSC_TRACE_RETURN_ERROR(("tCatalogDBTable: Invalid recordId"), XSTATUS_ERROR);

  if (record->FFSSlot() != INVALID_FFS_SLOT)
  {
    *slot=record->FFSSlot();
    return XSTATUS_OK;
  }
  bool is_ppv = false;
  record->GetPropBool(E_XCATALOG_PROP_IPPV, &is_ppv);
  if (is_ppv)
  {
    ffsTable_->GetFreeSlot(slot);
    unsigned char slot_tmp = (unsigned char)(*slot);
    record->FFSSlot(slot_tmp);
    return XSTATUS_OK;
  }
  bool is_history = false;
  record->GetPropBool(E_XCATALOG_PROP_HISTORY, &is_history);
  if (is_history)
  {
    ffsTable_->GetFreeSlot(slot);
    unsigned char slot_tmp = (unsigned char)(*slot);
    record->FFSSlot(slot_tmp);
    return XSTATUS_OK;
  }

  return XSTATUS_OK;
}//GetRecordFFSSlot

//---------------------------------------------------------------------------
// Class: tCatalogDBTable
// Method: GetFilter
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
tFilterFunc tCatalogDBTable::GetFilter(int num)
{
  switch (num) {
  case E_XFILTER_NONE:
    return &FilterNone;
  case E_XFILTER_HIDDEN:
    return &FilterHidden;
  case E_XFILTER_TUNER:
    return &FilterTunerConflict;
  case E_XFILTER_HIDDEN_ONLY:
    return &FilterHiddenOnly;
  case E_XFILTER_BOOKED:
    return &FilterBooked;
  case E_XFILTER_REMIND:
    return &FilterRemind;
  case E_XFILTER_CLIENT:
    return &FilterClient;
  case E_XFILTER_SCHEDULE_EVENTS:
    return &FilterScheduleEvent;
  case E_XFILTER_VIEWED:
    return &FilterViewed;
  case E_XFILTER_IPPV:
    return &FilterIPPV;
  case E_XFILTER_HISTORY:
    return &FilterHistory;
  case E_XFILTER_TODO:
    return &FilterToDo;
  case E_XFILTER_SOFTWARE_DOWNLOAD:
    return &FilterSoftwareDownload;
  case E_XFILTER_NOT_CANCELLED:
    return &FilterNotCanceled;
#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
  case E_XFILTER_AUTOTUNE:
    return &FilterAutotune;
  case E_XFILTER_MANUAL_AUTOTUNE:
    return &FilterManualRecord;
  case E_XFILTER_IPPV_NO_ADULT:
    return &FilterIPPVNoAdult;
  case E_XFILTER_HISTORY_NO_ADULT:
    return &FilterHistoryNoAdult;
  case E_XFILTER_TODO_NO_ADULT:
    return &FilterToDoNoAdult;
#endif
////////////////////////////////////////
  case E_CATALOG_FILTER_TIMER_NEEDED:
    return &FilterTimerNeeded;
  case E_CATALOG_FILTER_DURATION_LESS_THAN_5:
    return &Filter5;
  case E_CATALOG_FILTER_NON_EXPLICIT:
    return &FilterNonExplicit;
  case E_CATALOG_FILTER_TODO_NON_PPV:
    return &FilterToDoNonPPV;
  case E_XFILTER_TEMPORARY_ITEM:
    return &FilterTemporaryItem;
  case E_CATALOG_FILTER_SEMS_MONITOR_ON:
    return &FilterSemsMonitor;
  case E_CATALOG_FILTER_NEED_SEMS_MONITORING:
    return &FilterNeedSemsMonitoring;
  case E_CATALOG_CHANNEL_OBJECT_ID:
    return &FilterChannelObjectId;
///////////////////////////////////////////
  case E_CONFLICT_FILTER_TUNER_BOOKING:
    return &FilterTunerConflictBooking;
  case E_CONFLICT_FILTER_TUNER_IMMEDIATE:
    return &FilterTunerConflictImmediate;
  case E_CONFLICT_FILTER_TUNER_BOOKING_HIGHER_PRIORITY:
    return &FilterTunerConflictBookingHigherPriority;
  case E_CONFLICT_FILTER_TUNER_UNEXPECTED_REMINDER_PERIOD:
    return &FilterTunerConflictUnexpectedAtReminderPeriod;
  default:
    return NULL;
  }   

}//GetFilter

//---------------------------------------------------------------------------
// Class: tCatalogDBTable
// Method: CreateRecord
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
XSTATUS tCatalogDBTable::CreateRecord(unsigned short *recId)
{
  XSTATUS result = tTable::CreateRecord(recId);
  PSC_TRACE_IF_ERROR_RETURN(("tTable::CreateRecord failed"), result);

  if ((uniqueCounter_ == 0xFFFFFFFF) || (uniqueCounter_ == 0))
    uniqueCounter_ = 1;
  
  unsigned short tmp = (unsigned short)uniqueCounter_;
  tNvramDb::SetField(E_CATALOG_UNIQUE_COUNTER, &tmp, PSC_NVRAM_CATALOG_UNIQUE_ID_SIZE);

  catalogEntries_[*recId].startTime_ = 0;
  catalogEntries_[*recId].duration_ = 0;
  memset(catalogEntries_[*recId].caServData_, 0, sizeof(catalogEntries_[*recId].caServData_));
  catalogEntries_[*recId].caDataLen_ = 0;
  catalogEntries_[*recId].purchaseTag_ = PSC_PURCHASE_TAG_INVALID;
  catalogEntries_[*recId].rating_ = 0;
  catalogEntries_[*recId].recurringStrategy_ = E_XRECORD_MAN_FREQUENCY_ONCE;
  catalogEntries_[*recId].signupEntryId_ = 0xFF;
  memset(&catalogEntries_[*recId].locatorEvent_, 0, sizeof(catalogEntries_[*recId].locatorEvent_));
  memset(catalogEntries_[*recId].eventTitle_, 0, sizeof(catalogEntries_[*recId].eventTitle_));
  memset(catalogEntries_[*recId].episodeTitle_, 0, sizeof(catalogEntries_[*recId].episodeTitle_));
  memset(catalogEntries_[*recId].eventDescription_, 0, sizeof(catalogEntries_[*recId].eventDescription_));
  catalogEntries_[*recId].eventStatus_ = 0;
/////////////////////////////////////////////////////////////////
  catalogEntries_[*recId].manualRecord_ = false;
  catalogEntries_[*recId].caViewed_ = tCatalogUtils::NOT_VIEWED;
  catalogEntries_[*recId].history_ = false;
  catalogEntries_[*recId].scheduleChanged_ = false;
  catalogEntries_[*recId].dummy_ = false;
  catalogEntries_[*recId].ippv_ = false;
  catalogEntries_[*recId].planner_history_ = false;
  catalogEntries_[*recId].planner_purchases_ = false;
  catalogEntries_[*recId].ca_entitled_ = false;
  catalogEntries_[*recId].adultProgram_ = false;
////////////////////////////////////////////////////////      
  catalogEntries_[*recId].failure_reason_ = 0;
  catalogEntries_[*recId].bookingType_ = F_XBOOKING_TYPE_EXPLICIT;
#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
  memset(catalogEntries_[*recId].categories_, 0, sizeof(catalogEntries_[*recId].categories_));
#endif
  catalogEntries_[*recId].internalCategories_ = 0;
  catalogEntries_[*recId].preRollTime_ = 0;
  catalogEntries_[*recId].postRollTime_ = 0;
  catalogEntries_[*recId].ucrid_ = 0;
  catalogEntries_[*recId].pseudoChannel_ = 0;
  catalogEntries_[*recId].priority_ = 0;
  catalogEntries_[*recId].clientId_ = XCLIENT_ILLEGAL_ID;
  catalogEntries_[*recId].winPrice_= 0;
//  catalogEntries_[*recId].scheduleInfoAvailable_ = 0;
//  catalogEntries_[*recId].showItem_ = 0;
  catalogEntries_[*recId].ppvHistoryLink_ = XPROGRAM_ID_ILLEGAL;
  catalogEntries_[*recId].semsHandle_ = MW_SEMS_HANDLE_INVALID;
  catalogEntries_[*recId].parentalStatus_ = 0;
  catalogEntries_[*recId].ffsSlot_ = INVALID_FFS_SLOT;
  memset(catalogEntries_[*recId].channelName_, 0, sizeof(catalogEntries_[*recId].channelName_));
  memset(catalogEntries_[*recId].privateData_,0,sizeof(catalogEntries_[*recId].privateData_));

  return XSTATUS_OK;
}//CreateRecord

//---------------------------------------------------------------------------
// Class: tCatalogDBTable
// Method: CopyRecord
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
XSTATUS tCatalogDBTable::CopyRecord(unsigned short fromRecId, unsigned short toRecId)
{
  catalogEntries_[toRecId].startTime_ = catalogEntries_[fromRecId].startTime_;
  catalogEntries_[toRecId].duration_ = catalogEntries_[fromRecId].duration_;
  memcpy(catalogEntries_[toRecId].caServData_, catalogEntries_[fromRecId].caServData_, sizeof(catalogEntries_[fromRecId].caServData_));
  catalogEntries_[toRecId].caDataLen_ = catalogEntries_[fromRecId].caDataLen_;
  catalogEntries_[toRecId].purchaseTag_ = catalogEntries_[fromRecId].purchaseTag_;
  catalogEntries_[toRecId].rating_ = catalogEntries_[fromRecId].rating_;
  catalogEntries_[toRecId].recurringStrategy_ = catalogEntries_[fromRecId].recurringStrategy_;
  catalogEntries_[toRecId].signupEntryId_ = catalogEntries_[fromRecId].signupEntryId_;
  memcpy(&catalogEntries_[toRecId].locatorEvent_, &catalogEntries_[fromRecId].locatorEvent_, sizeof(catalogEntries_[fromRecId].locatorEvent_));
  memcpy(catalogEntries_[toRecId].eventTitle_, catalogEntries_[fromRecId].eventTitle_, sizeof(catalogEntries_[fromRecId].eventTitle_));
  memcpy(catalogEntries_[toRecId].episodeTitle_, catalogEntries_[fromRecId].episodeTitle_, sizeof(catalogEntries_[fromRecId].episodeTitle_));
  memcpy(&catalogEntries_[toRecId].eventDescription_, &catalogEntries_[fromRecId].eventDescription_, sizeof(catalogEntries_[fromRecId].eventDescription_));
  catalogEntries_[toRecId].eventStatus_ = catalogEntries_[fromRecId].eventStatus_;
//////////////////////////////////////////////////////////////////////////
  catalogEntries_[toRecId].manualRecord_ = catalogEntries_[fromRecId].manualRecord_;
  catalogEntries_[toRecId].caViewed_ = catalogEntries_[fromRecId].caViewed_;
  catalogEntries_[toRecId].history_ = XPROGRAM_ID_ILLEGAL;
  catalogEntries_[toRecId].scheduleChanged_ = catalogEntries_[fromRecId].scheduleChanged_;
  catalogEntries_[toRecId].dummy_ = catalogEntries_[fromRecId].dummy_;
  catalogEntries_[toRecId].ippv_ = catalogEntries_[fromRecId].ippv_;
  catalogEntries_[toRecId].planner_history_ = catalogEntries_[fromRecId].planner_history_;
  catalogEntries_[toRecId].planner_purchases_ = catalogEntries_[fromRecId].planner_purchases_;
  catalogEntries_[toRecId].ca_entitled_ = catalogEntries_[fromRecId].ca_entitled_;
  catalogEntries_[toRecId].adultProgram_ = catalogEntries_[fromRecId].adultProgram_;
//////////////////////////////////////////////////////////////////////////
  catalogEntries_[toRecId].failure_reason_ = catalogEntries_[fromRecId].failure_reason_ ;
  catalogEntries_[toRecId].bookingType_ = catalogEntries_[fromRecId].bookingType_;
#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
  memset(catalogEntries_[toRecId].categories_, 0, sizeof(catalogEntries_[toRecId].categories_));
#endif
  catalogEntries_[toRecId].internalCategories_ = catalogEntries_[fromRecId].internalCategories_;
  catalogEntries_[toRecId].preRollTime_ = catalogEntries_[fromRecId].preRollTime_;
  catalogEntries_[toRecId].postRollTime_ = catalogEntries_[fromRecId].postRollTime_;
  catalogEntries_[toRecId].ucrid_ = catalogEntries_[fromRecId].ucrid_;
  catalogEntries_[toRecId].pseudoChannel_ = catalogEntries_[fromRecId].pseudoChannel_;
  //catalogEntries_[toRecId].serviceName_[]; //TBD check do we need it
  catalogEntries_[toRecId].priority_ = catalogEntries_[fromRecId].priority_;
  catalogEntries_[toRecId].clientId_ = catalogEntries_[fromRecId].clientId_;
  catalogEntries_[toRecId].winPrice_= catalogEntries_[fromRecId].winPrice_;
//  catalogEntries_[toRecId].scheduleInfoAvailable_ = catalogEntries_[fromRecId].scheduleInfoAvailable_;
//  catalogEntries_[toRecId].showItem_ = catalogEntries_[fromRecId].showItem_;
  catalogEntries_[toRecId].ppvHistoryLink_ = catalogEntries_[fromRecId].ppvHistoryLink_;
  catalogEntries_[toRecId].parentalStatus_ = catalogEntries_[fromRecId].parentalStatus_;
  catalogEntries_[toRecId].ffsSlot_ = INVALID_FFS_SLOT;
  memcpy(catalogEntries_[toRecId].channelName_, catalogEntries_[fromRecId].channelName_, sizeof(catalogEntries_[fromRecId].channelName_));
  memcpy(catalogEntries_[toRecId].privateData_, catalogEntries_[fromRecId].privateData_, sizeof(catalogEntries_[fromRecId].privateData_));

  catalogEntries_[toRecId].acquisitionRequired_ = catalogEntries_[fromRecId].acquisitionRequired_;

  return XSTATUS_OK;
}//CopyRecord

//---------------------------------------------------------------------------
// Class: tCatalogDBTable
// Method: RetrieveRecordIdFromBuffer
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
XSTATUS tCatalogDBTable::RetrieveRecordIdFromBuffer(unsigned short nvramSlot, unsigned char* buf, unsigned short* recordId)
{
  UNUSED_ARG(nvramSlot);
  
  unsigned long programId;
  memcpy(&programId, buf, CATALOG_ENTRY_PROGRAM_ID_SIZE);

  *recordId = (unsigned short)programId;

  return XSTATUS_OK;
}//RetrieveRecordIdFromBuffer


//---------------------------------------------------------------------------
// Class: tCatalogDBTable
// Method: FindOptionalDownload
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
unsigned short tCatalogDBTable::FindSoftwareDownload(bool optional)
{
  for(tArrayIndex i=0; i<CATALOG_TABLE_SIZE; i++)
  {
    if (!catalogEntries_[i].inUse_)
      continue;
    if (catalogEntries_[i].eventStatus_ != tInternalCatalogStates::SOFTWARE_DOWNLOAD_BOOKED)
      continue;
    if (!optional  || ((optional) && (catalogEntries_[i].bookingType_ & F_XBOOKING_TYPE_OPTIONAL)) )
      return (unsigned short)i;
  }

  return XPROGHANDLE_ILLEGAL;
}//FindOptionalDownload

//---------------------------------------------------------------------------
// Class: tCatalogDBTable
// Method: VerifyPPVSlot
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
bool tCatalogDBTable::VerifyPPVSlot(tRecord* record)
{
  unsigned char slotNumber = PSC_PURCHASE_TAG_INVALID;
  XSTATUS result = XSTATUS_OK;

  result = record->GetPropChar(E_XCATALOG_PROP_INTERNAL_PURCHASE_TAG, &slotNumber);
  if (result != XSTATUS_OK) 
  { 
    PSC_TRACE_INFO(("tCatalogEngine::VerifyPPVSlot GetPropChar E_XCATALOG_PROP_INTERNAL_PURCHASE_TAG failed"));
    return false; 
  }
  if (slotNumber >= PSC_DB_PURCHASE_ENTRIES)
  {
    PSC_TRACE_INFO(("tCatalogEngine::VerifyPPVSlot invalid slot number"));
    //return false;
  }

  bool return_value = false;
  for(tArrayIndex i=0; i<CATALOG_TABLE_SIZE; i++)
  {
    if (!catalogEntries_[i].ippv_)
      continue;
    if (catalogEntries_[i].uniqueId_ == record->UniqueId())
      continue;
    if ((catalogEntries_[i].purchaseTag_ == slotNumber) || (catalogEntries_[i].purchaseTag_ == PSC_PURCHASE_TAG_INVALID))
    {
      PSC_TRACE_INFO(("tCatalogEngine::VerifyPPVSlot DeleteRecord for slot_number %d", slotNumber))
      result = DeleteRecord((unsigned short)catalogEntries_[i].uniqueId_);
      PSC_TRACE_IF_ERROR(("tCatalogEngine::VerifyPPVSlot DeleteRecord for slot_number %d is failed", slotNumber), result)
      //if((result == XSTATUS_OK) && (catalogEntries_[i].purchaseTag_ == slotNumber))
        return_value = true;
    }
  }
  return return_value;
}//VerifyPPVSlot

//////////////////////////////////////////////////////////////////////////////
tCatalogEntry::tCatalogEntry()
:tRecordFields()
{
}

//---------------------------------------------------------------------------
// Class: tCatalogEntry
// Method: GetNvramBufferSize
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
unsigned short tCatalogEntry::GetNvramEntrySize() 
{
  return CATALOG_NVRAM_ENTRY_SIZE;
}//GetNvramBufferSize

//---------------------------------------------------------------------------
// Class: tCatalogEntry
// Method: LoadNvramBuffer
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
void tCatalogEntry::LoadNvramEntry(const unsigned char *buf) 
{
  unsigned char *pos = (unsigned char*)buf;

  memcpy(&uniqueId_, pos, CATALOG_ENTRY_PROGRAM_ID_SIZE);
  pos += CATALOG_ENTRY_PROGRAM_ID_SIZE;

  memcpy(&startTime_, pos, CATALOG_ENTRY_START_TIME_SIZE);
  pos += CATALOG_ENTRY_START_TIME_SIZE;

  memcpy(&duration_, pos, CATALOG_ENTRY_DURAION_SIZE);
  pos += CATALOG_ENTRY_DURAION_SIZE;

  memcpy(&caServData_, pos, CATALOG_ENTRY_CA_SERV_DATA_SIZE);
  pos += CATALOG_ENTRY_CA_SERV_DATA_SIZE;
  caDataLen_ = CATALOG_ENTRY_CA_SERV_DATA_SIZE;
  
  memcpy(&rating_, pos, CATALOG_ENTRY_RATING_SIZE);
  pos += CATALOG_ENTRY_RATING_SIZE;

  recurringStrategy_ = *pos;//1 byte field
  pos += CATALOG_ENTRY_RECURRING_STRATEGY_SIZE;

  signupEntryId_ = *pos;
  pos += CATALOG_ENTRY_SIGNUP_ENTRY_ID_SIZE;

  //LOCATOR_EVENT fields////////////////////////////////////////////////////
  memcpy(&locatorEvent_, pos, sizeof(XLOCATOR_EVENT));
  pos += sizeof(XLOCATOR_EVENT);

//  memcpy(&locatorEvent_.tag, pos, CATALOG_ENTRY_TAG_SIZE);
//  pos += CATALOG_ENTRY_TAG_SIZE;
//  
//  memcpy(&locatorEvent_.frequency_index, pos, CATALOG_ENTRY_FREQUENCY_INDEX_SIZE);
//  pos += CATALOG_ENTRY_FREQUENCY_INDEX_SIZE;
//  
//  memcpy(&locatorEvent_.network, pos, CATALOG_ENTRY_NETWORK_SIZE);
//  pos += CATALOG_ENTRY_NETWORK_SIZE;
//  
//  memcpy(&locatorEvent_.prog_object_id, pos, CATALOG_ENTRY_PROG_OBJECT_ID_SIZE);
//  pos += CATALOG_ENTRY_PROG_OBJECT_ID_SIZE;
//  
//  memcpy(&locatorEvent_.channel_object_id, pos, CATALOG_ENTRY_CHANNEL_ID_SIZE);
//  pos += CATALOG_ENTRY_CHANNEL_ID_SIZE;
//  
//  memcpy(&locatorEvent_.start_time, pos, CATALOG_ENTRY_LOCATOR_START_TIME_SIZE);
//  pos += CATALOG_ENTRY_LOCATOR_START_TIME_SIZE;
  /////////////////////////////////////////////////////////////////////////////

  memcpy(eventTitle_, pos, CATALOG_ENTRY_EVENT_TITLE_SIZE);
  pos += CATALOG_ENTRY_EVENT_TITLE_SIZE;

  eventStatus_ = *pos;
  pos += CATALOG_ENTRY_EVENT_STATUS_SIZE;

  unsigned short extEventStatus;
  memcpy(&extEventStatus, pos, CATALOG_ENTRY_EXT_EVENT_STATUS_SIZE);
  pos += CATALOG_ENTRY_EXT_EVENT_STATUS_SIZE;
////////////////////////////////////////////////////////////////////////  
  manualRecord_ =  X_IS_BIT_SET(extEventStatus, MANUAL_RECORD_BIT_OFFSET);
  caViewed_ = DOUBLE_BIT_VALUE(extEventStatus,CA_VIEW_BITS_OFFSET); 
  history_ = X_IS_BIT_SET(extEventStatus, HISTORY_BIT_OFFSET);
  scheduleChanged_ = X_IS_BIT_SET(extEventStatus, SCHEDULE_CHANGED_BIT_OFFSET);
  dummy_ = X_IS_BIT_SET(extEventStatus, DUMMY_BIT_OFFSET);
  ippv_ = X_IS_BIT_SET(extEventStatus, PPV_BIT_OFFSET);
  planner_purchases_ = X_IS_BIT_SET(extEventStatus, XPLANNER_FLAGS_SCHEDULER_PURCHASES_OFFSET);
  planner_history_ = X_IS_BIT_SET(extEventStatus, XPLANNER_FLAGS_SCHEDULE_HISTORY_OFFSET);
  ca_entitled_ = X_IS_BIT_SET(extEventStatus, CA_ENTITLED_OFFSET);
  adultProgram_ =  X_IS_BIT_SET(extEventStatus, ADULT_OFFSET);
//////////////////////////////////////////////////////////////////////


  if (ippv_)
  {
    //nvramSlot_ = PSC_DB_PURCHASE_ENTRIES + 1;
    bool viewed;
    unsigned short card_slot = PSC_PURCHASE_TAG_INVALID;
    XSTATUS result = tCatalogUtils::GetPPVInfo(caServData_, viewed, card_slot);
    PSC_TRACE_IF_ERROR(("tCatalogEntry::LoadNvramEntry tCatalogUtils::GetPPVInfo failed"),result)
    //if (result != XSTATUS_OK) card_slot = 0;  
    if (card_slot < PSC_DB_PURCHASE_ENTRIES)
      purchaseTag_ = (unsigned char)card_slot;
    else
      purchaseTag_ = PSC_PURCHASE_TAG_INVALID;
  }

  failure_reason_ = *pos;
  pos +=CATALOG_ENTRY_FAILURE_REASON_SIZE;

  memcpy(&bookingType_, pos, CATALOG_ENTRY_BOOKING_TYPE_SIZE);
  pos +=CATALOG_ENTRY_BOOKING_TYPE_SIZE;

  preRollTime_ = (*pos) * 60000;
  pos += CATALOG_ENTRY_PRE_ROLL_SIZE;
  postRollTime_ = (*pos) * 60000;
  pos += CATALOG_ENTRY_POST_ROLL_SIZE;

  memcpy(&ucrid_ , pos, CATALOG_ENTRY_UCRID_SIZE);
  pos += CATALOG_ENTRY_UCRID_SIZE;

  memcpy(&pseudoChannel_ , pos, CATALOG_ENTRY_PSEUDO_CHANNEL_SIZE);
  pos += CATALOG_ENTRY_PSEUDO_CHANNEL_SIZE;

  memcpy(&priority_, pos, CATALOG_ENTRY_PRIORITY_SIZE);
  pos += CATALOG_ENTRY_PRIORITY_SIZE;

  memcpy(&clientId_, pos, CATALOG_ENTRY_CLIENT_ID_SIZE);
  pos += CATALOG_ENTRY_CLIENT_ID_SIZE;
   
  memcpy(&winPrice_, pos, CATALOG_ENTRY_WIN_PRICE_SIZE);
  pos += CATALOG_ENTRY_WIN_PRICE_SIZE;

  ppvHistoryLink_ = XPROGRAM_ID_ILLEGAL;

  memcpy(&parentalStatus_, pos, CATALOG_ENTRY_PARENTAL_STATUS_SIZE);
  pos += CATALOG_ENTRY_PARENTAL_STATUS_SIZE;
  ffsSlot_ = *pos;
  pos +=CATALOG_ENTRY_FFS_SLOT_SIZE;
  memcpy(&privateData_, pos, CATALOG_ENTRY_PRIVATE_DATA_SIZE);
  pos += CATALOG_ENTRY_PRIVATE_DATA_SIZE;

#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
#ifndef USE_FFS
  memcpy(episodeTitle_, pos, CATALOG_ENTRY_EPISODE_TITLE_SIZE);
  pos += CATALOG_ENTRY_EPISODE_TITLE_SIZE;

  memcpy(eventDescription_, pos, CATALOG_ENTRY_EVENT_DESCRIPTION_SIZE);
  pos += CATALOG_ENTRY_EVENT_DESCRIPTION_SIZE;

  memcpy(categories_, pos, CATALOG_ENTRY_CATEGORIES_SIZE);
  pos += CATALOG_ENTRY_CATEGORIES_SIZE;

  memcpy(channelName_, pos, CATALOG_ENTRY_CHANNEL_NAME_SIZE);
  pos += CATALOG_ENTRY_CHANNEL_NAME_SIZE;
#endif
#endif
  
  if ((pos - buf) != CATALOG_NVRAM_ENTRY_SIZE)
    PSC_TRACE_FATAL(("tCatalogEntry::LoadNvramEntry: loading and parsing of data failed"));

}//LoadNvramBuffer

//---------------------------------------------------------------------------
// Class: tCatalogEntry
// Method: StoreNvramBuffer
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
void tCatalogEntry::StoreNvramEntry(unsigned char *buf)
{
  unsigned char *pos = buf;
  
  // TBD - implement
  memset(buf, 0, GetNvramEntrySize());

  memcpy(pos, &uniqueId_, CATALOG_ENTRY_PROGRAM_ID_SIZE);
  pos += CATALOG_ENTRY_PROGRAM_ID_SIZE;

  memcpy(pos, &startTime_, CATALOG_ENTRY_START_TIME_SIZE);
  pos += CATALOG_ENTRY_START_TIME_SIZE;

  memcpy(pos, &duration_, CATALOG_ENTRY_DURAION_SIZE);
  pos += CATALOG_ENTRY_DURAION_SIZE;

  memcpy(pos, &caServData_, CATALOG_ENTRY_CA_SERV_DATA_SIZE);
  pos += CATALOG_ENTRY_CA_SERV_DATA_SIZE;
  caDataLen_ = CATALOG_ENTRY_CA_SERV_DATA_SIZE;

  memcpy(pos, &rating_, CATALOG_ENTRY_RATING_SIZE);
  pos += CATALOG_ENTRY_RATING_SIZE;

  *pos = recurringStrategy_;//1 byte field
  pos += CATALOG_ENTRY_RECURRING_STRATEGY_SIZE;

  memcpy(pos, &signupEntryId_, CATALOG_ENTRY_SIGNUP_ENTRY_ID_SIZE);
  pos += CATALOG_ENTRY_SIGNUP_ENTRY_ID_SIZE;

  //LOCATOR_EVENT fields////////////////////////////////////////////////////
  memcpy(pos, &locatorEvent_,sizeof(XLOCATOR_EVENT));
  pos += sizeof(XLOCATOR_EVENT);
//  memcpy(pos, &locatorEvent_.tag, CATALOG_ENTRY_TAG_SIZE);
//  pos += CATALOG_ENTRY_TAG_SIZE;
//  
//  memcpy(pos, &locatorEvent_.frequency_index, CATALOG_ENTRY_FREQUENCY_INDEX_SIZE);
//  pos += CATALOG_ENTRY_FREQUENCY_INDEX_SIZE;
//  
//  memcpy(pos, &locatorEvent_.network, CATALOG_ENTRY_NETWORK_SIZE);
//  pos += CATALOG_ENTRY_NETWORK_SIZE;
//  
//  memcpy(pos, &locatorEvent_.prog_object_id, CATALOG_ENTRY_PROG_OBJECT_ID_SIZE);
//  pos += CATALOG_ENTRY_PROG_OBJECT_ID_SIZE;
//  
//  memcpy(pos, &locatorEvent_.channel_object_id, CATALOG_ENTRY_CHANNEL_ID_SIZE);
//  pos += CATALOG_ENTRY_CHANNEL_ID_SIZE;
//  
//  memcpy(pos, &locatorEvent_.start_time, CATALOG_ENTRY_LOCATOR_START_TIME_SIZE);
//  pos += CATALOG_ENTRY_LOCATOR_START_TIME_SIZE;
  ///////////////////////////////////////////////////////////////////////////////
  
  memcpy(pos, eventTitle_, CATALOG_ENTRY_EVENT_TITLE_SIZE);
  pos += CATALOG_ENTRY_EVENT_TITLE_SIZE;

  *pos = eventStatus_;
  pos += CATALOG_ENTRY_EVENT_STATUS_SIZE;

  unsigned short extEventStatus = 0;

  extEventStatus |= SET_BIT_VALUE(manualRecord_, MANUAL_RECORD_BIT_OFFSET);
  extEventStatus |= SET_DOUBLE_BIT_VALUE(caViewed_, CA_VIEW_BITS_OFFSET);
  extEventStatus |= SET_BIT_VALUE(history_, HISTORY_BIT_OFFSET);
  extEventStatus |= SET_BIT_VALUE(scheduleChanged_, SCHEDULE_CHANGED_BIT_OFFSET);
  extEventStatus |= SET_BIT_VALUE(dummy_, DUMMY_BIT_OFFSET);
  extEventStatus |= SET_BIT_VALUE(ippv_, PPV_BIT_OFFSET);
  extEventStatus |= SET_BIT_VALUE(planner_purchases_, XPLANNER_FLAGS_SCHEDULER_PURCHASES_OFFSET);
  extEventStatus |= SET_BIT_VALUE(planner_history_, XPLANNER_FLAGS_SCHEDULE_HISTORY_OFFSET);
  extEventStatus |= SET_BIT_VALUE(ca_entitled_, CA_ENTITLED_OFFSET);
  extEventStatus |= SET_BIT_VALUE(adultProgram_, ADULT_OFFSET);
  
  memcpy(pos, &extEventStatus, CATALOG_ENTRY_EXT_EVENT_STATUS_SIZE);
  pos += CATALOG_ENTRY_EXT_EVENT_STATUS_SIZE;

  *pos = failure_reason_;
  pos +=CATALOG_ENTRY_FAILURE_REASON_SIZE;

  memcpy(pos, &bookingType_, CATALOG_ENTRY_BOOKING_TYPE_SIZE);
  pos += CATALOG_ENTRY_BOOKING_TYPE_SIZE;

  *pos = (unsigned char)(preRollTime_ / 60000);
  pos += CATALOG_ENTRY_PRE_ROLL_SIZE;
  *pos = (unsigned char)(postRollTime_ / 60000);
  pos += CATALOG_ENTRY_POST_ROLL_SIZE;

  memcpy(pos, &ucrid_, CATALOG_ENTRY_UCRID_SIZE);
  pos += CATALOG_ENTRY_UCRID_SIZE;

  memcpy(pos, &pseudoChannel_, CATALOG_ENTRY_PSEUDO_CHANNEL_SIZE);
  pos += CATALOG_ENTRY_PSEUDO_CHANNEL_SIZE;
  
  memcpy(pos, &priority_, CATALOG_ENTRY_PRIORITY_SIZE);
  pos += CATALOG_ENTRY_PRIORITY_SIZE;
  
  memcpy(pos, &clientId_, CATALOG_ENTRY_CLIENT_ID_SIZE);
  pos += CATALOG_ENTRY_CLIENT_ID_SIZE;
   
  memcpy(pos, &winPrice_, CATALOG_ENTRY_WIN_PRICE_SIZE);
  pos += CATALOG_ENTRY_WIN_PRICE_SIZE;

  memcpy(pos, &parentalStatus_, CATALOG_ENTRY_PARENTAL_STATUS_SIZE);
  pos += CATALOG_ENTRY_PARENTAL_STATUS_SIZE;
  *pos = ffsSlot_;
  pos +=CATALOG_ENTRY_FFS_SLOT_SIZE;
  memcpy(pos, privateData_, CATALOG_ENTRY_PRIVATE_DATA_SIZE);
  pos += CATALOG_ENTRY_PRIVATE_DATA_SIZE;
#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
#ifndef USE_FFS
  memcpy(pos, episodeTitle_, CATALOG_ENTRY_EPISODE_TITLE_SIZE);
  pos += CATALOG_ENTRY_EPISODE_TITLE_SIZE;
  
  memcpy(pos, eventDescription_, CATALOG_ENTRY_EVENT_DESCRIPTION_SIZE);
  pos += CATALOG_ENTRY_EVENT_DESCRIPTION_SIZE;

  memcpy(pos, categories_, CATALOG_ENTRY_CATEGORIES_SIZE);
  pos += CATALOG_ENTRY_CATEGORIES_SIZE;

  memcpy(pos, channelName_, CATALOG_ENTRY_CHANNEL_NAME_SIZE);
  pos += CATALOG_ENTRY_CHANNEL_NAME_SIZE;
#endif


  if ((pos - buf) != CATALOG_NVRAM_ENTRY_SIZE)
    PSC_TRACE_FATAL(("tCatalogEntry::StoreNvramEntry access violation - we are over reserved NVRAM space"));
#endif
}//StoreNvramBuffer


//---------------------------------------------------------------------------
// Class: tCatalogEntry
// Method: GetFlashEntrySize
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
unsigned short tCatalogEntry::GetFlashEntrySize()
{
#ifdef USE_FFS
  return CATALOG_FLASH_ENTRY_SIZE;
#else
 return 0 ;
#endif
}//GetFlashEntrySize

//---------------------------------------------------------------------------
// Class: tCatalogEntry
// Method: LoadFlashEntry
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
void tCatalogEntry::LoadFlashEntry(const unsigned char *buf)
{
#ifdef USE_FFS
  unsigned char *pos = (unsigned char*)buf;

  memcpy(episodeTitle_, pos, CATALOG_ENTRY_EPISODE_TITLE_SIZE);
  pos += CATALOG_ENTRY_EPISODE_TITLE_SIZE;

  memcpy(eventDescription_, pos, CATALOG_ENTRY_EVENT_DESCRIPTION_SIZE);
  pos += CATALOG_ENTRY_EVENT_DESCRIPTION_SIZE;

  memcpy(categories_, pos, CATALOG_ENTRY_CATEGORIES_SIZE);
  pos += CATALOG_ENTRY_CATEGORIES_SIZE;

  memcpy(channelName_, pos, CATALOG_ENTRY_CHANNEL_NAME_SIZE);
  pos += CATALOG_ENTRY_CHANNEL_NAME_SIZE;

  if ((pos - buf) != CATALOG_FLASH_ENTRY_SIZE)
    PSC_TRACE_FATAL(("tCatalogEntry::LoadFlashEntry: loading and parsing of data failed"));
  #endif
}//LoadFlashEntry

//---------------------------------------------------------------------------
// Class: tCatalogEntry
// Method: StoreFlashEntry
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
void tCatalogEntry::StoreFlashEntry(unsigned char *buf)
{
#ifdef USE_FFS
  unsigned char *pos = buf;

  memcpy(pos, episodeTitle_, CATALOG_ENTRY_EPISODE_TITLE_SIZE);
  pos += CATALOG_ENTRY_EPISODE_TITLE_SIZE;
  
  memcpy(pos, eventDescription_, CATALOG_ENTRY_EVENT_DESCRIPTION_SIZE);
  pos += CATALOG_ENTRY_EVENT_DESCRIPTION_SIZE;

  memcpy(pos, categories_, CATALOG_ENTRY_CATEGORIES_SIZE);
  pos += CATALOG_ENTRY_CATEGORIES_SIZE;

  memcpy(pos, channelName_, CATALOG_ENTRY_CHANNEL_NAME_SIZE);
  pos += CATALOG_ENTRY_CHANNEL_NAME_SIZE;

  if ((pos - buf) != CATALOG_FLASH_ENTRY_SIZE)
    PSC_TRACE_FATAL(("tCatalogEntry::StoreFlashEntry access violation - we are over reserved NVRAM space"));
#endif
}//StoreFlashEntry
