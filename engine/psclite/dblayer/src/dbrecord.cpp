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
*  File Name           :  DBRecord.cpp
*  Author              :  mrochkin
*  Originated          :  2005/03/30 11:32:56 GMT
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
#include "dbrecord.hpp"
#include "dbindex.hpp"
#include "dbtable.hpp"

COMPONENT_TYPE(TRACE_DB)

tRecordFields::tRecordFields()
{
}
//---------------------------------------------------------------------------
// Class: tRecord
// Method: Init
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
void tRecord::Init(tPropertyLookupTable *lookup_table, tRecordFields *fields, 
                   unsigned short size)
{
  lookupTable_ = lookup_table;
  fields_ = fields;
  fieldsSize_ = size;
  fields_->inUse_ = false;
  fields_->uniqueId_ = 0;
  fields_->requiresUpdate_ = false;
  fields_->nvramSlot_ = 0;
  fields_->status_ = E_RECORD_STATUS_ILLEGAL;
}

//---------------------------------------------------------------------------
// Class:     tRecord
// Method:    GetPropBool
// Purpose:   
// Arguments:
// Returns:
//---------------------------------------------------------------------------
XSTATUS tRecord::GetPropBool(unsigned short property, bool *value) const
{
  if (!value)
    return XSTATUS_PARAM_ERROR;
  const tLookupItem *item = lookupTable_->Find(property);
  if (!item)
      PSC_TRACE_RETURN_ERROR(("tRecord::GetPropBool: property %d is not supported by PSClite", property), XCATALOG_WARN_NOT_SUPPORTED);

  if (item->PropType() == E_LOOKUP_ITEM_TYPE_BOOL)
  {
    *value = *(bool *)(GetFieldsBuffer() + item->Offset());
    return XSTATUS_OK;
  }
  
  PSC_TRACE_RETURN_ERROR(("tRecord::GetPropBool: property %d is not defined as XBOOL", property), XSTATUS_ERROR);
}//GetPropBool

//---------------------------------------------------------------------------
// Class: tRecord
// Method: GetPropChar
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
XSTATUS tRecord::GetPropChar(unsigned short property, unsigned char *value) const
{
  if (!value)
    return XSTATUS_PARAM_ERROR;

  const tLookupItem *item = lookupTable_->Find(property);
  if (!item)

  
  switch (item->PropType()) 
  {
  case E_LOOKUP_ITEM_TYPE_BOOL:
  case E_LOOKUP_ITEM_TYPE_CHAR:
    *value = *(GetFieldsBuffer() + item->Offset());
    return XSTATUS_OK;
  default:
    PSC_TRACE_RETURN_ERROR(("tRecord::GetPropChar: property %d is not defined as XCHAR", property), XSTATUS_ERROR);
  }
  #ifdef ENABLE_LP64_SUPPORT //return_type strictly in C++ under C99
  return XSTATUS_NOT_AVAILABLE;
  #endif
}//GetPropChar

//---------------------------------------------------------------------------
// Class: tRecord
// Method: GetPropShort
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
XSTATUS tRecord::GetPropShort(unsigned short property, unsigned short *value) const
{
  if (!value)
    return XSTATUS_PARAM_ERROR;

  const tLookupItem *item = lookupTable_->Find(property);
  if (!item)

  
  switch (item->PropType()) 
  {
  case E_LOOKUP_ITEM_TYPE_BOOL:
  case E_LOOKUP_ITEM_TYPE_CHAR:
    *value = *(GetFieldsBuffer() + item->Offset());
    break;
  case E_LOOKUP_ITEM_TYPE_SHORT:
    *value = *((unsigned short *)(GetFieldsBuffer() + item->Offset()));
    break;
  default:
    PSC_TRACE_RETURN_ERROR(("tRecord::GetPropShort: property %d has is not defined as XSHORT", property), XSTATUS_ERROR);
  }

  return XSTATUS_OK;  
}//GetPropShort

//---------------------------------------------------------------------------
// Class: tRecord
// Method: GetPropLong
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
XSTATUS tRecord::GetPropLong(unsigned short property, unsigned long *value) const
{
  if (!value)
    return XSTATUS_PARAM_ERROR;

  const tLookupItem *item = lookupTable_->Find(property);
  if (!item)
    PSC_TRACE_RETURN_ERROR(("tRecord::GetPropLong: property %d is not supported by PSClite", property), XCATALOG_WARN_NOT_SUPPORTED);
#ifdef ENABLE_LP64_SUPPORT
  if (item != NULL)
#endif
{
      switch (item->PropType()) 
      {
      case E_LOOKUP_ITEM_TYPE_BOOL:
      case E_LOOKUP_ITEM_TYPE_CHAR:
        *value = *(GetFieldsBuffer() + item->Offset());
        break;
      case E_LOOKUP_ITEM_TYPE_SHORT:
        *value = *((unsigned short *)(GetFieldsBuffer() + item->Offset()));
        break;
#ifdef ENABLE_LP64_SUPPORT
      case E_LOOKUP_ITEM_TYPE_INT:
        *value = *((unsigned int *)(GetFieldsBuffer() + item->Offset()));
        break;
#endif
      case E_LOOKUP_ITEM_TYPE_LONG:
        *value = *((unsigned long *)(GetFieldsBuffer() + item->Offset()));
        break;
      default:
        PSC_TRACE_RETURN_ERROR(("tRecord::GetPropLong: property %d is not defined as XLONG", property), XSTATUS_ERROR)
      }
} 
  return XSTATUS_OK;
}//GetPropLong

