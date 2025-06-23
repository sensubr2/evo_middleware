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
*  File Name           :  DBTable.cpp
*  Author              :  mrochkin
*  Originated          :  2005/03/30 11:32:59 GMT
*
******************************************************************************/

#include <stdio.h>
#include <string.h>
#include <time.h>

extern "C" {  
#include "type.h"
/*#include "xtype.h"*/
#include "xtvtypes.h"
#include "tv_core.h"
#include "apitype.h"
#include "apiinit.h"
#include "apinvram.h"  
#include "debuglog.h"
#include "dbgtracecwrapper.h"
}

#include "nvramdb.hpp"
#include "nonvolatiledb.hpp"
#include "dbrecord.hpp"
#include "dbindex.hpp"
#include "dbtable.hpp"

COMPONENT_TYPE(TRACE_DB)

//---------------------------------------------------------------------------
// Class:     tTable
// Method:    Init
// Purpose:   Initializes constant references of data members. Called   
//            internally only and only once
// Arguments: IN recArray - array of records for this table
//               tableSize - size of the records array
//               cursors - array with cursors that will serve as a pool
//               cursorNum - number of cursors in the pool
//               table - the underlying NVRAM table
// Returns:
//---------------------------------------------------------------------------
void tTable::Init(tRecord *recArray, tArrayIndex tableSize, 
                  tCursor *cursors, tArrayIndex cursorNum, tNvramTable *table, tNonVolatileTable* fTable)
{
  records_ = recArray;
  tableSize_ = tableSize;
  cursors_ = cursors;
  cursorsNum_ = cursorNum;

  nvramTable_ = table;
  ffsTable_ = fTable;
#ifndef USE_FFS
  ffsTable_ = (tNonVolatileTable *)NULL;
#endif

  uniqueCounter_ = 1;
}

//---------------------------------------------------------------------------
// Class:     tTable
// Method:    LoadData
// Purpose:   Loads data from NVRAM. The method is called as part 
//            of the initialization
// Arguments:
// Returns:   XSTATUS_OK if succeeded, XSTATUS_ERROR otherwise
//---------------------------------------------------------------------------
XSTATUS tTable::LoadData()
{
#if 0
  PSC_TRACE_INFO(("tTable: LoadData call"))

  unsigned short nvramSlot;
  unsigned short ffsSlot;
  tRecord *record;
  unsigned char buf[MAX_ENTRY_SIZE];
  XSTATUS result = XSTATUS_OK;
  
  if (nvramTable_ == NULL)
    return XSTATUS_ERROR;

  /* Attempt to get the first active NVRAM entry */
  if (nvramTable_->GetFirstActiveEntry(&nvramSlot) == XSTATUS_OK)
  {
    /* Add the entry and iterate through all remaining active entries */
    do    
    {
      if (XSTATUS_OK == nvramTable_->ReadEntry(nvramSlot, buf, records_[0].GetNvramEntrySize()))
      {
        unsigned short recordId;
        result = RetrieveRecordIdFromBuffer(nvramSlot, buf, &recordId);
        if ((result != XSTATUS_OK) || (recordId >= tableSize_))
        {
          PSC_TRACE_WARNING(("tTable: RetrieveRecordIdFromBuffer failed"))
          nvramTable_->CleanEntry(nvramSlot);
          continue;
        }
        record = &records_[recordId];
        record->LoadNvramEntry(buf);
        record->InUse(true);
        record->Slot((unsigned char)nvramSlot);
        //ffs slot initialized by LoadNvramEntry
        ffsSlot = record->FFSSlot();
        if (ffsSlot != INVALID_FFS_SLOT)
        {
          result = ffsTable_->ReadEntry(ffsSlot, buf, record->GetFlashEntrySize());
          PSC_TRACE_IF_ERROR(("!!!!!!!!!!!!!!!tTable::LoadData read FFS slot #%d failed", ffsSlot), result)
          record->LoadFlashEntry(buf);
        }

        record->RequiresUpdate(false);
        record->Status(E_RECORD_STATUS_SYNCHRONIZED);
      }
    }while(nvramTable_->GetNextActiveEntry(nvramSlot, &nvramSlot) == XSTATUS_OK);    
  }
#endif
  return XSTATUS_OK;
}//LoadData

