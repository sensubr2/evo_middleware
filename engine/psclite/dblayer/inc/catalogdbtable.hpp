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
*  File Name           :  CatalogDbTable.hpp
*  Author              :  mrochkin
*  Originated          :  2005/03/20 15:02:41 GMT
*
******************************************************************************/

#ifndef CATALOG_DB_TABLE_HPP_
#define CATALOG_DB_TABLE_HPP_

extern "C" 
{
#include <xtvtypes.h>
#include <tv_core.h>
#include <xtv1_037.h>
}

#include "dbrecord.hpp"
#include "dbtable.hpp"
#include "nvramdb.hpp"

#ifdef METRO
#define MW_MAX_CATEGORIES (16)
#define MW_CATEGORY_SIZE (2)
#define MW_CAT_DATA_OFFSET (2)
#define MW_MAX_CATEGORY_DATA (MW_CAT_DATA_OFFSET+(MW_CATEGORY_SIZE*MW_MAX_CATEGORIES))
#endif


#define CATALOG_ENTRY_PROGRAM_ID_SIZE           4
#define CATALOG_ENTRY_START_TIME_SIZE           4
#define CATALOG_ENTRY_DURAION_SIZE              4
#define CATALOG_ENTRY_CA_SERV_DATA_SIZE         XCA_SERV_DATA_MAX_LEN

#define CATALOG_ENTRY_RATING_SIZE               4
#define CATALOG_ENTRY_RECURRING_STRATEGY_SIZE   1
#define CATALOG_ENTRY_SIGNUP_ENTRY_ID_SIZE      1
//LOCATOR_EVENT sizes
#define CATALOG_ENTRY_TAG_SIZE                  1
#define CATALOG_ENTRY_FREQUENCY_INDEX_SIZE      1
#define CATALOG_ENTRY_NETWORK_SIZE              2
#define CATALOG_ENTRY_PROG_OBJECT_ID_SIZE       4
#define CATALOG_ENTRY_CHANNEL_ID_SIZE           4
#define CATALOG_ENTRY_LOCATOR_START_TIME_SIZE   4

#define CATALOG_ENTRY_EVENT_TITLE_SIZE          MW_MAX_EVENT_NAME
#define CATALOG_ENTRY_EPISODE_TITLE_SIZE        MW_MAX_EVENT_NAME
#define CATALOG_ENTRY_EVENT_DESCRIPTION_SIZE    MW_MAX_EVENT_SYNOPSIS//10//temporary compression of NVRAM size Defect - 64787 - Assigned - IRD - DirecTV A3 H20//MW_MAX_EVENT_SYNOPSIS

#define CATALOG_ENTRY_EVENT_STATUS_SIZE         1
#define CATALOG_ENTRY_EXT_EVENT_STATUS_SIZE     2
#define CATALOG_ENTRY_FAILURE_REASON_SIZE       1
#define CATALOG_ENTRY_BOOKING_TYPE_SIZE         2
#ifdef METRO
#define CATALOG_ENTRY_CATEGORIES_SIZE           MW_MAX_CATEGORY_DATA
#endif
#define CATALOG_ENTRY_PRE_ROLL_SIZE             1
#define CATALOG_ENTRY_POST_ROLL_SIZE            1
#define CATALOG_ENTRY_UCRID_SIZE                2
#define CATALOG_ENTRY_PSEUDO_CHANNEL_SIZE       4
//#define CATALOG_ENTRY_SERICE_NAME_SIZE        ???
#define CATALOG_ENTRY_WIN_PRICE_SIZE            4
#define CATALOG_ENTRY_PRIORITY_SIZE             4
#define CATALOG_ENTRY_CLIENT_ID_SIZE            4
#define CATALOG_ENTRY_PARENTAL_STATUS_SIZE      1
#define CATALOG_ENTRY_FFS_SLOT_SIZE             1
#define CATALOG_ENTRY_CHANNEL_NAME_SIZE         MW_MAX_EVENT_NAME
#define CATALOG_ENTRY_PRIVATE_DATA_SIZE         15

//Size of the catalog table
#define CATALOG_TABLE_SIZE  PSC_DB_NVRAM_ENTRIES

//Number of cursors for catalog table
#define CATALOG_CURSORS_NUMBER   15

