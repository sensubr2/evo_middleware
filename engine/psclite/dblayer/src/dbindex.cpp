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
*  File Name           :  DBIndex.cpp
*  Author              :  mrochkin
*  Originated          :  2005/03/30 11:32:54 GMT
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
#include "debuglog.h"
#include "dbgtracecwrapper.h"
}

#include "nvramdb.hpp"
#include "dbrecord.hpp"
#include "dbindex.hpp"
#include "dbtable.hpp"

COMPONENT_TYPE(TRACE_DB)

//---------------------------------------------------------------------------
// Class:    tIndex
// Method:   tIndex
// Purpose:  Constructor
// Arguments:
// Returns:
//---------------------------------------------------------------------------
tIndex::tIndex()
:size_(0)
,reverseMap_(NULL)
,sortedIndex_(NULL)
,itemsNum_(0)
,sorter_(NULL)
,filter_(NULL)
,filterData_(0)
,cursor_(NULL)
{
}

//---------------------------------------------------------------------------
// Class:     tIndex
// Method:    Init
// Purpose:   Initializes constant references of data members. Called   
//            internally only and only once
// Arguments: IN size - size of the corresponding table
//               reverseMap - memory for the reverse mapping
//               sortedIndex - memory for the list of sorted indices
//               cursor - corresponding cursor
// Returns:
//---------------------------------------------------------------------------
void tIndex::Init(tArrayIndex size, tArrayIndex *reverseMap, 
                  tArrayIndex *sortedIndex, tCursor *cursor)
{
  size_ = size;
  reverseMap_ = reverseMap;
  sortedIndex_ = sortedIndex;
  cursor_ = cursor;
}

//---------------------------------------------------------------------------
// Class:     tIndex
// Method:    CheckRecordUniqueId
// Purpose:   Checks if a given record is part of the index
// Arguments: IN uniqueId - record uniqueId
// Returns:   XSTATUS_OK - if the record with this unique id is part of index 
//            XSTATUS_ERROR - otherwise
//---------------------------------------------------------------------------
XSTATUS tIndex::CheckRecordUniqueId(tRecordUniqueId uniqueId) 
{
  if (IsRecordIncluded(GET_HANDLE_FROM_UNIQUE_ID(uniqueId)))
  {
    tRecord *rec = GetRecord(GET_HANDLE_FROM_UNIQUE_ID(uniqueId));
    return (uniqueId == rec->UniqueId()) ? XSTATUS_OK : XSTATUS_ERROR;
  }
  return XSTATUS_ERROR;
}//CheckRecordHandle

//---------------------------------------------------------------------------
// Class: tIndex
// Method: IsRecordIncluded
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
bool tIndex::IsRecordIncluded(unsigned short recId)
{
  if (recId > size_)
    return false;
  return (reverseMap_[recId] != 0xFF);
}//IsRecordIncluded

//---------------------------------------------------------------------------
// Class:     tIndex
// Method:    GetRecordPosition
// Purpose:   Returns position of record in the index
// Arguments: IN recId - record ID
//            OUT indexPos - position of record in the index
//---------------------------------------------------------------------------
XSTATUS tIndex::GetRecordPosition(unsigned short recId, unsigned short *pos)
{
  if (recId < size_ && reverseMap_[recId] != 0xFF)
  {
    *pos = reverseMap_[recId];
    return XSTATUS_OK;
  }
  return XSTATUS_ERROR;
}//GetRecordPosition

//---------------------------------------------------------------------------
// Class:     tIndex
// Method:    GetItem
// Purpose:   Returns record ID for record on given position of the index
// Arguments: IN indexPos - position in the index (according to sort function)
//            OUT - recId - record ID of the record in that position
// Returns:   XSTATUS_OK - if the position is not empty, XSTATUS_ERROR otherwise
//---------------------------------------------------------------------------
XSTATUS tIndex::GetItem(unsigned short indexPos, unsigned short *recId)
{
  if (indexPos < itemsNum_)
  {
    *recId = sortedIndex_[indexPos];
    return XSTATUS_OK;
  }
  return XSTATUS_ERROR;
}//GetItem

