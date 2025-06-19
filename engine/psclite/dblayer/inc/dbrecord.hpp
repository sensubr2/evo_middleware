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
*  File Name           :  DBRecord.hpp
*  Author              :  mrochkin
*  Originated          :  2005/03/30 11:32:49 GMT
*
******************************************************************************/

#ifndef DB_RECORD_HPP_
#define DB_RECORD_HPP_

extern "C"
{
#include <type.h>
#include <xtvtypes.h>
}
#ifdef ENABLE_LP64_SUPPORT
#include <stdint.h>
#endif /*ENABLE_LP64_SUPPORT*/


#ifdef ENABLE_LP64_SUPPORT
typedef uint32_t  tRecordUniqueId; //changing to 64 bit long not requied as donot want to change the flow
#else
typedef unsigned long  tRecordUniqueId;
#endif /* ENABLE_LP64_SUPPORT*/

#define GET_HANDLE_FROM_UNIQUE_ID(uniqueId)  ((tArrayIndex)(uniqueId & 0xFF))
#define INVALID_ID   0xFF

class tPropertyLookupTable;
class tLookupItem;

// Status of tRecord 
enum _tRecordStatus {
  E_RECORD_STATUS_ILLEGAL      = 0,   // Record is not in use         
  E_RECORD_STATUS_TEMPORARY    = 1,   // Record exists in RAM only    
  E_RECORD_STATUS_SYNCHRONIZED = 2,   // Synchronized with NVRAM      
  E_RECORD_STATUS_MODIFIED     = 3    // Not synchronized with NVRAM 
};

//-----------------------------------------------------------------------
//Class name:  tRecordFields
//Description: These are common fields of all records. 
//             This struct will be part of any record 
//Base class:
// -----------------------------------------------------------------------
class tRecordFields 
{
public:
  bool inUse_;                  // Indicates if the record is allocated        
  tRecordUniqueId uniqueId_;    // Unique ID of the record (2 bytes running id 
                                //    + 2 bytes position in array)             
  unsigned char status_;        // Record status tRecordStatus                 
  bool requiresUpdate_;         // Indicates that all indices must be updated  
                                //    due to change of this record             
  unsigned char nvramSlot_;     // Slot in NVRAM where this record is stored   
  unsigned char acquisitionRequired_; //Indicates that item after reboot lost all non-persistant field
  bool ffsFieldsChanged_;       //Indicate do we need to flash data to the FFS
  unsigned char ffsSlot_;       //ffs slot number

  virtual unsigned short GetNvramEntrySize() = 0;
  virtual void LoadNvramEntry(const unsigned char *buf) = 0;
  virtual void StoreNvramEntry(unsigned char *buf) = 0;
  
  virtual unsigned short GetFlashEntrySize() {return 0;}
  virtual void LoadFlashEntry(const unsigned char*) {}
  virtual void StoreFlashEntry(unsigned char*) {}

  
  tRecordFields();
};//tRecordFields

//-----------------------------------------------------------------------
//Class name:  tRecord
//Description: General implementation of database record 
//Base class:
//-----------------------------------------------------------------------
class tRecord
{
public:
  friend class tTable;
  friend class tCatalogDBTable;
  friend class tClientDBTable;
  friend class tSignupDBTable;
  friend class tSuppressDBTable;

  bool InUse () const {return fields_->inUse_;}

  tRecordUniqueId UniqueId() const {return fields_->uniqueId_;};

  unsigned char Status() const {return fields_->status_;};

  bool RequiresUpdate() const {return fields_->requiresUpdate_;};

  unsigned char Slot() const {return fields_->nvramSlot_;};
  unsigned char FFSSlot() const {return fields_->ffsSlot_;}

  XSTATUS GetPropChar(unsigned short property, unsigned char *value) const;
  XSTATUS GetPropShort(unsigned short property, unsigned short *value) const;
  XSTATUS GetPropLong(unsigned short property, unsigned long *value) const;
  XSTATUS GetPropBool(unsigned short property, bool *value) const;
  XSTATUS GetPropString(unsigned short property, char *buf, unsigned short size=0) const;
  XSTATUS GetPropData(unsigned short property, unsigned char *buf, unsigned short* size) const;
  
  XSTATUS SetPropChar(unsigned short property, unsigned char value);
  XSTATUS SetPropShort(unsigned short property, unsigned short value);
  XSTATUS SetPropLong(unsigned short property, unsigned long value);
  XSTATUS SetPropNumber(unsigned short property, unsigned long value);
  XSTATUS SetPropBool(unsigned short property, bool value);
  XSTATUS SetPropString(unsigned short property, const char *buf);
  XSTATUS SetPropData(unsigned short property, const unsigned char* buf, unsigned short* size);
  
  XSTATUS Clean(); // Clears record - removes the record from the table 

  unsigned char *GetFieldsBuffer() const {return (unsigned char *)fields_;}

  unsigned short GetNvramEntrySize();