typedef enum {
  E_XCATALOG_PROP_DUMMY = E_XCATALOG_PROP_TEMP,//bool - is item dummy (currently no usage)
  E_XCATALOG_PROP_INTERNAL_PURCHASE_TAG = E_XCATALOG_PROP_LAST + 1, //char - smart_card slot number
  E_XCATALOG_PROP_SLOT_NUMBER,//char - actual NVRAM slot number 
  E_XCATALOG_PROP_PPV_HISTORY_LINK, //long  - XPROGRAM_ID of history linked item for PPV
  E_XCATALOG_PROP_INTERNAL_CA_VIEWED,//char is item VIEWED (VIEWED=0000 NOT_VIEWED=0001 NOT_VIEWED_FINAL=0010)
  E_XCATALOG_PROP_HISTORY,//bool is history flag switched on
  E_XCATALOG_PROP_SIGNUP_ENTRY_ID,
  E_XCATALOG_PROP_SEMS_HANDLE,//SEMS handle
  E_XCATALOG_PROP_INTERNAL_STATUS, //internal status value
  E_XCATALOG_PROP_FFS_SLOT,//ffs slot reference
  E_XCATALOG_PROP_PLANNER_PURCHASES,
  E_XCATALOG_PROP_PLANNER_HISTORY,
  E_XCATALOG_PROP_TEMPORARY,
  E_XCATALOG_PROP_INTERNAL_LAST
}tInternalCatalogProperties;

// TBD - increase if needed for proprietary properties
#define CATALOG_LOOKUP_TABLE_SIZE  E_XCATALOG_PROP_INTERNAL_LAST

// -----------------------------------------------------------------------
// Class name:  tCatalogEntry
// Description: This struct will include all properties of the catalog entry
// Base class:  tRecordFields
// Note:   the list of changes must be done in case of adding or changing
//         catalog entry fields
//   1. tCatalogDBTable::CreateRecord
//   2. tCatalogDBTable::CopyProperty
//   3. tCatalogDBTable::Init (CAT_ADD macro)
//   4. tCatalogEntry::LoadNvramEntry
//   5. tCatalogEntry::StoreNvramEntry
// -----------------------------------------------------------------------
class tCatalogEntry : public tRecordFields 
{
public:
  // NVRAM fields
  unsigned long   startTime_;
  unsigned long   duration_;
  unsigned char   caServData_[XCA_SERV_DATA_MAX_LEN];
  unsigned char   caDataLen_;

  unsigned char   purchaseTag_;//RAM
  
  unsigned long   rating_;
  unsigned char   recurringStrategy_;
  unsigned char   signupEntryId_;
  XLOCATOR_EVENT  locatorEvent_;
  char            eventTitle_[MW_MAX_EVENT_NAME];
  char            episodeTitle_[MW_MAX_EVENT_NAME];
  char            eventDescription_[MW_MAX_EVENT_SYNOPSIS];
//char            priceString_[];
  unsigned char   eventStatus_;
//ext_event_status  (2 bytes)/////////
  bool            manualRecord_;
  char            caViewed_; //2 bits - VIEWED, NOT_VIEWED,NOT_VIEWED_FINAL
  bool            history_;
  bool            scheduleChanged_;
  bool            dummy_;
  bool            ippv_;
  bool            planner_history_;
  bool            planner_purchases_;
  bool            ca_entitled_;
  bool            adultProgram_;
  bool            reccuring_;
  bool            series_;
  bool            find_;
  bool            optional_;
///////////////////////////////////////
  unsigned char   failure_reason_;
  unsigned short  bookingType_;
  #ifdef METRO
  unsigned char   categories_[MW_MAX_CATEGORY_DATA];
  #endif
  unsigned char   internalCategories_;
//pre\post roll
  unsigned long   preRollTime_;
  unsigned long   postRollTime_;

  unsigned short  ucrid_;
  unsigned long   pseudoChannel_;
//unsigned char   serviceName_[]; //TBD check do we need it
  unsigned long   priority_;
  unsigned long   clientId_;
  unsigned long   winPrice_;
  
  bool scheduleInfoAvailable_;//RAM
//  bool showItem_;//RAM
  unsigned long ppvHistoryLink_;
  
  unsigned long semsHandle_; //RAM

  unsigned char parentalStatus_;
  unsigned char channelName_[MW_MAX_EVENT_NAME];

  unsigned char privateData_[CATALOG_ENTRY_PRIVATE_DATA_SIZE];

  virtual unsigned short GetNvramEntrySize();
  virtual void LoadNvramEntry(const unsigned char *buf);
  virtual void StoreNvramEntry(unsigned char *buf);

  virtual unsigned short GetFlashEntrySize();
  virtual void LoadFlashEntry(const unsigned char *buf);
  virtual void StoreFlashEntry(unsigned char *buf); 


  tCatalogEntry();
};


