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
*  File Name           :  NonVolatileDB.cpp
*  Author              :  ibriskma
*  Originated          :  2005/12/07 12:00:13 GMT
*
******************************************************************************/

#include <stdio.h>
#include <string.h>
#include <time.h>

extern "C" {
#include "type.h"
#include "xtype.h"
#include "tv_core.h"
#include "apitype.h"
#include "apiinit.h"
#include "apinvram.h"
#include "debuglog.h"
#include "dbgtracecwrapper.h"
}

#include "nonvolatiledb.hpp"

COMPONENT_TYPE(TRACE_DB)

/* This is temporary buffer used to read one entry from NVRAM */
static unsigned char tempEntry[MAX_ENTRY_SIZE];

/* Some macros */
#define DB_CALCULATE_OFFSET(entryId) (offset_ + entryId * entrySize_)

#define DB_INUSE_BIT_MASK            (0x80)
#define DB_CHECKSUM_BIT_MASK         (0x7f)
#define DB_CHECKSUM_SEED             (0xCA)


//---------------------------------------------------------------------------
// Class: tNonVolatileTable
// Method: tNonVolatileTable
// Purpose:
// Arguments: IN entrySize - size of the table entry
//               tableSize - maximal number of entries in the table
//               maxEntrySize - max entry size
//               offset - offset of the table
//               maxTableSize  - max table size
//               storageHandle - handle of area where the table is stored
// Returns:
//---------------------------------------------------------------------------
tNonVolatileTable::tNonVolatileTable(unsigned short entrySize
                                    ,unsigned short maxEntrySize
                                    ,unsigned short tableSize
                                    ,unsigned short maxTableSize
                                    ,unsigned long  offset)
:status_(E_DB_CLOSED)
,entrySize_(entrySize)   
,maxEntrySize_(maxEntrySize)
,tableSize_(tableSize)
,maxTableSize_(maxTableSize)
,offset_(offset)
{
  memset(inuseMap_, 0, sizeof(inuseMap_));
}//tNonVolatileTable

//---------------------------------------------------------------------------
// Class: tNonVolatileTable
// Method: Open
// Purpose:
// Arguments: Opens the non-volatile table. Must be called before any other methods
// Returns:
//---------------------------------------------------------------------------
XSTATUS tNonVolatileTable::Open()
{
  unsigned short slot = 0;

  /* Validate that the defines are big enough for this table */
  if (entrySize_ > maxEntrySize_ || tableSize_ > maxTableSize_)
  {
    PSC_TRACE_ERROR(("tNonVolatileTable::Open table is too big. Change defines.PSC_DB_BOOKING_ENTRIES=%d,PSC_DB_PURCHASE_ENTRIES=%d, PSC_DB_HISTORY_ENTRIES=%d", PSC_DB_BOOKING_ENTRIES,PSC_DB_PURCHASE_ENTRIES,PSC_DB_HISTORY_ENTRIES));
    status_ = E_DB_ALLOCATION_FAILED;
    return XSTATUS_ERROR;
  }

  if (status_ != E_DB_CLOSED)
    PSC_TRACE_RETURN_ERROR(("tNonVolatileTable::Open table alrady opened"), XSTATUS_ERROR)

  status_ = E_DB_OPEN;
  
  for(slot = 0; slot < tableSize_; slot++)
  {
    // During the read process the slot usage map will be updated
    // in accordance with the read status.
    ReadEntryInternal(slot);
  }
  
  return XSTATUS_OK;
}//Open

//---------------------------------------------------------------------------
// Class: tNonVolatileTable
// Method: GetFreeSlot
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
XSTATUS tNonVolatileTable::GetFreeSlot(unsigned short* slot, unsigned short base_slot)
{
  unsigned short i=0;

  if (slot == NULL)
    return XSTATUS_PARAM_ERROR;

  if (status_ != E_DB_OPEN)
    return XSTATUS_ERROR;

  for (i=base_slot; i<tableSize_; i++) 
  {
    if (inuseMap_[i] == 0)
    {
      *slot = i;
      return XSTATUS_OK;
    }
  }

  PSC_TRACE_RETURN_ERROR(("tNonVolatileTable::GetFreeSlot failed"), XSTATUS_ERROR);
}//GetFreeSlot

//---------------------------------------------------------------------------
// Class: tNonVolatileTable
// Method: GetFirstActiveEntry
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
XSTATUS tNonVolatileTable::GetFirstActiveEntry(unsigned short* slot)
{
  int i;

  if (slot == NULL)
    return XSTATUS_PARAM_ERROR;

  for (i=0; i < tableSize_; i++) 
    if (inuseMap_[i] == true)
    {
      *slot = i;
      return XSTATUS_OK;
    }

  PSC_TRACE_INFO(("tNonVolatileTable::GetFirstActiveEntry nothing found"));
  return XSTATUS_ERROR;
}//GetFirstActiveEntry
 
//---------------------------------------------------------------------------
// Class: tNonVolatileTable
// Method: GetNextActiveEntry
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
XSTATUS tNonVolatileTable::GetNextActiveEntry(_in_ unsigned short prevSlot,_out_ unsigned short* newSlot)
{
  int i;
  if (newSlot == NULL)
    return XSTATUS_PARAM_ERROR;
  
  for (i=prevSlot + 1; i < tableSize_; i++) 
    if (inuseMap_[i] == true)
    {
      *newSlot = i;
      return XSTATUS_OK;
    }
  
  return XSTATUS_ERROR;
}//GetNextActiveEntry
  