//---------------------------------------------------------------------------
// Class:     tTable
// Method:    GetValidatedRecord
// Purpose:   Retrives pointer to record. First checks if the cursor is opened
//            and the record belogns to that cursor
// Arguments: IN cursorId - id of cursor to check
//               recordId - id of record to look for
// Returns:   Pointer to record if all validation succeeds
//            NULL - otherwise
//---------------------------------------------------------------------------
tRecord* tTable::GetValidatedRecord(unsigned short cursorId, unsigned short recordId)
{
#if 0
  tIndex* index = GetIndex(cursorId);
  if (!index) 
  {
    PSC_TRACE_ERROR(("tTable::GetValidateRecord: GetIndex for cursor %d failed", cursorId));
    return NULL;
  }
  
  if (!index->IsRecordIncluded(recordId)) 
  {
    PSC_TRACE_ERROR(("tTable::GetValidateRecord recordId %d is not in cursor %d", recordId, cursorId))
    return NULL;
  }

  return GetRecord(recordId);
  #endif
  return (tRecord*)NULL;
}//GetValidatedRecord


//---------------------------------------------------------------------------
// Class:     tTable
// Method:    CreateRecord
// Purpose:   Creates new record entry. Reference to created record
//            can be then accessed using GetRecord method 
// Arguments: OUT recId - the id of allocated record
// Returns:   XSTATUS_OK if the record is successfully allocated
//            XSTATUS_ERROR if there is no free space in the table
//---------------------------------------------------------------------------
XSTATUS tTable::CreateRecord(unsigned short *recId) 
{
 PSC_DEBUG_DBG(("CreateRecord : tableSize_ = %d",tableSize_));
  for (tArrayIndex i=0; i<tableSize_; i++) 
  {
  PSC_DEBUG_DBG(("CreateRecord : tableSize_ = %d, i = %d",tableSize_,i));
    if (!records_[i].InUse()) 
    {
      records_[i].InUse(true);
      records_[i].Status(E_RECORD_STATUS_TEMPORARY);
      uniqueCounter_++;
      if (!uniqueCounter_) uniqueCounter_++;
#ifdef ENABLE_LP64_SUPPORT
      records_[i].UniqueId(tRecordUniqueId((uniqueCounter_ << 16) + i));
#else
      records_[i].UniqueId((uniqueCounter_ << 16) + i);
#endif /*ENABLE_LP64_SUPPORT*/
      *recId = i;

      return XSTATUS_OK;
    }
  }
  
  PSC_TRACE_RETURN_ERROR(("tTable: ERROR - can't allocate new record"), XSTATUS_ERROR);
}//CreateRecord

//---------------------------------------------------------------------------
// Class:     tTable
// Method:    CreateCursor
// Purpose:   Creates cursor. Reference to the cursor method can be      
//            accessed using GetCursor() method. The cursor must be      
//            then opened using Open method
// Arguments: OUT - cursor_id - allocated cursor id 
// Returns:   XSTATUS_OK in success, XSTATUS_ERROR if no more cursors 
//---------------------------------------------------------------------------
XSTATUS tTable::CreateCursor(unsigned short *cursorId, const char* name)
{
#if 0
  for (int i=0; i<cursorsNum_; i++) 
  {
    if (!cursors_[i].InUse()) 
    {
      if (name)
        strncpy(cursors_[i].name_, name, MAX_INDEX_NAME_LENGTH);
      else
        cursors_[i].name_[0] = '\0';

      cursors_[i].InUse(true);
      *cursorId = i+1;
      PSC_TRACE_INFO(("tTable: New index %s is created. Id %d", cursors_[i].name_, i))
      return XSTATUS_OK;
    }
  }

  PSC_TRACE_RETURN_ERROR(("tTable: can't allocate new cursor %s", name), XSTATUS_ERROR);
#endif
return XSTATUS_OK;
}//CreateCursor

