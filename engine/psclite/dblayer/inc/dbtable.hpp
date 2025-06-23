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
*  File Name           :  DBTable.hpp
*  Author              :  mrochkin
*  Originated          :  2005/03/30 11:32:51 GMT
*
******************************************************************************/

#ifndef DB_TABLE_HPP_
#define DB_TABLE_HPP_

extern "C"
{
#include <type.h>
#include <xtvtypes.h>
}

#include "nvramdb.hpp"
#include "nonvolatiledb.hpp"
#include "dbindex.hpp"


#define INVALID_FFS_SLOT 0xFF
class tCursor;
class tRecord;
class tIndex;

//-----------------------------------------------------------------------
//Class name:  tTable 
//Description: The class represents database table. It is the main access 
//             point for its  records and different resources like cursors
//Base class:
// -----------------------------------------------------------------------
class tTable 
{
public:
  // Loads data from NVRAM. The method is called as part of the initialization 
  XSTATUS LoadData();
  
  // Returns maximal size of the table 
  unsigned short Size() {return tableSize_;}
  
  // Returns tRecord object by given index 
  tRecord* GetRecord(unsigned short id) {if (id<tableSize_) return &(records_[id]); else return 0;}
  
  // Returns tRecord object after validating that the cursor is valid and record belogns to it
  tRecord* GetValidatedRecord(unsigned short cursorId, unsigned short recordId);

  // Creates new record entry. Reference to created record      
  // can be then accessed using GetRecord method
  XSTATUS CreateRecord(unsigned short *recId);
  
  // Deletes record from the table. Updates all indices
  XSTATUS DeleteRecord(unsigned short recId);
  
  // Creates cursor. Reference to the cursor method can be accessed using 
  // GetCursor() method. The cursor must be then opened using Open method
  XSTATUS CreateCursor(unsigned short *cursorId,const char* name);
  
  // Closes cursor. References to corresponding tCursor and
  // tIndex objects can not be used after this call
  XSTATUS CloseCursor(unsigned short cursorId);
  
  // Returns pointer to cursor object. Note that the object may be invalid
  tCursor* GetCursor(unsigned short cursorId, bool checkOpen = true);
  
  //Returns cursorId by cursor pointer
  unsigned short GetCursorId(tCursor* cursor);

  // Returns pointer to index object. Note that the object may be invalid                                     
  tIndex* GetIndex(unsigned short cursorId);
  
  // Updates all indices after modifying one record. The method 
  // must be called after modification single record only
  XSTATUS UpdateIndicesOnRecordChange(unsigned short recId);
  
  // Stores a record in NVRAM
  XSTATUS CommitRecord(unsigned short recId);
  
  // rolls back any changes made to the record since last synchronization with 
  // NVRAM. Restored all values from NVRAM. Updates all indices
  XSTATUS RollbackRecord(unsigned short recId);
  
  // Commits all records in the table - meanwhile don't use
  // XSTATUS CommitAllRecords();
  
  // Deletes all records in the table
  XSTATUS DeleteAllRecords();
  
  XSTATUS Lock() {return XSTATUS_OK;/*TBD*/};
  XSTATUS Unlock() {return XSTATUS_OK;/*TBD*/};

protected:
  tNvramTable *nvramTable_;    // corresponding NVRAM table. never changed 
  tNonVolatileTable *ffsTable_;
  
  tRecord*    records_;           // array of records                         
  tArrayIndex tableSize_;      // maximal size of table (number of records)
  
  tCursor*    cursors_;           // array of cursors                         
  tArrayIndex cursorsNum_;     // number of cursors                        
  
  // unique counter used to generate unique handle for each allocated record 
  unsigned short uniqueCounter_; 
  
  // Initializes constant references of data members. Called
  // internally only and only once                             
  void Init(tRecord *recArray, tArrayIndex tableSize, tCursor *cursors,
    tArrayIndex cursorNum, tNvramTable *table, tNonVolatileTable* fTable = 0);
  
  // Updates all table indices after adding/deletion/change of a single record
  XSTATUS UpdateAllIndexes(tArrayIndex recId);  
  
  // Rebuilds all table indices after update of multiple records
  XSTATUS RebuildAllIndexes();

  // Looks for NVRAM slot for a record
  virtual XSTATUS GetRecordNvramSlot(tArrayIndex recId, unsigned short *slot);
  virtual XSTATUS GetRecordFFSSlot(tArrayIndex recId, unsigned short *slot);

  //Determs record id for NVRAM entry during table loading to RAM
  virtual XSTATUS RetrieveRecordIdFromBuffer(unsigned short nvramSlot, unsigned char* buf, unsigned short* recordId);
};//tTable 

#endif // DB_TABLE_HPP_