typedef enum {
  E_CATALOG_SORT_BY_TIMER_TIME = E_XSORT_LAST + 1,//sorted by nearest required timer
  E_CATALOG_SORT_BY_DURATION,//sorted by duration
  E_CATALOG_SORT_SEMS_HANDLE, //sort by sems handle
  E_CATALOG_SORT_BY_LAST_DIGIT_OF_START_TIME, //for test purposes only
  E_CATALOG_SORT_INTERNAL_NUMBER
} tCatalogSorter;

typedef enum {
  E_CATALOG_FILTER_TIMER_NEEDED = E_XFILTER_LAST + 1, //items required timer
  E_CATALOG_FILTER_NON_EXPLICIT, //only non-explicit items
  E_CATALOG_FILTER_TODO_NON_PPV, //items appeared in TODO - PPV doesn't included
  E_XFILTER_TEMPORARY_ITEM, //temporary (new not synchronized) items
  E_CATALOG_FILTER_SEMS_MONITOR_ON, //All items that are being monitored by SEMS 
  E_CATALOG_FILTER_NEED_SEMS_MONITORING, //All items that needs sems monitoring
  E_CATALOG_FILTER_DURATION_LESS_THAN_5, //for test purposes only
  E_CATALOG_CHANNEL_OBJECT_ID, //for PSC_NotifyCOIDChange callback implementation
  E_CATALOG_FILTER_INTERNAL_NUMBER  
} tCatalogFilter;

typedef enum {
  E_CONFLICT_FILTER_TUNER_BOOKING = E_CATALOG_FILTER_INTERNAL_NUMBER + 1,
  E_CONFLICT_FILTER_TUNER_IMMEDIATE,
  E_CONFLICT_FILTER_TUNER_BOOKING_HIGHER_PRIORITY,
  E_CONFLICT_FILTER_TUNER_UNEXPECTED_REMINDER_PERIOD,
  E_CONFLICT_FILTER_INTERNAL_NUMBER
} tConflictFilter;

typedef enum {
  E_XSORT_TUNER_PRIORITY_HIGH = E_CATALOG_SORT_INTERNAL_NUMBER + 1,
  E_CONFLICT_SORT_INTERNAL_NUMBER
} tConflictSorter;

typedef enum {
  E_XCONFLICT_TYPE_TUNER_UNEXPECTED_REMINDER_PERIOD = E_XCONFLICT_TYPE_LAST + 1,
  E_XCONFLICT_TYPE_INTERNAL_NUMBER
} tConflictType;


// -----------------------------------------------------------------------
// Class name: tCatalogDBTable
// Description: 
// Base class: tTable
// -----------------------------------------------------------------------
class tCatalogDBTable : public tTable 
{
public:
  tCatalogDBTable();
  void Init();
  static tCatalogDBTable *Instance();

  tSorterFunc GetSorter(int num);
  tFilterFunc GetFilter(int num);

  tPropertyLookupTable *GetLookupTable() {return &catalogLookupTable_;};

  XSTATUS CreateRecord(unsigned short *recId);
  XSTATUS CopyRecord(unsigned short fromRecId, unsigned short toRecId);
  
  unsigned short FindSoftwareDownload(bool optional = true);
  bool VerifyPPVSlot(tRecord* record);
protected:
  // Looks for NVRAM slot for a record
  //virtual unsigned short GetRecordNvramSlot(tArrayIndex recId, unsigned short *slot);
  virtual XSTATUS GetRecordFFSSlot(tArrayIndex recId, unsigned short *slot);
  virtual XSTATUS RetrieveRecordIdFromBuffer(unsigned short nvramSlot, unsigned char* buf, unsigned short* recordId);
  
private:
  // cursors for catalog table
  tCursor catalogCursors_[CATALOG_CURSORS_NUMBER];

  //indices for catalog table
  tIndex catalogIndices_[CATALOG_CURSORS_NUMBER];
  
  struct tIndexMem {
    tArrayIndex sortedIndices_[CATALOG_TABLE_SIZE];
    tArrayIndex reverseMap_[CATALOG_TABLE_SIZE];
  };

  //memory for catalog indices
  tIndexMem catalogIndexMem_[CATALOG_CURSORS_NUMBER];
    
  // records for catalog table 
  tRecord catalogRecords_[CATALOG_TABLE_SIZE];
  
  // Lookup table for catalog records 
  tLookupItem  catalogLookupItems_[CATALOG_LOOKUP_TABLE_SIZE];
  tPropertyLookupTable catalogLookupTable_;
  
  tCatalogEntry catalogEntries_[CATALOG_TABLE_SIZE];
};//tCatalogDBTable

#endif