//---------------------------------------------------------------------------
// Class:     tTable
// Method:    DeleteRecord
// Purpose:   Deletes record from the table. Updates all indices
// Arguments: IN recId - number of record to delete
// Returns:   XSTATUS_OK if success, XSTATUS_ERROR otherwise 
//---------------------------------------------------------------------------
XSTATUS tTable::DeleteRecord(unsigned short recId)
{
#if 0
  tRecord *rec = GetRecord(recId);

  if (!rec || !rec->InUse())
    return XSTATUS_ERROR;

  XSTATUS status = XSTATUS_OK;
  if (rec->Status() != E_RECORD_STATUS_TEMPORARY && nvramTable_ != NULL)
  {
    status = nvramTable_->CleanEntry(rec->Slot());
  }
  if (ffsTable_ != NULL && rec->FFSSlot()!= INVALID_FFS_SLOT)
  {
    status = ffsTable_->CleanEntry(rec->FFSSlot());
  }
  status |= rec->Clean();
  status |= UpdateAllIndexes((tArrayIndex)recId);
  PSC_TRACE_IF_ERROR_RETURN(("tTable::DeleteRecord: Clean record or Update of indexes failed"), status)
 
  PSC_TRACE_INFO(("tTable: Item %d has been removed", recId))
  #endif
  return XSTATUS_OK;
}//DeleteRecord

//---------------------------------------------------------------------------
// Class:     tTable
// Method:    CloseCursor
// Purpose:   Closes cursor. References to corresponding tCursor and      
//            tIndex objects can not be used after this call
// Arguments: IN cursor_id - id of the cursor to close 
// Returns:   XSTATUS_OK in success, XSTATUS_ERROR - otherwise
//---------------------------------------------------------------------------
XSTATUS tTable::CloseCursor(unsigned short cursorId)
{
#if 0
  cursorId--;
  if (cursorId < cursorsNum_) 
  {
    return cursors_[cursorId].Close();
  }

  PSC_TRACE_WARNING(("tTable::CloseCursor: invalid cursor_id %d", cursorId));
  #endif
  return XSTATUS_OK;
}//CloseCursor


//---------------------------------------------------------------------------
// Class: tTable
// Method: GetCursor
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
tCursor* tTable::GetCursor(unsigned short cursorId, bool checkOpen) 
{
#if 0 
  tCursor* cursor = 0;
  cursorId--;
  cursor = (cursorId < cursorsNum_) ? &cursors_[cursorId] : 0;
  if( !checkOpen  || (cursor && cursor->IsOpen()) )
    return cursor;
  else
    return 0;
  #endif
  return 0;
}//GetCursor

//---------------------------------------------------------------------------
// Class: tTable
// Method: GetCursorId
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
unsigned short tTable::GetCursorId(tCursor* cursor)
{
#if 0 
  for (unsigned short i=0;i<cursorsNum_;i++)
  {
    if((&(cursors_[i]) == cursor) && cursors_[i].InUse())
      return i;
  }
  #endif
  return (unsigned short)(long)XCATHANDLE_ILLEGAL;
}//GetCursorId

//---------------------------------------------------------------------------
// Class:     tTable
// Method:    GetIndex
// Purpose:   Returns pointer to index object. Note that the object may be invalid
// Arguments: IN cursorId - cursor ID
//---------------------------------------------------------------------------
tIndex* tTable::GetIndex(unsigned short cursorId) 
{
#if 0
  tCursor* cursor = GetCursor(cursorId);
  if (cursor)
    return cursor->Index();
#endif
  return (tIndex*)NULL;
}//GetIndex