//---------------------------------------------------------------------------
// Class: tNonVolatileTable
// Method: CleanEntry
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
XSTATUS tNonVolatileTable::CleanEntry(_in_ unsigned short slot)
{
  unsigned long offset;
  
  if (status_ != E_DB_OPEN || slot >= tableSize_)
    return XSTATUS_PARAM_ERROR;
  
  //Calculate offset position of slot within PSC NVRAM allocation
  offset = DB_CALCULATE_OFFSET(slot);
    
  tempEntry[0] = 0;  //Set the in_use and checksum byte to zero

  //Write inuse_and_checksum byte with most significant bit cleared
  //We want to set the slot in use map to FALSE regardless of write
  //success.  If we can't write to a valid slot then we can't read
  //from it either, therefore it is not in use.
  APIWrite((unsigned short)offset, 1, tempEntry);

  inuseMap_[slot] = false;
    
  return XSTATUS_OK;
}//CleanEntry

//---------------------------------------------------------------------------
// Class: tNonVolatileTable
// Method: CleanAll
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
XSTATUS tNonVolatileTable::CleanAll()
{
  XSTATUS status = XSTATUS_OK;
  int i;

  for (i=0; i<tableSize_; i++)
    status |= CleanEntry(i);

  return status;
}//CleanAll

//---------------------------------------------------------------------------
// Class: tNonVolatileTable
// Method: ReadEntryInternal
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
XSTATUS tNonVolatileTable::ReadEntryInternal(unsigned short slot)
{
  unsigned long  offset = 0;
  unsigned char  calculated_checksum = 0;
  
  //Calculate offset position of slot within NVRAM area
  offset = DB_CALCULATE_OFFSET(slot);
  
  //Ensure target memory area is initialized
  memset(tempEntry, 0, MAX_ENTRY_SIZE);

  if(APIRead((unsigned short)offset, entrySize_, tempEntry) != XSTATUS_OK)
  {
    PSC_TRACE_ERROR(("tNonVolatileTable::ReadEntryInternal APIRead failed for slot %d", slot));
    inuseMap_[slot] = false;
    return XSTATUS_ERROR;
  }

  if((tempEntry[0] & DB_INUSE_BIT_MASK) == 0)   //Check that the in_use flag is set
  {
    inuseMap_[slot] = false;
    return XSTATUS_ERROR;
  }

  // Entry flagged as inuse, now validate checksum
  calculated_checksum = CalculateCheckSum(tempEntry, entrySize_);
  
  if((tempEntry[0] & DB_CHECKSUM_BIT_MASK) != calculated_checksum)
  {
    // Although the slot is currently in use the contents are invalid
    // Flag the slot as empty for future reference
    PSC_TRACE_WARNING(("tNonVolatileTable::ReadEntryEnternal error in checksum for slot %d", slot))
    CleanEntry(slot);
    return XSTATUS_ERROR;
  }

  /* Checksum is OK - flag the entry as used */
  inuseMap_[slot] = true;
  
  return XSTATUS_OK;

}//ReadEntryInternal

//---------------------------------------------------------------------------
// Class: tNonVolatileTable
// Method: WriteEntryInternal
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
XSTATUS tNonVolatileTable::WriteEntryInternal(unsigned short slot)
{
  unsigned long offset = 0;
  unsigned char  calculated_checksum = 0;
  
  //Calculate offset position of slot within allocation
  offset = DB_CALCULATE_OFFSET(slot);
  
  calculated_checksum = CalculateCheckSum(tempEntry, entrySize_);
  
  tempEntry[0] = calculated_checksum | DB_INUSE_BIT_MASK;
  
  if(APIWrite((unsigned short)offset, entrySize_, tempEntry) != XSTATUS_OK)
  {
    PSC_TRACE_ERROR(("tNonVolatileTable::WriteEntryInternal APIWrite failed for slot %d", slot));
    inuseMap_[slot] = false;
    return XSTATUS_ERROR;
  }

  inuseMap_[slot] = true;    
  
  return XSTATUS_OK;
}//WriteEntryInternal

//---------------------------------------------------------------------------
// Class: tNonVolatileTable
// Method: CalculateCheckSum 
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
unsigned char tNonVolatileTable::CalculateCheckSum (const unsigned char *data, unsigned short len)
{
  unsigned char   sum = DB_CHECKSUM_SEED;
  int i;
  
  for (i=1; i<len; i++)   //don't include the checksum in the checksum
      sum +=  data[i];
  
  //keep only last 7 bits
  return (sum & DB_CHECKSUM_BIT_MASK);
}//CalculateCheckSum 

//---------------------------------------------------------------------------
// Class: tNonVolatileTable
// Method: ReadEntry
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
XSTATUS tNonVolatileTable::ReadEntry(unsigned short slot,unsigned char* buf,unsigned short bufSize)
{
  if ((slot>=tableSize_)||(buf == NULL)||(bufSize != entrySize_ - 1))
    return XSTATUS_PARAM_ERROR;

  if (inuseMap_[slot] == false)
    return XSTATUS_ERROR;

  //Read the entry
  if (XSTATUS_OK != ReadEntryInternal(slot))
    return XSTATUS_ERROR;

  memcpy(buf, tempEntry + 1, bufSize);
  
  return XSTATUS_OK;
}//ReadEntry

//---------------------------------------------------------------------------
// Class: tNonVolatileTable
// Method: WriteEntry
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
XSTATUS tNonVolatileTable::WriteEntry(unsigned short slot,const unsigned char *buf, unsigned short bufSize)
{
  PSC_TRACE_ERROR(("tNonVolatileTable::WriteEntry bufSize %d entrySize_ %d",bufSize,entrySize_))
  if ((slot >= tableSize_)||(buf == NULL)||(bufSize != entrySize_ - 1))
    return XSTATUS_PARAM_ERROR;

  memcpy(tempEntry + 1, buf, bufSize);

  // Write the temporary buffer to NVRAM
  return WriteEntryInternal(slot);

}//WriteEntry
