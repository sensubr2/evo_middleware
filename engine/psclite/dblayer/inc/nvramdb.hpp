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
*  Project Name        :  PSClite
*  Task/Module Name    :  PSClite
*  File Name           :  NvramDB.h
*  Author              :  IBRISKMA
*  Originated          :  2005/01/17 17:10:57 GMT
*
******************************************************************************/

#ifndef NVRAM_DB_H
#define NVRAM_DB_H

extern "C" 
{
#include <type.h>
#include <apitype.h>
#include <xtvtypes.h>
#include <apinvram.h>
}

#include "nonvolatiledb.hpp"

#define PSC_NVRAM_LAST_WEAKUP_TIME_SIZE  (sizeof(unsigned long))
#define PSC_NVRAM_CATALOG_UNIQUE_ID_SIZE (sizeof(unsigned short))

// List of all scalar variables stored in NVRAM 
typedef enum _NVRAM_FIELD_ID
{
  E_LAST_WAKEUP_TIME = 1,
  E_CATALOG_UNIQUE_COUNTER
} NVRAM_FIELD_ID;

/*
// Statuses of NVRAM 
typedef enum _tNvramStatus
{
  E_NVRAM_CLOSED = 0,                // Means it was not initialized 
  E_NVRAM_ALLOCATION_FAILED,         // Initialization failed for some reason 
  E_NVRAM_OPEN                       // Initialized successful 
} tNvramStatus;
*/
//-----------------------------------------------------------------------
//Class name:  tNvramTable
//Description: This class is used as an interface to abstract NVRAM table. 
//             It implements all general functionality which is common 
//             to all tables. 
//Base class:
// -----------------------------------------------------------------------
class tNvramTable : public tNonVolatileTable
{
public:    
  tNvramTable(unsigned short entrySize
             ,unsigned short maxEntrySize
             ,unsigned short tableSize
             ,unsigned short maxTableSize
             ,unsigned long offset
             ,NVRAM_AREA_TYPE handle);

  static tNvramTable *GetCatalogTable(NVRAM_AREA_TYPE handle = (NVRAM_AREA_TYPE)0);
  static tNvramTable *GetSignupTable(NVRAM_AREA_TYPE handle = (NVRAM_AREA_TYPE)0);
  static tNvramTable *GetSuppressTable(NVRAM_AREA_TYPE handle = (NVRAM_AREA_TYPE)0);
protected:
  NVRAM_AREA_TYPE handle_;

  virtual XSTATUS APIRead(unsigned short addr, unsigned short data_length, void* data_addr);
  virtual XSTATUS APIWrite(unsigned short addr, unsigned short data_length, void* data_addr);
};//tNvramTable

//  This class provides some global static methods for NVRAM        
//  and is responsible for allocating NVRAM area                    
class tNvramDb {
public:
  //  Initialization of NVRAM. This method must be called as a first
  static XSTATUS Init();
  
  //  Writes a scalar value to NVRAM                                
  static XSTATUS SetField(_in_ unsigned long fieldId, _in_ void* data, _in_ unsigned short dataSize);
  
  //  Reads a scalar value from NVRAM                               
  static XSTATUS GetField(_in_ unsigned long fieldId, _out_ void* data, _in_out_ unsigned short* dataSize);
    
private:
  //tNvramStatus   status_;
  //long           nvramArea_;
  //unsigned long  areaSize_;

  // Allocates the nvram area
  XSTATUS Allocate(_in_ long nvramArea, _in_ unsigned short size);
  
  static tNvramDb pscDb;
};
  
#endif