//---------------------------------------------------------------------------
// Class:     tTable
// Method:    UpdateIndicesOnRecordChange
// Purpose:   Updates all indices after modifying one record. The method 
//            must be called after modification single record only 
// Arguments: IN recId - the modified record id
// Returns:   XSTATUS_OK if succeed, XSTATUS_ERROR otherwise
//---------------------------------------------------------------------------
XSTATUS tTable::UpdateIndicesOnRecordChange(unsigned short recId)
{
#if 0
  if (recId < tableSize_)
  {
    tRecord *rec = GetRecord(recId);
    if (rec->InUse() && rec->RequiresUpdate()) 
    {
      UpdateAllIndexes((tArrayIndex)recId);
      rec->RequiresUpdate(false);
    }
    return XSTATUS_OK;
  }

  PSC_TRACE_RETURN_ERROR(("tTable::UpdateIndicesOnRecordChange: ERROR - invalid recId %d", recId), XSTATUS_ERROR);
  #endif
  return XSTATUS_OK;
}//UpdateIndicesOnRecordChange

//---------------------------------------------------------------------------
// Class:     tTable
// Method:    CommitRecord
// Purpose:   Stores a record in NVRAM
// Arguments: IN recId - record id to store
// Returns:   XSTATUS_OK if successfully stored, XSTATUS_ERROR otherwise 
//---------------------------------------------------------------------------
XSTATUS tTable::CommitRecord(unsigned short recId)
{
#if 0 
  XSTATUS result;
  unsigned char buf[MAX_ENTRY_SIZE];
  
  if (recId < tableSize_)
  {
    tRecord *rec = GetRecord(recId);
    if (rec->Status() == E_RECORD_STATUS_TEMPORARY)
    {
      unsigned short slot;
      result = GetRecordNvramSlot((tArrayIndex)recId, &slot);
      PSC_TRACE_IF_ERROR_RETURN(("tTable::CommitRecord: couldn't find free slot for recId %d", recId), result)
      rec->Slot((unsigned char)slot);
    }

    unsigned short ffsSlot = INVALID_FFS_SLOT;
    result = GetRecordFFSSlot((tArrayIndex)recId, &ffsSlot);
    PSC_TRACE_IF_ERROR_RETURN(("tTable::CommitRecord: couldn't find free FFS slot for recId %d", recId), result)

    //prepare buffers and store them if needed
    if (rec->Status() == E_RECORD_STATUS_MODIFIED || rec->Status() == E_RECORD_STATUS_TEMPORARY)
    {
      rec->StoreNvramEntry(buf);
      if (nvramTable_ != NULL)
      {
        result = nvramTable_->WriteEntry(rec->Slot(), buf, rec->GetNvramEntrySize());
        PSC_TRACE_IF_ERROR(("tTable::CommitRecord: failed to write in slot %d", rec->Slot()),result);
      }
      //if it is new item we need to sign FFS slot as used even if FFS fields are not changed
      if((ffsTable_!= NULL) && (rec->FFSSlot()!= INVALID_FFS_SLOT) && 
        ((rec->Status() == E_RECORD_STATUS_TEMPORARY) || rec->FFSFieldsChanged())
        )
      {
        rec->FFSFieldsChanged(false);
        rec->StoreFlashEntry(buf);
        result =ffsTable_->WriteEntry(rec->FFSSlot(), buf,rec->GetFlashEntrySize());
      }

      if( (result == XSTATUS_OK) || (rec->Status() == E_RECORD_STATUS_MODIFIED) )
        rec->Status(E_RECORD_STATUS_SYNCHRONIZED);
      if (rec->RequiresUpdate()) 
        result |= UpdateIndicesOnRecordChange(recId);
      return result;
    }
  }
  
  PSC_TRACE_WARNING(("tTable::CommitRecord: Unnecessary commit call for recId %d.", recId));
  #endif
  return XSTATUS_OK;
}//CommitRecord