//---------------------------------------------------------------------------
// Class:     tIndex
// Method:    GetFirst
// Purpose:   Returns the first record in the index 
// Arguments: OUT firstRec - first record id in the index
// Returns:   XSTATUS_OK - if the index is not empty              
//            XSTATUS_ERROR - if the index contains no records 
//---------------------------------------------------------------------------
XSTATUS tIndex::GetFirst(unsigned short *firstRec)
{
  *firstRec = XPROGHANDLE_ILLEGAL;
  if (itemsNum_ > 0) 
  {
    *firstRec = sortedIndex_[0];
    return XSTATUS_OK;
  }
  return XSTATUS_ERROR;
}//GetFirst

//---------------------------------------------------------------------------
// Class:     tIndex
// Method:    GetNext
// Purpose:   Returns next record in the index
// Arguments: IN currentRec - current record 
//            OUT nextRec - next record id according to the order defined by
//                          the index sorting function 
// Returns:   XSTATUS_OK if there is a next record in the index
//            XSTATUS_ERROR if there is no more records in the index 
//---------------------------------------------------------------------------
XSTATUS tIndex::GetNext(unsigned short currentRec, unsigned short *nextRec)
{
  tArrayIndex curPos;
  *nextRec = XPROGHANDLE_ILLEGAL;

  if (currentRec < size_)
  {
    curPos = reverseMap_[currentRec];
    if (curPos != 0xFF) 
    {
      curPos++;
      if (curPos < itemsNum_) 
      {
        *nextRec = sortedIndex_[curPos];
        return XSTATUS_OK;
      }
    }
  }

  return XSTATUS_ERROR;
}//GetNext

//---------------------------------------------------------------------------
// Class:     tIndex
// Method:    GetPrev
// Purpose:   Move back the current record position and returns its record id
// Arguments: IN currentRec - current record 
//            OUT prevRec - previous record id according to the order defined
//                          by the sorting function
// Returns:   XSTATUS_OK if there is a next record in the index
//            XSTATUS_ERROR if there is no more records in the index 
//---------------------------------------------------------------------------
XSTATUS tIndex::GetPrev(unsigned short currentRec, unsigned short *prevRec)
{
  tArrayIndex curPos;
  *prevRec = XPROGHANDLE_ILLEGAL;
  
  if (currentRec < size_)
  {
    curPos = reverseMap_[currentRec];
    if (curPos != 0xFF && curPos != 0) 
    {
      curPos--;
      if (curPos < itemsNum_) 
      {
        *prevRec = sortedIndex_[curPos];
        return XSTATUS_OK;
      }
    }
  }
  
  return XSTATUS_ERROR;
}//GetNext


//---------------------------------------------------------------------------
// Class:     tIndex
// Method:    Update
// Purpose:   completely rebuilds the index using filter and sorting      
//            functions. Uses QuickSort algorithm.
// Arguments:
// Returns:   XSTATUS_OK
//---------------------------------------------------------------------------
XSTATUS tIndex::Update() 
{
  tRecord *rec;
  tArrayIndex i;

  /* First find all records that belong to the index */
  itemsNum_ = 0;
  for (i=0; i<size_; i++) {
    reverseMap_[i] = INVALID_ID;
    sortedIndex_[i] = INVALID_ID;
    rec = GetRecord(i);
    if (rec->InUse() && (*filter_)(rec, filterData_))
    {
      sortedIndex_[itemsNum_++] = i;
    }
  }

  /* Now sort all found records using Quick Sort algorithm */
  QSort();

  tArrayIndex recId;
  /* Now set the mapping from record index to their index order */
  for (i=0; i<itemsNum_; i++) 
  {
    recId = sortedIndex_[i];
    reverseMap_[recId] = i;
  }

  return XSTATUS_OK;
}//Update