//---------------------------------------------------------------------------
// Class: tRecord
// Method: GetPropString
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
XSTATUS tRecord::GetPropString(unsigned short property, char *buf, unsigned short size) const
{
  if (!buf)
    return XCATALOG_ERR_NULL_POINTER;

  const tLookupItem *item = lookupTable_->Find(property);
  if (!item)


  if (item->PropType() == E_LOOKUP_ITEM_TYPE_STRING && (item->Size() <= size || size==0)) {
    memcpy(buf, (char *)(GetFieldsBuffer() + item->Offset()), item->Size());
    return XSTATUS_OK;
  }
  
  PSC_TRACE_RETURN_ERROR(("tRecord::GetPropString: property %d is not defined as XSTRING", property), XSTATUS_ERROR)
}//GetPropString

//---------------------------------------------------------------------------
// Class: tRecord
// Method: GetPropData
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
XSTATUS tRecord::GetPropData(unsigned short property, unsigned char *buf, unsigned short* size) const
{
  if (!buf)
    return XSTATUS_PARAM_ERROR;

  const tLookupItem *item = lookupTable_->Find(property);
  if (!item)

  
  if (item->PropType() != E_LOOKUP_ITEM_TYPE_DATA)
    PSC_TRACE_RETURN_ERROR(("tRecord::GetPropData: property %d is not defined as XDATA", property), XCATALOG_ERR_INVALID_PARAMS)

  if ((*size) > item->Size())
    (*size) = item->Size();
  else if((*size) < item->Size())
    PSC_TRACE_INFO(("tRecord::GetPropData: Warning! Stored data bigger then required. Copied partially."))

  memcpy(buf, GetFieldsBuffer() + item->Offset(), *size);
  return XSTATUS_OK;
}//GetPropData

//---------------------------------------------------------------------------
// Class:     tRecord
// Method:    CompleteSetOperation
// Purpose:   Checks during one of the SetProp functions if the set requires 
//            to update indices and nvram
// Arguments: IN - lookup item for the modified property
//---------------------------------------------------------------------------
inline void tRecord::CompleteSetOperation(const tLookupItem *item)
{

  if (item->RequiresUpdate())
    fields_->requiresUpdate_ = true;
  
  if (fields_->status_ == E_RECORD_STATUS_SYNCHRONIZED && item->IsPersistent())
    fields_->status_ = E_RECORD_STATUS_MODIFIED;

  if(item->IsFFSFiled())
    fields_->ffsFieldsChanged_ = true;

}//CompleteSetOperation

//---------------------------------------------------------------------------
// Class: tRecord
// Method: SetPropBool
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
XSTATUS tRecord::SetPropBool(unsigned short property, bool value)
{
  const tLookupItem *item = lookupTable_->Find(property);
  if (!item) 

  if (item->PropType() != E_LOOKUP_ITEM_TYPE_BOOL)
    PSC_TRACE_RETURN_ERROR(("tRecord::SetPropBool: property %d is not define as XBOOL", property), XSTATUS_ERROR)

  memcpy(GetFieldsBuffer() + item->Offset(), &value, sizeof(value));
  
  CompleteSetOperation(item);

  return XSTATUS_OK;
}//SetPropBool

//---------------------------------------------------------------------------
// Class: tRecord
// Method: SetPropChar
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
XSTATUS tRecord::SetPropChar(unsigned short property, unsigned char value)
{
  const tLookupItem *item = lookupTable_->Find(property);
  if (!item) 

  if(item->PropType() != E_LOOKUP_ITEM_TYPE_CHAR)
    PSC_TRACE_RETURN_ERROR(("tRecord::SetPropChar: property %d is not define as XCHAR"), XSTATUS_ERROR)
  memcpy(GetFieldsBuffer() + item->Offset(), &value, sizeof(value));

  CompleteSetOperation(item);
  
  return XSTATUS_OK;
}//SetPropChar

