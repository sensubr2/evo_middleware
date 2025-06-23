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
*  File Name           :  NonVolatileDB.hpp
*  Author              :  ibriskma
*  Originated          :  2005/12/07 12:00:10 GMT
*
******************************************************************************/

#ifndef NON_VOLATILE_DB_HPP
#define NON_VOLATILE_DB_HPP

//#include "NvramDB.hpp"

// Sizes of NVRAM tables 
#ifndef EPGS_COMPACT_FOR_TESTS
#define PSC_DB_BOOKING_ENTRIES  (25)
#define PSC_DB_PURCHASE_ENTRIES	(0)
#define PSC_DB_HISTORY_ENTRIES  (0)
#define PSC_DB_SIGNUP_ENTRIES   (5)
#define PSC_DB_SUPPRESS_ENTRIES (5)
#define PSC_DB_FLASH_CATALOG_ENTRIES (50)
#define PSC_DB_FLASH_SIGNUP_ENTRIES (25)
#else
#define PSC_DB_BOOKING_ENTRIES  (5)
#define PSC_DB_PURCHASE_ENTRIES	(5)
#define PSC_DB_HISTORY_ENTRIES  (5)
#define PSC_DB_SIGNUP_ENTRIES   (5)
#define PSC_DB_SUPPRESS_ENTRIES (10)
#define PSC_DB_FLASH_CATALOG_ENTRIES (10)
#define PSC_DB_FLASH_SIGNUP_ENTRIES (5)
#endif

#define PSC_DB_NVRAM_ENTRIES	(PSC_DB_PURCHASE_ENTRIES + PSC_DB_BOOKING_ENTRIES + PSC_DB_HISTORY_ENTRIES)
#ifdef USE_FFS
#define PSC_FLASH_ENTRY_ACTUAL_SIZE       (418+1)
#define PSC_NVRAM_ENTRY_ACTUAL_SIZE       (157+1) // No need for the extra 1 byte whcih is basically inUse() + checksum
#else
#define PSC_FLASH_ENTRY_ACTUAL_SIZE       (0)
#define PSC_NVRAM_ENTRY_ACTUAL_SIZE       (119+1) // No need for the extra 1 byte whcih is basically inUse() + checksum
#endif
#ifdef USE_FFS
#define SIGNUP_NVRAM_ENTRY_ACTUAL_SIZE    (39+1  )
#define SIGNUP_FLASH_ENTRY_ACTUAL_SIZE    (321+1)
#else
#define SIGNUP_NVRAM_ENTRY_ACTUAL_SIZE    (39+1 +321 )
#define SIGNUP_FLASH_ENTRY_ACTUAL_SIZE    (0)

#endif
#define SUPPRESS_NVRAM_ENTRY_ACTUAL_SIZE  (8+1)

// TBD - modify this to real max size 
#define MAX_TABLE_SIZE PSC_DB_NVRAM_ENTRIES

#ifdef USE_FFS
#define MAX_ENTRY_SIZE PSC_FLASH_ENTRY_ACTUAL_SIZE//(PSC_NVRAM_ENTRY_ACTUAL_SIZE > SIGNUP_NVRAM_ENTRY_ACTUAL_SIZE ? PSC_NVRAM_ENTRY_ACTUAL_SIZE : SIGNUP_NVRAM_ENTRY_ACTUAL_SIZE)
#else
// This is the max size of NVRAM entry 
#define MAX_ENTRY_SIZE PSC_NVRAM_ENTRY_ACTUAL_SIZE //PSC_FLASH_ENTRY_ACTUAL_SIZE//(PSC_NVRAM_ENTRY_ACTUAL_SIZE > SIGNUP_NVRAM_ENTRY_ACTUAL_SIZE ? PSC_NVRAM_ENTRY_ACTUAL_SIZE : SIGNUP_NVRAM_ENTRY_ACTUAL_SIZE)

#endif

// Statuses of NonVolatileDB 
typedef enum _tNonVolatileStatus
{
  E_DB_CLOSED = 0,                // Means it was not initialized 
  E_DB_ALLOCATION_FAILED,         // Initialization failed for some reason 
  E_DB_OPEN                       // Initialized successful 
} tNonVolatileStatus;

// -----------------------------------------------------------------------
// Class name: tNonVolatileTable
// Description: 
// Base class:
// -----------------------------------------------------------------------
class tNonVolatileTable
{
protected:
  tNonVolatileTable(unsigned short entrySize
                   ,unsigned short maxEntrySize
                   ,unsigned short tableSize
                   ,unsigned short maxTableSize
                   ,unsigned long offset);
public:
  XSTATUS Open();

  //  Looks for free slot in the NVRAM starting at slot base_slot                         
  XSTATUS GetFreeSlot(unsigned short* slot, unsigned short base_slot = 0); 

  //  Returns first active slot in opened table                
  XSTATUS GetFirstActiveEntry(unsigned short* slot);

  // Returns next active slot in opened table. 
  XSTATUS GetNextActiveEntry(unsigned short prevSlot, unsigned short* newSlot);
  
  //  Cleans given entry and marks it as not in use            
  XSTATUS CleanEntry(unsigned short slot);

  //  Clears all entries of the table                          
  XSTATUS CleanAll();
  
  // Reads one entry of the table
  XSTATUS ReadEntry(unsigned short slot, unsigned char *buf, unsigned short bufSize);

  // Writes one entry of the table
  XSTATUS WriteEntry(unsigned short slot, const unsigned char *buf, unsigned short bufSize);

protected:
  unsigned char CalculateCheckSum (const unsigned char *data, unsigned short len);

  // Read the entry of NVRAM/Flash table into temporary buffer, checks checksum and updates the in_use map                           
  XSTATUS ReadEntryInternal(unsigned short slot);

  // Writes the entry of NVRAM/Flash table from temporary buffer         
  XSTATUS WriteEntryInternal(unsigned short slot);


  virtual XSTATUS APIRead(unsigned short addr, unsigned short data_length, void* data_addr) = 0;
  virtual XSTATUS APIWrite(unsigned short addr, unsigned short data_length, void* data_addr) = 0;
  
  bool inuseMap_ [MAX_TABLE_SIZE];

  tNonVolatileStatus  status_;          // Status of the table               
  unsigned short      entrySize_;       // Size of entry                     
  unsigned short      maxEntrySize_;
  unsigned short      tableSize_;       // Number of entries in the table    
  unsigned short      maxTableSize_;
  unsigned long       offset_;          // Offset of table in the NVRAM area 
};//tNonVolatileTable


#endif //NON_VOLATILE_DB_HPP