//---------------------------------------------------------------------------
// Class:     tTable
// Method:    RollbackRecord
// Purpose:   rolls back any changes made to the record since last       
//            synchronization with NVRAM. Restored all values from       
//            NVRAM. Updates all indices
// Arguments: IN recId - record ID to rollback
// Returns:   XSTATUS_OK - if successfully roll backed, XSTATUS_ERROR othewise
//---------------------------------------------------------------------------
XSTATUS tTable::RollbackRecord(unsigned short recId)
{
#if 0 
  XSTATUS result = XSTATUS_ERROR;
  unsigned char buf[MAX_ENTRY_SIZE];

  if (recId < tableSize_ && nvramTable_ != NULL)
  {
    tRecord *rec = GetRecord(recId);
    if (rec->InUse() && rec->Status() == E_RECORD_STATUS_MODIFIED)
    {
      result = nvramTable_->ReadEntry(rec->Slot(), buf, rec->GetNvramEntrySize());
      PSC_TRACE_IF_ERROR(("!!!!!!!!!!!!!!!tTable::RollbackRecord read NVRAM slot #%d failed", rec->Slot()), result)
      rec->LoadNvramEntry(buf);
      if (ffsTable_ != NULL && rec->FFSSlot()!= INVALID_FFS_SLOT)
      {
        result = ffsTable_->ReadEntry(rec->FFSSlot(), buf, rec->GetFlashEntrySize());
        PSC_TRACE_IF_ERROR(("!!!!!!!!!!!!!!!tTable::RollbackRecord read FFS slot #%d failed", rec->FFSSlot()), result)
        rec->LoadFlashEntry(buf);
      }
      rec->Status(E_RECORD_STATUS_SYNCHRONIZED);
      rec->RequiresUpdate(true);
      result |= UpdateIndicesOnRecordChange(recId);
    }
  } 
  else 
    PSC_TRACE_ERROR(("tTable::RollbackRecord: invalid recId %d", recId));    

  return result;
  #endif
  return XSTATUS_OK;
}//RollbackRecord


//---------------------------------------------------------------------------
// Class:     tTable
// Method:    UpdateAllIndexes
// Purpose:   Updates all table indices after adding/deletion/change of 
//            a single record
// Arguments: IN recId - the modifed/new/deleted record
// Returns:   XSTATUS_OK 
//---------------------------------------------------------------------------
XSTATUS tTable::UpdateAllIndexes(tArrayIndex recId)
{
#if 0 
  for (int i=0; i< cursorsNum_; i++)
    if (cursors_[i].InUse())
    {
      PSC_TRACE_INFO(("tTable: Update %s index, size %d.", cursors_[i].name_, cursors_[i].Index()->Size()));
      cursors_[i].Index()->UpdateOnRecordChange(recId);
    }
#endif
  return XSTATUS_OK;
}//UpdateAllIndexes

//---------------------------------------------------------------------------
// Class:     tTable
// Method:    RebuildAllIndexes
// Purpose:   Rebuilds all table indices after update of multiple records
// Arguments:
// Returns:   XSTATUS_OK
//---------------------------------------------------------------------------
XSTATUS tTable::RebuildAllIndexes()
{
#if 0 
  for (int i=0; i< cursorsNum_; i++)
    if (cursors_[i].InUse())
      cursors_[i].Index()->Update();
#endif

    return XSTATUS_OK;
}//RebuildAllIndexes