//---------------------------------------------------------------------------
// Class:     tIndex
// Method:    UpdateOnRecordChange
// Purpose:   Checkes if the modifed record affects the index and if so 
//            updates itself including resortering and refiltering      
//            This function must only be called by tTable object
// Arguments: IN recId - record id of the modified/new/deleted record
// Returns:   XSTATUS_OK
//---------------------------------------------------------------------------
XSTATUS tIndex::UpdateOnRecordChange(unsigned short recordId)
{
  if (!cursor_->isOpened_)
    PSC_TRACE_RETURN_ERROR(("tIndex: Warning: %s index is not opened.", cursor_->name_), XSTATUS_OK)

  if (recordId >= size_) 
  {
    PSC_TRACE_WARNING(("tIndex::UpdateOnRecordChange: invalid recordId %d", recordId));
    return XSTATUS_OK;
  }

  tArrayIndex recId = (tArrayIndex)recordId;
  bool was_inside = IsRecordIncluded(recId);
  tRecord *rec = GetRecord(recId);
  bool is_inside = rec->InUse() && (*filter_)(rec, filterData_);

  /* There is no need to do anything */
  if (!was_inside && !is_inside)
    return XSTATUS_OK;

  if (was_inside && !is_inside)
  {
    RemoveRecord(recId);
    return XSTATUS_OK;
  }

  if (!was_inside && is_inside)
  {
    InsertRecord(recId);
    return XSTATUS_OK;
  }

  // The record was in index and remains in index - check order
  tArrayIndex order = RecordPosition(recId);
  bool changed = false;
  // if it's not the first item, see if it is still bigger than the one before it    
	if (order > 0) {
    if(0 > (*sorter_)(GetRecord(recId), GetRecord(sortedIndex_[order-1])))
      changed = true;
  }

  if (!changed)
  {
    // if it's not the last item, see if it is still less than the one after it    
    if (order < (itemsNum_-1)) {
      if (0 < (*sorter_)(GetRecord(recId), GetRecord(sortedIndex_[order+1])))
        changed = true;
    }  
  }

  if (changed)
  {
    RemoveRecord(recId);
    InsertRecord(recId);
  }

  return XSTATUS_OK;
}//UpdateOnRecordChange


//---------------------------------------------------------------------------
// Class:     tIndex
// Method:    GetRecord
// Purpose:   Returns record from the corresponding table
// Arguments: IN recId - record ID to return
// Returns:   Pointer to record or NULL if the record is not found
//---------------------------------------------------------------------------
inline tRecord *tIndex::GetRecord(tArrayIndex recId) 
{
  return cursor_->table_->GetRecord(recId);
}

//---------------------------------------------------------------------------
// Class:     tIndex
// Method:    RemoveRecord
// Purpose:   Removes a record from the index and updates the sorted list
// Arguments: IN recId - record id to remove 
// Returns:   XSTATUS_OK if success, XSTATUS_ERROR otherwise
//---------------------------------------------------------------------------
XSTATUS tIndex::RemoveRecord(tArrayIndex recId)
{
  if (recId > size_)
  {
    PSC_TRACE_INFO(("tIndex::RemoveRecord: ERROR - recId is too big - %d", recId));
    return XSTATUS_ERROR;
  }

  // The record is not in the index anymore
  register int pos = RecordPosition(recId);
  if (pos != INVALID_ID) 
  {
    register tArrayIndex cur_rec;
    reverseMap_[recId] = INVALID_ID;
    itemsNum_--;
    for (; pos < itemsNum_; pos++)
    {
      cur_rec = sortedIndex_[pos+1];
      reverseMap_[cur_rec] = pos;
      sortedIndex_[pos] = cur_rec;
    }
    sortedIndex_[itemsNum_] = INVALID_ID;
  }
  return XSTATUS_OK;
}//RemoveRecord

//---------------------------------------------------------------------------
// Class:     tIndex
// Method:    InsertRecord
// Purpose:   Adds a record to the index and updates the sorted list
// Arguments: IN recId - record id to add
// Returns:   XSTATUS_OK if success, XSTATUS_ERROR otherwise
//---------------------------------------------------------------------------
XSTATUS tIndex::InsertRecord(tArrayIndex recId)
{
  if (itemsNum_ >= size_ || recId >= size_)
  {
    PSC_TRACE_INFO(("tIndex::InsertRecord: ERROR - recId out of scope - %d", recId));
    return XSTATUS_ERROR;
  }

  tArrayIndex pos = FindPosition(recId);

  tArrayIndex tmp_recId;
  for (int i=itemsNum_; i > pos; i--)
  {
    tmp_recId = sortedIndex_[i-1];
    sortedIndex_[i] = tmp_recId;
    reverseMap_[tmp_recId] = i;
  }
  sortedIndex_[pos] = recId;
  reverseMap_[recId] = pos;
  itemsNum_++;

  return XSTATUS_OK;
}//InsertRecord