//---------------------------------------------------------------------------
// Class: tRecord
// Method: SetPropShort
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
XSTATUS tRecord::SetPropShort(unsigned short property, unsigned short value)
{
  const tLookupItem *item = lookupTable_->Find(property);
  if (!item)

  if(item->PropType() != E_LOOKUP_ITEM_TYPE_SHORT)
    PSC_TRACE_RETURN_ERROR(("tRecord::SetPropShort: property %d is not define as XSHORT"), XSTATUS_ERROR)
  
  memcpy(GetFieldsBuffer() + item->Offset(), &value, sizeof(value));
  
  CompleteSetOperation(item);
  
  return XSTATUS_OK;
}//SetPropShort

//---------------------------------------------------------------------------
// Class: tRecord
// Method: SetPropLong
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
XSTATUS tRecord::SetPropLong(unsigned short property, unsigned long value)
{
  const tLookupItem *item = lookupTable_->Find(property);
  if (!item)

  if(item->PropType() != E_LOOKUP_ITEM_TYPE_LONG)
    PSC_TRACE_RETURN_ERROR(("tRecord::SetPropLong: property %d is not define as XULONG"), XSTATUS_ERROR)
  
  memcpy(GetFieldsBuffer() + item->Offset(), &value, sizeof(value));
  
  CompleteSetOperation(item);
  
  return XSTATUS_OK;
}//SetPropLong

//---------------------------------------------------------------------------
// Class:     tRecord
// Method:    SetPropNumber
// Purpose:   Enables to set any numerical property
// Arguments: 
//---------------------------------------------------------------------------
XSTATUS tRecord::SetPropNumber(unsigned short property, unsigned long value)
{
  const tLookupItem *item = lookupTable_->Find(property);
  if (!item)
    PSC_TRACE_RETURN_ERROR(("tRecord::SetPropNumber: property %d is not supported by PSClite", property), XCATALOG_WARN_NOT_SUPPORTED);

  switch (item->PropType()) 
  {
#ifdef ENABLE_LP64_SUPPORT
  case E_LOOKUP_ITEM_TYPE_INT:
    memcpy(GetFieldsBuffer() + item->Offset(), &value, sizeof(value));
    break;


  case E_LOOKUP_ITEM_TYPE_LONG:
    memcpy(GetFieldsBuffer() + item->Offset(), &value, sizeof(value));
    break;

#else
  case E_LOOKUP_ITEM_TYPE_LONG:
    memcpy(GetFieldsBuffer() + item->Offset(), &value, sizeof(value));
    break;
#endif
  case E_LOOKUP_ITEM_TYPE_SHORT:
    {
      unsigned short val = (unsigned short) value;
      memcpy(GetFieldsBuffer() + item->Offset(), &val, sizeof(val));
      break;
    }
  case E_LOOKUP_ITEM_TYPE_CHAR: 
    {
      unsigned char val = (unsigned char) value;
      memcpy(GetFieldsBuffer() + item->Offset(), &val, sizeof(val));
      break;
    }
  default:
    PSC_TRACE_RETURN_ERROR(("tRecord::SetPropNumber: property %d is not defined as NUMERIC type", property),XSTATUS_ERROR)
  }  
  CompleteSetOperation(item);  
  return XSTATUS_OK;  
}//SetPropNumber

//---------------------------------------------------------------------------
// Class: tRecord
// Method: SetPropString
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
XSTATUS tRecord::SetPropString(unsigned short property, const char *buf)
{
  if (!buf)
    return XSTATUS_PARAM_ERROR;
  const tLookupItem *item = lookupTable_->Find(property);
  if (!item)

  if(item->PropType() != E_LOOKUP_ITEM_TYPE_STRING)
    PSC_TRACE_RETURN_ERROR(("tRecord::SetPropString: property %d is not define as XSTRING", property), XSTATUS_ERROR)

  strncpy((char *)GetFieldsBuffer() + item->Offset(), buf, item->Size());

  CompleteSetOperation(item);  
  return XSTATUS_OK;
}//SetPropString

//---------------------------------------------------------------------------
// Class: tRecord
// Method: SetPropData
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
XSTATUS tRecord::SetPropData(unsigned short property, const unsigned char *buf, unsigned short* size)
{
  const tLookupItem *item = lookupTable_->Find(property);
  if (!item)

  if(item->PropType() != E_LOOKUP_ITEM_TYPE_DATA)
    PSC_TRACE_RETURN_ERROR(("tRecord::SetPropData: property %d is not defined as XDATA", property), XSTATUS_ERROR)
  
  if ((*size) > item->Size())
  {
    PSC_TRACE_INFO(("tRecord::SetPropData: Warning! Can not set more then max length. The data is cut."))
    (*size)= item->Size();
  }

  memcpy(GetFieldsBuffer() + item->Offset(), buf, (*size));
  CompleteSetOperation(item);
  
  return XSTATUS_OK;
}//SetPropData