  void LoadNvramEntry(const unsigned char *buf);
  void StoreNvramEntry(unsigned char *buf);
  unsigned short GetFlashEntrySize();
  void LoadFlashEntry(const unsigned char *buf);
  void StoreFlashEntry(unsigned char *buf);

  unsigned char& AcquisitionRequired() {return fields_->acquisitionRequired_;}
  bool FFSFieldsChanged() const {return fields_->ffsFieldsChanged_;}
  void FFSFieldsChanged(bool chng) {fields_->ffsFieldsChanged_ = chng;}

protected:
  tPropertyLookupTable *lookupTable_;  // Reference to fields lookup table  
  tRecordFields *fields_;              // buffer with all the fields data   
  unsigned short fieldsSize_;          // Size of fields buffer             

  // Checks during one of the SetProp functions if the set requires to update
  // indices and nvram
  inline void CompleteSetOperation(const tLookupItem *item);

public:
  void Init(tPropertyLookupTable *lookupTable, tRecordFields *fields, unsigned short size);
protected:
  void InUse(bool inUse) {fields_->inUse_ = inUse;}
  void UniqueId(tRecordUniqueId uniqueId) {fields_->uniqueId_ = uniqueId;};
  void Status(unsigned char status) {fields_->status_ = status;};
  void RequiresUpdate(bool requiresUpdate) {fields_->requiresUpdate_ = requiresUpdate;};
  void Slot(unsigned char slot) {fields_->nvramSlot_ = slot;};
  void FFSSlot(unsigned char slot) {fields_->ffsSlot_ = slot;};
};//tRecord

// Types of properties 
enum _tLookupItemType {
  E_LOOKUP_ITEM_TYPE_INVALID = 0,
  E_LOOKUP_ITEM_TYPE_CHAR    = 1,
  E_LOOKUP_ITEM_TYPE_SHORT   = 2,
#ifdef ENABLE_LP64_SUPPORT
  E_LOOKUP_ITEM_TYPE_INT     = 3,
  E_LOOKUP_ITEM_TYPE_LONG    = 4,
  E_LOOKUP_ITEM_TYPE_BOOL    = 5,
  E_LOOKUP_ITEM_TYPE_STRING  = 6,
  E_LOOKUP_ITEM_TYPE_DATA    = 7,
  E_LOOKUP_ITEM_TYPE_NUMBER  = 255    // This value is used in initialization

#else
  E_LOOKUP_ITEM_TYPE_LONG    = 3,
  E_LOOKUP_ITEM_TYPE_BOOL    = 4,
  E_LOOKUP_ITEM_TYPE_STRING  = 5,
  E_LOOKUP_ITEM_TYPE_DATA    = 6,
  E_LOOKUP_ITEM_TYPE_NUMBER  = 255    // This value is used in initialization 
                                      // of property for automatic detection 
                                      // of number type according to the size
#endif
};

//-----------------------------------------------------------------------
//Class name: tLookupItem
//Description: This structure describes single property of the table
//Base class:
//-----------------------------------------------------------------------
class tLookupItem
{
public:
  friend class tCatalogDBTable;
  friend class tClientDBTable;
  friend class tSignupDBTable;
  friend class tSuppressDBTable;

  inline unsigned short Offset() const {return offset_;}
  inline unsigned short Size() const {return size_;}
  inline unsigned char PropType() const {return propType_;}
  inline bool RequiresUpdate() const {return requiresUpdate_;}
  inline bool IsPersistent() const {return isPersistent_;}
  inline bool IsFFSFiled() const {return ffsField_;}
protected:
  unsigned short offset_;       // start offset of the property                 
  unsigned short size_;         // size of the property                         
  unsigned char propType_;      // type of the property of type tLookupItemType 
  bool requiresUpdate_;         // Indicate if change of the property requires  
                                //    update of all indices                     
  bool isPersistent_;           // Indicates if the field is stored in some non-volatile storage
  bool ffsField_;

  void Init(unsigned short offset
           ,unsigned short size
           ,unsigned char propType
           ,bool requiresUpdate
           ,bool isPersistent
           ,bool ffsField = false);
};//tLookupItem

//-----------------------------------------------------------------------
//Class name:  tPropertyLookupTable
//Description: tPropertyLookupTable contains information about 
//             all properties of one DB table 
//Base class:
//-----------------------------------------------------------------------
class tPropertyLookupTable
{
public:
  friend class tCatalogDBTable;
  friend class tClientDBTable;
  friend class tSignupDBTable;
  friend class tSuppressDBTable;

  // Looks for the given property
  const tLookupItem *Find(unsigned short property) const;

  unsigned short Size() {return mapSize_;}

protected:
  tLookupItem *map_;             // Array with properties description  
  unsigned short mapSize_;       // Size of the array                  

  // Initializes the table with lookup items map
  void Init(unsigned short size, tLookupItem *map);  
};//tPropertyLookupTable

#endif // DB_RECORD_HPP_