//---------------------------------------------------------------------------
// Class:     tIndex
// Method:    FindPosition
// Purpose:   Looks for a position in sort order where new record must be 
//            added using binary search
// Arguments: IN recId - record id to add 
// Returns:   Position in the sorted list of records
//---------------------------------------------------------------------------
tArrayIndex tIndex::FindPosition(tArrayIndex recId)
{
  tArrayIndex	high, low, pos, cur_rec;
  int		retval;
  
  // If the index is empty then insert on the first place
  if (!itemsNum_)
    return 0;

  // prime a binary search  
  high = itemsNum_;
  low = 0;
  
  for (;;) {
    pos = low+(high-low)/2;
    cur_rec = sortedIndex_[pos];
    retval = (*sorter_)(GetRecord(recId), GetRecord(cur_rec));
    
    // if recId is greater, then the lowest possible pos to insert it is the next one    
    if (retval > 0) {
      low = pos + 1;
    }
    
    // if recId is less, then the highest possible pos to insert it is this one
    if (retval < 0) {
      high = pos;
    }
    
    // if new_rec is equal then we can insert it here
    if (retval == 0) {
      break;
    }
    
    if (low >= high) {
      pos = low;
      break;
    }
  }

  return pos;
}//FindPosition

/* Swap two items */
#define SWAP(a, b)      					     \
{											                 \
  register tArrayIndex _tmp = *a;  	 \
  *a = *b;				       		           \
  *b = _tmp;						               \
}

/* Discontinue quicksort algorithm when partition gets below this size. */
#define MAX_THRESH 4

/* Stack node declarations used to store unfulfilled partition obligations. */
typedef struct
{
  tArrayIndex *lo;
  tArrayIndex *hi;
} stack_node;

/* The next 4 #defines implement a very fast in-line stack abstraction. */
#define STACK_SIZE	(8 * sizeof(unsigned long int))
#define PUSH(low, high)	((void) ((top->lo = (low)), (top->hi = (high)), ++top))
#define	POP(low, high)	((void) (--top, (low = top->lo), (high = top->hi)))
#define	STACK_NOT_EMPTY	(stack < top)
#define MIN(x,y)			(((x) < (y)) ? (x) : (y))