//---------------------------------------------------------------------------
// Class: tRecord
// Method: Clean
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
XSTATUS tRecord::Clean() 
{
  if (InUse())
  {    
    InUse(false);    
    return XSTATUS_OK;
  }
  
  PSC_TRACE_RETURN_ERROR(("tRecord::Delete: ERROR - record is not in use"), XSTATUS_ERROR)
}

//---------------------------------------------------------------------------
// Class: tRecord
// Method: GetNvramBufferSize
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
unsigned short tRecord::GetNvramEntrySize() 
{
 // return fields_->GetNvramEntrySize();
    return 0;

}//GetNvramBufferSize

//---------------------------------------------------------------------------
// Class: tRecord
// Method: GetFlashEntrySize
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
unsigned short tRecord::GetFlashEntrySize()
{
//  return fields_->GetFlashEntrySize();
    return 0;
}//GetFlashEntrySize

//---------------------------------------------------------------------------
// Class: tRecord
// Method: LoadNvramBuffer
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
void tRecord::LoadNvramEntry(const unsigned char *buf)
{
 // fields_->LoadNvramEntry(buf);
}//LoadNvramBuffer

//---------------------------------------------------------------------------
// Class: tRecord
// Method: StoreNvramBuffer
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
void tRecord::StoreNvramEntry(unsigned char *buf)
{
  //fields_->StoreNvramEntry(buf);
}//StoreNvramBuffer

//---------------------------------------------------------------------------
// Class: tRecord
// Method: LoadFlashEntry
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
void tRecord::LoadFlashEntry(const unsigned char *buf)
{
  //fields_->LoadFlashEntry(buf);
}//LoadFlashEntry

//---------------------------------------------------------------------------
// Class: tRecord
// Method: StoreFlashEntry
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
void tRecord::StoreFlashEntry(unsigned char *buf)
{
 // fields_->StoreFlashEntry(buf);
}//StoreFlashEntry

//---------------------------------------------------------------------------
// Class:     tLookupItem
// Method:    Init
// Purpose:   Initializes values of LookupItem. Sets the correct number type
//            according to the size of field
// Arguments: IN offset - offset of the field in the sturct
//               size - size of the field
//               propType - property type (for all numerical type NUMBER can be used)
//               requiresUpdate - indicates if indices update is required after 
//                                changing this field
//               isPersistent - indicates if the field is part of NVRAM
//---------------------------------------------------------------------------
void tLookupItem::Init(unsigned short offset
                      ,unsigned short size
                      ,unsigned char propType
                      ,bool requiresUpdate
                      ,bool isPersistent
                      ,bool ffsField) 
{
  offset_ = offset; 
  size_ = size; 
  propType_ = propType; 
  requiresUpdate_ = requiresUpdate; 
  isPersistent_ = isPersistent;
  ffsField_ = ffsField;

  if (propType_ == E_LOOKUP_ITEM_TYPE_NUMBER) {
    switch (size_) {
    case 1:
      propType_ = E_LOOKUP_ITEM_TYPE_CHAR;
      break;
    case 2:
      propType_ = E_LOOKUP_ITEM_TYPE_SHORT;
      break;
#ifdef ENABLE_LP64_SUPPORT
    case 4:
      propType_ = E_LOOKUP_ITEM_TYPE_INT;
      break;
    case 8:
       propType_ = E_LOOKUP_ITEM_TYPE_LONG;
       break;
#else
    case 4:
      propType_ = E_LOOKUP_ITEM_TYPE_LONG;
      break;
#endif
    default:
      PSC_TRACE_WARNING(("tLookupItem: Invalid size %d for numerical type", size));
      propType_ = E_LOOKUP_ITEM_TYPE_INVALID;
    }
  }
}


//---------------------------------------------------------------------------
// Class:     tPropertyLookupTable
// Method:    Init
// Purpose:   Initializes the table with lookup items map
// Arguments: In size - size of the lookup array                     
//               map - array witht the lookup items
// Returns:
//---------------------------------------------------------------------------
void tPropertyLookupTable::Init(unsigned short size, tLookupItem *map)
{
  mapSize_ = size;
  map_ = map;
}//Init

//---------------------------------------------------------------------------
// Class:     tLookupItem 
// Method:    Find
// Purpose:   Looks for the given property 
// Arguments: property - the number of property
// Returns:   Pointer to the lookupItem object if the property is found   
//            NULL - if the property is not found
//---------------------------------------------------------------------------
const tLookupItem *tPropertyLookupTable::Find(unsigned short property) const
{
  if (property < mapSize_ && map_[property].PropType() != E_LOOKUP_ITEM_TYPE_INVALID)
    return &map_[property];
  return (tLookupItem *)NULL;
}//Find
