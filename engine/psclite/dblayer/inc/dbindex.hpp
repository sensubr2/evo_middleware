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
*  File Name           :  DBIndex.hpp
*  Author              :  mrochkin
*  Originated          :  2005/03/30 11:32:46 GMT
*
******************************************************************************/

#ifndef DB_INDEX_HPP_
#define DB_INDEX_HPP_

extern "C"
{
#include <xtvtypes.h>
#include <xtv1_037.h>
}

#include "dbrecord.hpp"
#include "dbindex.hpp"

typedef unsigned char  tArrayIndex;

class tTable; class tIndex; 

// Type definitions for functions which are used for filtering and sorting  
// of indices                                                               
typedef bool (*tFilterFunc) (tRecord *rec, unsigned long data);
typedef int (*tSorterFunc) (tRecord *rec1, tRecord *rec2);

const char MAX_INDEX_NAME_LENGTH = 20;
// -----------------------------------------------------------------------
// Class name:  tCursor
// Description: This class represents an abstraction of database cursor 
//              connecting references to tTable, tIndex and client.
// Base class:
// -----------------------------------------------------------------------
class tCursor
{
public:
  friend class tIndex;
  friend class tTable;
  friend class tCatalogDBTable;
  friend class tSignupDBTable;
  friend class tSuppressDBTable;
  
  // Empty constructor - not in use 
  tCursor();
  
  bool InUse() {return inUse_;};
  
  tIndex *Index() {return index_;};
  tTable *Table() { return table_;}
  
  XSTATUS SetClient(XCLIENT_ID client);
  XSTATUS GetClient(XCLIENT_ID& client) {client = client_; return XSTATUS_OK;};
  
  // Opens cursor and builds the index. The method must be called 
  // after allocating the cursor from its table
  XSTATUS Open(tFilterFunc filter, tSorterFunc sorter);
  
  // Closes cursor and corresponding index. After this call the   
  // cursor and the corresponding tIndex object can not be used
  XSTATUS Close();
  bool IsOpen(){return isOpened_;}
  
  char name_[MAX_INDEX_NAME_LENGTH];  
protected:
  tTable *table_;     // set in the beginning. Never changed 
  tIndex *index_;     // set in the beginning. Never changed 
  XCLIENT_ID client_;   // Corresponding client                

  
  bool inUse_;        // Indicates if the cursor is allocated 
  bool isOpened_;     // Indicates if the cursor was opened after allocation 
  
  // Initializes references. The method is for internal use only 
  void Init(tIndex *index, tTable *table);  
  
  void InUse(bool in_use) {inUse_ = in_use;};
  
  int currentFilter_;
  int currentSorter_;
};//tCursor

// -----------------------------------------------------------------------
// Class name:  tIndex
// Description: This class implements database index (view) on db table. 
//              It allows to view only partial records of a table using 
//              filter and  some sorting       
// Base class:
// -----------------------------------------------------------------------
class tIndex 
{
public:
  friend class tCursor;
  friend class tTable;
  friend class tCatalogDBTable;
  friend class tSignupDBTable;
  friend class tSuppressDBTable;
  
  // Empty constructor. Not in use 
  tIndex();
  
  // Returns number of elements in the index 
  inline unsigned short Size() {return itemsNum_;};
  
  // Checks if a given record is part of the index
  XSTATUS CheckRecordUniqueId(tRecordUniqueId uniqueId);
  
  // Checks if record with given id is part of the index       
  // Params: IN recId  - record id in the table                             
  // Returns: TRUE if record is in the index, FALSE otherwise               
  bool IsRecordIncluded(unsigned short recId);
  
  // Returns position of record in the index
  XSTATUS GetRecordPosition(unsigned short recId, unsigned short *indexPos);

  // Returns record ID for record on given position of the index
  XSTATUS GetItem(unsigned short indexPos, unsigned short *recId);

  // Returns the first record in the index
  XSTATUS GetFirst(unsigned short *firstRec);
  
  // Returns next record in the index
  XSTATUS GetNext(unsigned short currentRec, unsigned short *nextRec);
  
  // Returns previous record in the index
  XSTATUS GetPrev(unsigned short currentRec, unsigned short *prevRec);
  
  // Checkes if the modifed record affects the index and if so 
  // updates itself including resorting and refiltering
  XSTATUS UpdateOnRecordChange(unsigned short recId);
  
  // Sets filter and sorter                                                 
  inline void SetFilter(tFilterFunc filter) {filter_ = filter;}
  inline void SetSorter(tSorterFunc sorter) {sorter_ = sorter;}
  inline tFilterFunc GetFilter() {return filter_;}
  inline tSorterFunc GetSorter() {return sorter_;}
  
  inline void SetFilterData(unsigned long data) {filterData_ = data;}
  inline void GetFilterData(unsigned long* data) { *data = filterData_;}

  unsigned short FindMinAfterCurrent(unsigned short currentRec, tSorterFunc sort_func);
  unsigned short FindMaxBeforeCurrent(unsigned short currentRec, tSorterFunc sort_func);
protected:
  tArrayIndex size_;                  // maximal size of the index/table    
  
  // This array of size size_ maps each record id into its position in the  
  // sorted_index_. The value is 0xFF if the record is not in the index     
  tArrayIndex *reverseMap_;
  
  // This array of maximal size size_ contains list of record ids sorted    
  // using sorter function. All real record ids are in the beginning of the 
  // array and its number is given by items_num_                            
  tArrayIndex *sortedIndex_;
  
  tArrayIndex itemsNum_;             // number of records in the index      
  
  tSorterFunc sorter_;               // sorting function                   
  tFilterFunc filter_;               // filter function                    
  unsigned long filterData_;         // filter data

  tCursor *cursor_;                  // corresponding cursor               
  
  // Initializes constant references of data members. Called   
  // internally only and only once                             
  void Init(tArrayIndex size, tArrayIndex *reverse_map, tArrayIndex *sorted_index, tCursor *cursor);
  
  // Returns tRecord object from the corresponding table
  inline tRecord *GetRecord(tArrayIndex recId);
  
  // Returns position(order) of given record in the index      
  // Params: IN recId - record id                                           
  // Returns: position of the record, 0xFF - if the record not found        
  tArrayIndex RecordPosition(tArrayIndex recId) {return reverseMap_[recId];};
  
  // Removes a record from the index and updates the sorted list
  XSTATUS RemoveRecord(tArrayIndex recId);
  
  // Adds a record to the index and updates the sorted list
  XSTATUS InsertRecord(tArrayIndex recId);
  
  // Looks for a position in sort order where new record must be 
  // added using binary search                                   
  tArrayIndex FindPosition(tArrayIndex recId);
  
  // completely rebuilds the index using filter and sorting      
  // functions. Uses QuickSort algorithm.                        
  XSTATUS Update();
  
  // Closes the index. Part of cursor close operation            
  void Close();
  
  // Sort records in the index using QuickSort. Called by Update 
  void QSort();
};//tIndex

#endif // DB_INDEX_HPP_