//---------------------------------------------------------------------------
// Class:     tIndex
// Method:    QSort
// Purpose:   Sort records in the index using QuickSort. Called by Update
// Arguments:
// Returns:
//---------------------------------------------------------------------------
void tIndex::QSort()
{
  register tArrayIndex		*base_ptr;
  char				pivot_buffer[sizeof(tArrayIndex)];
  size_t			total_elems;

  total_elems = itemsNum_;

  if (total_elems == 0)
    return;

  base_ptr = sortedIndex_;

  if (total_elems > MAX_THRESH)
  {
    tArrayIndex *lo = base_ptr;
    tArrayIndex *hi = &lo[total_elems - 1];
    /* Largest size needed for 32-bit int!!! */
    stack_node stack[STACK_SIZE];
    stack_node *top = stack + 1;
    
    while (STACK_NOT_EMPTY)
    {
      tArrayIndex *left_ptr;
      tArrayIndex *right_ptr;
      
      char *pivot = pivot_buffer;
      
      /* Select median value from among LO, MID, and HI. Rearrange
	     LO and HI so the three values are sorted. This lowers the
       probability of picking a pathological pivot value and
	     skips a comparison for both the LEFT_PTR and RIGHT_PTR. */
      
      tArrayIndex *mid = lo + ((hi - lo) >> 1);
      
      if ((*sorter_)(GetRecord(*mid), GetRecord(*lo)) < 0)
        SWAP (mid, lo);
      if ((*sorter_)(GetRecord(*hi), GetRecord(*mid)) < 0)
        SWAP (mid, hi)
        else
        goto jump_over;
      if ((*sorter_)(GetRecord(*mid), GetRecord(*lo)) < 0)
        SWAP (mid, lo);
jump_over:;
          *pivot = *mid;
          pivot = pivot_buffer;
          
          left_ptr  = lo + 1;
          right_ptr = hi - 1;
          
          /* Here's the famous ``collapse the walls'' section of quicksort.
          Gotta like those tight inner loops!  They are the main reason
          that this algorithm runs much faster than others. */
          do
          {
            while ((*sorter_)(GetRecord(*left_ptr), GetRecord(*pivot)) < 0)
              left_ptr ++;
            
            while ((*sorter_)(GetRecord(*pivot), GetRecord(*right_ptr)) < 0)
              right_ptr --;
            
            if (left_ptr < right_ptr)
            {
              SWAP (left_ptr, right_ptr);
              left_ptr ++;
              right_ptr --;
            }
            else if (left_ptr == right_ptr)
            {
              left_ptr ++;
              right_ptr --;
              break;
            }
          }
          while (left_ptr <= right_ptr);
          
          /* Set up pointers for next iteration.  First determine whether
          left and right partitions are below the threshold size.  If so,
          ignore one or both.  Otherwise, push the larger partition's
          bounds on the stack and continue sorting the smaller one. */
          
          if ((size_t) (right_ptr - lo) <= MAX_THRESH)
          {
            if ((size_t) (hi - left_ptr) <= MAX_THRESH)
              /* Ignore both small partitions. */
              POP (lo, hi);
            else
              /* Ignore small left partition. */
              lo = left_ptr;
          }
          else if ((size_t) (hi - left_ptr) <= MAX_THRESH)
            /* Ignore small right partition. */
            hi = right_ptr;
          else if ((right_ptr - lo) > (hi - left_ptr))
          {
            /* Push larger left partition indices. */
            PUSH (lo, right_ptr);
            lo = left_ptr;
          }
          else
          {
            /* Push larger right partition indices. */
            PUSH (left_ptr, hi);
            hi = right_ptr;
          }
    }
  }
  
  /* Once the BASE_PTR array is partially sorted by quicksort the rest
  is completely sorted using insertion sort, since this is efficient
  for partitions below MAX_THRESH size. BASE_PTR points to the beginning
  of the array to sort, and END_PTR points at the very last element in
  the array (*not* one beyond it!). */
  
  
  {
    tArrayIndex *const end_ptr = &base_ptr[total_elems - 1];
    tArrayIndex *tmp_ptr = base_ptr;
    tArrayIndex *thresh = MIN(end_ptr, base_ptr + MAX_THRESH);
    register tArrayIndex *run_ptr;
    
    /* Find smallest element in first threshold and place it at the
    array's beginning.  This is the smallest array element,
    and the operation speeds up insertion sort's inner loop. */
    
    for (run_ptr = tmp_ptr + 1; run_ptr <= thresh; run_ptr ++)
      if ((*sorter_)(GetRecord(*run_ptr), GetRecord(*tmp_ptr)) < 0)
        tmp_ptr = run_ptr;
      
    if (tmp_ptr != base_ptr)
      SWAP (tmp_ptr, base_ptr);
      
    /* Insertion sort, running from left-hand-side up to right-hand-side.  */
    
    run_ptr = base_ptr + 1;
    while ((++run_ptr) <= end_ptr)
    {
      tmp_ptr = run_ptr - 1;
      while ((*sorter_)(GetRecord(*run_ptr), GetRecord(*tmp_ptr)) < 0)
        tmp_ptr --;
      
      tmp_ptr ++;
      if (tmp_ptr != run_ptr)
      {
        tArrayIndex c = *run_ptr;
        tArrayIndex *hi, *lo;
        
        for (hi = lo = run_ptr; (--lo) >= tmp_ptr; hi = lo)
          *hi = *lo;
        
        *hi = c;
      }
    }
  }
}//QSort

//---------------------------------------------------------------------------
// Class:     tIndex
// Method:    Close
// Purpose:   Closes the index. Part of cursor close operation
// Arguments:
// Returns:
//---------------------------------------------------------------------------
void tIndex::Close()
{
  itemsNum_ = 0;
  sorter_ = NULL;
  filter_ = NULL;
  for (int i=0; i<size_; i++)
    sortedIndex_[i] = reverseMap_[i] = INVALID_ID;
}//Close

//---------------------------------------------------------------------------
// Class: tIndex
// Method: FindMinAfterCurrent
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
unsigned short tIndex::FindMinAfterCurrent(unsigned short currentRec, tSorterFunc sort_func)
{
  int not_empty = XSTATUS_OK;
  unsigned short current_rec = currentRec;
  unsigned short next_rec = XPROGHANDLE_ILLEGAL;
  tRecord* record1;
  tRecord* record2;
  
  unsigned short min_record_id = XPROGHANDLE_ILLEGAL;

  if (currentRec == XPROGHANDLE_ILLEGAL)
     not_empty = GetFirst(&current_rec);
  else
    current_rec = currentRec;

  do
  {
    record1 = GetRecord(tArrayIndex(current_rec));
    min_record_id = current_rec;

    not_empty = GetNext(current_rec, &next_rec);
    if (not_empty != XSTATUS_OK)
      break;
    
    record2 = GetRecord(tArrayIndex(next_rec));

    if (!record1 || !record2)
      break;

    if(sort_func(record1, record2) > 0)
      min_record_id = next_rec;

    current_rec = next_rec;
  }while(1);

  return min_record_id;
}//FindMinAfterCurrent