//---------------------------------------------------------------------------
// Class:     tTable
// Method:    CommitAllRecords
// Purpose:   Commits all records in the table
// Arguments:
// Returns:   XSTATUS_OK - if succeeded, XSTATUS_ERROR othewise
//---------------------------------------------------------------------------
/*XSTATUS tTable::CommitAllRecords()
{
  // TBD - in this function must disable automatic apdate and update all 
  // indices at the end
  unsigned char buf[MAX_ENTRY_SIZE];

  XSTATUS status = XSTATUS_OK;
  for (int i=0; i<tableSize_; i++)
  {
    tRecord *rec = GetRecord(i);
    if (rec->InUse())
    {
      if (rec->Status() == E_RECORD_STATUS_TEMPORARY)
      {
        unsigned short slot;
        status = nvramTable_->GetFreeSlot(&slot);
        if (status != XSTATUS_OK)
        {
          PSC_TRACE_ERROR(("tTable::CommitAll: ERROR - couldn't find free slot for recId %d", i));    
          continue;
        }
        rec->Slot((unsigned char)slot);
      }
      if (rec->Status() == E_RECORD_STATUS_TEMPORARY || rec->Status() == E_RECORD_STATUS_MODIFIED)
      {
        rec->StoreNvramBuffer(buf);
        status = nvramTable_->WriteEntry(rec->Slot(), buf, rec->GetNvramBufferSize());
        rec->Status(E_RECORD_STATUS_SYNCHRONIZED);
        if (rec->RequiresUpdate()) 
          status |= UpdateIndicesOnRecordChange(i);
        if (status != XSTATUS_OK)
        {
          PSC_TRACE_ERROR(("tTable::CommitAll: ERROR - couldn't commit recId %d", i));
        }
      }
    }
  }
  
  return XSTATUS_OK;
}//CommitAllRecords
*/

//---------------------------------------------------------------------------
// Class:     tTable
// Method:    DeleteAllRecords
// Purpose:   Deletes all records in the table
// Arguments:
// Returns:   XSTATUS_OK - if succeeded, XSTATUS_ERROR othewise 
//---------------------------------------------------------------------------
XSTATUS tTable::DeleteAllRecords()
{
#if 0 
  XSTATUS status = XSTATUS_OK;
  for (int i=0; i<tableSize_; i++)
  {
    tRecord *rec = &records_[i];
    if (rec->InUse()) 
    {
      if (nvramTable_ != NULL && rec->Status() != E_RECORD_STATUS_TEMPORARY)
      {
        status |= nvramTable_->CleanEntry(rec->Slot());
      }      
      if (ffsTable_ != NULL && rec->FFSSlot()!= INVALID_FFS_SLOT)
      {
        status |= ffsTable_->CleanEntry(rec->FFSSlot());
      }
      status |= rec->Clean();
    }
  }

  status |= RebuildAllIndexes();
  

  return status;
  #endif
  return XSTATUS_OK;
}//DeleteAllRecords


//---------------------------------------------------------------------------
// Class:     tTable
// Method:    GetRecordNvramSlot
// Purpose:   Looks for NVRAM slot for a record
// Arguments: IN recId - record ID for which new slot is required
//            OUT - allocated slot (if succeeded)
// Returns:   XSTATUS_OK - if slot is successfully allocated
//            XSTATUS_ERROR - if slot allocation has failed
//---------------------------------------------------------------------------
 XSTATUS tTable::GetRecordNvramSlot(tArrayIndex , unsigned short *slot) 
{
#if 0 
  if (nvramTable_ != NULL)
    return nvramTable_->GetFreeSlot(slot);

  *slot = 0;
 #endif
  return XSTATUS_ERROR;
}//tTable

//---------------------------------------------------------------------------
// Class: tTable
// Method: GetRecordFFSSlot
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
XSTATUS tTable::GetRecordFFSSlot(tArrayIndex, unsigned short *slot)
{
  *slot = INVALID_FFS_SLOT;
  return XSTATUS_OK;
}//GetRecordFFSSlot

//---------------------------------------------------------------------------
// Class: tTable
// Method: RetrieveRecordIdFromBuffer
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
XSTATUS tTable::RetrieveRecordIdFromBuffer(unsigned short nvramSlot, unsigned char* buf, unsigned short* recordId)
{
  UNUSED_ARG(buf)

  *recordId = nvramSlot;

  return XSTATUS_OK;
}//RetrieveRecordIdFromBuffer