//---------------------------------------------------------------------------
// Class: tIndex
// Method: FindMaxBeforeCurrent
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
unsigned short tIndex::FindMaxBeforeCurrent(unsigned short currentRec, tSorterFunc sort_func)
{
  int not_empty = XSTATUS_OK;
  unsigned short current_rec = currentRec;
  unsigned short prev_rec = XPROGHANDLE_ILLEGAL;
  tRecord* record1;
  tRecord* record2;
  
  unsigned short max_record_id = XPROGHANDLE_ILLEGAL;

  if (currentRec == XPROGHANDLE_ILLEGAL)
     not_empty = GetFirst(&current_rec);
  else
    current_rec = currentRec;

  record1 = GetRecord(tArrayIndex(current_rec));
  max_record_id = current_rec;

  do
  {
    not_empty = GetPrev(current_rec, &prev_rec);

    if (not_empty != XSTATUS_OK)
      break;
    
    record2 = GetRecord(tArrayIndex(prev_rec));

    if (!record1 || !record2)
      break;

    if(sort_func(record2, record1) > 0)
      max_record_id = prev_rec;

    current_rec = prev_rec;
  }while(1);

  return max_record_id;
}//FindMaxBeforeCurrent


//---------------------------------------------------------------------------
// Class:     tCursor
// Method:    tCursor
// Purpose:   Constructor
// Arguments: 
// Returns:
//---------------------------------------------------------------------------
tCursor::tCursor()
:table_(NULL)
,index_(NULL)
,client_(XCLIENT_ILLEGAL_ID)
,inUse_(false)
,isOpened_(false)
{
  memset(name_,0, MAX_INDEX_NAME_LENGTH);
}

//---------------------------------------------------------------------------
// Class:     tCursor
// Method:    Init
// Purpose:   Initializes references. The method is for internal use only. 
// Arguments: IN index - corresponding index
//               table - corresponding table
// Returns:   
//---------------------------------------------------------------------------
void tCursor::Init(tIndex *index, tTable *table) 
{
  index_ = index;
  table_ = table;
  currentFilter_ = E_XFILTER_NONE;
  currentSorter_ = E_XSORT_TIME;
}//Init

//---------------------------------------------------------------------------
// Class: tCursor
// Method: SetClient
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
XSTATUS tCursor::SetClient(XCLIENT_ID client) 
{
  if (client == XCLIENT_ILLEGAL_ID)
    return XSTATUS_ERROR;
  client_ = client; 
  return XSTATUS_OK;
}//SetClient;

//---------------------------------------------------------------------------
// Class:     tCursor
// Method:    Open
// Purpose:   Opens cursor and builds the index. The method must be called 
//            after allocating the cursor from its table
// Arguments: IN filter - filter function to filter table entries               
//               sorter - sort function to sort table entries 
// Returns:   XSTATUS_OK - if the index is successfully built              
//            XSTATUS_ERROR - otherwise   
//---------------------------------------------------------------------------
XSTATUS tCursor::Open(tFilterFunc filter, tSorterFunc sorter)
{
  if (!filter || !sorter)
    PSC_TRACE_RETURN_ERROR(("!!!FATAL ERROR!!! sorter or filter undefined."),XSTATUS_ERROR)

  index_->SetFilter(filter);
  index_->SetSorter(sorter);
  index_->Update();
  isOpened_ = true;
  
  return XSTATUS_OK;
}//Open

//---------------------------------------------------------------------------
// Class:     tCursor
// Method:    Close
// Purpose:   Closes cursor and corresponding index. After this call the   
//            cursor and the corresponding tIndex object can not be used
// Arguments: 
// Returns:   XSTATUS_OK if successfully closed, XSTATUS_ERROR otherwise  
//---------------------------------------------------------------------------
XSTATUS tCursor::Close() 
{
  if (InUse() == true)
  {
    InUse(false);
    isOpened_ = false;
    client_ = XCLIENT_ILLEGAL_ID;
    currentFilter_ = E_XFILTER_NONE;
    currentSorter_ = E_XSORT_TIME;

    index_->Close();
    return XSTATUS_OK;
  }
  PSC_TRACE_WARNING(("tCursor::Close: cursor already closed"));
  return XSTATUS_ERROR;
}//Close
