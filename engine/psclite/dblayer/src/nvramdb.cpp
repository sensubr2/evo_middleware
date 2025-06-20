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
*  File Name           :  NvramDB.c
*  Author              :  IBRISKMA
*  Originated          :  2005/01/17 17:11:02 GMT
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

#include "nvramdb.hpp"

COMPONENT_TYPE(TRACE_DB)

/* This is temporary buffer used to read one entry from NVRAM */
/*static unsigned char tempEntry[MAX_ENTRY_SIZE];*/

/* Some macros */
#define CALCULATE_NVRAM_OFFSET(entryId) (offset_ + entryId * entrySize_)

#define NVRAM_INUSE_BIT_MASK            (0x80)
#define NVRAM_CHECKSUM_BIT_MASK         (0x7f)
#define NVRAM_CHECKSUM_SEED             (0xCA)


#define LAST_WEAKUP_TIME_NVRAM_OFFSET \
  (PSC_DB_NVRAM_ENTRIES * PSC_NVRAM_ENTRY_ACTUAL_SIZE) \
  + (PSC_DB_SIGNUP_ENTRIES * SIGNUP_NVRAM_ENTRY_ACTUAL_SIZE) \
  + (PSC_DB_SUPPRESS_ENTRIES * SUPPRESS_NVRAM_ENTRY_ACTUAL_SIZE)
#define LAST_CATALOG_UNIQUE_ID_NVRAM_OFFSET LAST_WEAKUP_TIME_NVRAM_OFFSET + PSC_NVRAM_LAST_WEAKUP_TIME_SIZE

#define PSC_NVRAM_DATABASE_SIZE \
  (PSC_DB_NVRAM_ENTRIES * PSC_NVRAM_ENTRY_ACTUAL_SIZE) +\
  (PSC_DB_SIGNUP_ENTRIES * SIGNUP_NVRAM_ENTRY_ACTUAL_SIZE)+\
  (PSC_DB_SUPPRESS_ENTRIES * SUPPRESS_NVRAM_ENTRY_ACTUAL_SIZE)+\
  PSC_NVRAM_LAST_WEAKUP_TIME_SIZE +\
  PSC_NVRAM_CATALOG_UNIQUE_ID_SIZE

// Initialization of static data member
tNvramDb tNvramDb::pscDb;


//---------------------------------------------------------------------------
// Class:     tNvramDb
// Method:    Init
// Purpose:   Initialization of NVRAM. This method must be called as a first
//            method from this header file. It allocates the NVRAM space
// Arguments: 
// Returns:   XSTATUS_OK if succeeded, XSTATUS_ERROR otherwise
//---------------------------------------------------------------------------
PUBFUNC XSTATUS tNvramDb::Init()
{
/*
  XSTATUS status;

  status = pscDb.Allocate(PSC_AREA_NVRAM, PSC_NVRAM_DATABASE_SIZE);

  status |= tNvramTable::GetCatalogTable(PSC_AREA_NVRAM)->Open();
  status |= tNvramTable::GetSignupTable(PSC_AREA_NVRAM)->Open();
  status |= tNvramTable::GetSuppressTable(PSC_AREA_NVRAM)->Open();

  return status;
*/
  return XSTATUS_OK;
}

//---------------------------------------------------------------------------
// Class:     tNvramDb
// Method:    Allocate
// Purpose:   Allocates NVRAM from the operating system
// Arguments: IN nvramArea - NVRAM area
//               size - size of block to allocate
// Returns:   XSTATUS_OK if succeeded, XSTATUS_ERROR otherwise
//---------------------------------------------------------------------------
XSTATUS tNvramDb::Allocate(_in_ long nvramArea, _in_ unsigned short size)
{
/*This is for restricting the pslite from implementation the nvram.*/
/*
  PSC_TRACE_INFO(("tNvramDb::Allocate: area %d, size %d", nvramArea, size))

  //if (status_ != E_NVRAM_CLOSED)
  //  PSC_TRACE_RETURN_ERROR(("tNvramDb::Allocate: ERROR - db already opened"), XSTATUS_ERROR)

  //areaSize_ = size;

  if (APIRequestNVRAM((NVRAM_AREA_TYPE)nvramArea, size) != OK)
  {
    PSC_TRACE_INFO(("tNvramDb: Allocating NVRAM of size %u failed. Tryes to resize the NVRAM", PSC_NVRAM_DATABASE_SIZE));
*/
    /*if (APIResizeNVRAM((NVRAM_AREA_TYPE)nvramArea, size) != OK)*/
/*    {
      PSC_TRACE_ERROR(("tNvramDb: Resize of NVRAM of size %u failed. ", PSC_NVRAM_DATABASE_SIZE));
      //status_ = E_NVRAM_ALLOCATION_FAILED;
      return XSTATUS_ERROR;
    }
  }

*/
  /* We have obtained the required area of NVRAM  */
  /* so flag the database as open.                */
  //status_ = E_NVRAM_OPEN;

  return XSTATUS_OK;
}

//---------------------------------------------------------------------------
// Class:     tNvramDb
// Method:    SetField
// Purpose:   Writes a scalar value to NVRAM
// Arguments: IN field_id - field ID of type NVRAM_FIELD_ID
//               data - value of the field
//               data_len - length of the data to write   
// Returns:   XSTATUS_OK if succeeded, XSTATUS_ERROR otherwise
//---------------------------------------------------------------------------
XSTATUS tNvramDb::SetField(_in_ unsigned long field_id
                          ,_in_ void* data
                          ,_in_ unsigned short )
{
  STATUS result = OK;

  // TBD - validate data_size

  switch (field_id) 
  {
  case E_LAST_WAKEUP_TIME:
    result = APIWriteNVRAM(PSC_AREA_NVRAM, LAST_WEAKUP_TIME_NVRAM_OFFSET, PSC_NVRAM_LAST_WEAKUP_TIME_SIZE, data);
    break;
  case E_CATALOG_UNIQUE_COUNTER:
    result = APIWriteNVRAM(PSC_AREA_NVRAM, LAST_CATALOG_UNIQUE_ID_NVRAM_OFFSET, PSC_NVRAM_CATALOG_UNIQUE_ID_SIZE, data);
    break;
  }
  
  PSC_TRACE_IF_ERROR_RETURN(("tNvramDb::SetField APIWriteNVRAM failed field_id %d ", field_id), result)
  return XSTATUS_OK;
}


//---------------------------------------------------------------------------
// Class:     tNvramDb
// Method:    GetField
// Purpose:   Reads a scalar value from NVRAM
// Arguments: IN field_id - field ID of type NVRAM_FIELD_ID
//               data_len - length of the buffer to read the value
//            OUT data - buffer where to read the value
//                data_len - length of the data written to the buffer
// Returns:   XSTATUS_OK if succeeded, XSTATUS_ERROR otherwise
//---------------------------------------------------------------------------
XSTATUS tNvramDb::GetField(_in_ unsigned long field_id
                          ,_out_ void* data
                          ,_in_out_ unsigned short* data_size)
{
  STATUS result =OK;

  switch (field_id) 
  {
  case E_LAST_WAKEUP_TIME:
    result = APIReadNVRAM(PSC_AREA_NVRAM, LAST_WEAKUP_TIME_NVRAM_OFFSET, PSC_NVRAM_LAST_WEAKUP_TIME_SIZE, data);
    *data_size = PSC_NVRAM_LAST_WEAKUP_TIME_SIZE;
    break;
  case E_CATALOG_UNIQUE_COUNTER:
    result = APIReadNVRAM(PSC_AREA_NVRAM, LAST_CATALOG_UNIQUE_ID_NVRAM_OFFSET, PSC_NVRAM_CATALOG_UNIQUE_ID_SIZE, data);
    *data_size = PSC_NVRAM_CATALOG_UNIQUE_ID_SIZE;
    break;
  }

  PSC_TRACE_IF_ERROR_RETURN(("tNvramDb::GetField APIReadNVRAM failed field_id %d ", field_id), result)
  return XSTATUS_OK;
}


//---------------------------------------------------------------------------
// Class:    tNvramTable
// Method:   tNvramTable
// Purpose:  Constructor of tNvramTable class.
// Arguments: IN entrySize - size of the table entry
//               tableSize - maximal number of entries in the table
//               offset - offset of the table in nvram area
//               nvramArea - number of nvram area where the table is stored
// Returns:
//---------------------------------------------------------------------------
tNvramTable::tNvramTable(unsigned short entrySize
             ,unsigned short maxEntrySize
             ,unsigned short tableSize
             ,unsigned short maxTableSize
             ,unsigned long offset
             ,NVRAM_AREA_TYPE handle)
:tNonVolatileTable(entrySize, maxEntrySize, tableSize,maxTableSize, offset)
,handle_(handle)
{
}


//---------------------------------------------------------------------------
// Class:    tNvramTable
// Method:   GetCatalogTable
// Purpose:  Returns instance to the catalog table
// Arguments:
// Returns:  Pointer to the catalog table object
//---------------------------------------------------------------------------
tNvramTable *tNvramTable::GetCatalogTable(NVRAM_AREA_TYPE handle)
{
  static tNvramTable catalogTable_(PSC_NVRAM_ENTRY_ACTUAL_SIZE
                                  ,MAX_ENTRY_SIZE
                                  ,PSC_DB_NVRAM_ENTRIES
                                  ,MAX_TABLE_SIZE
                                  ,0
                                  ,handle);
  
  return &catalogTable_;
}

//---------------------------------------------------------------------------
// Class:    tNvramTable
// Method:   GetSignupTable
// Purpose:  Returns instance to the signup table
// Arguments:
// Returns:  Pointer to the signup table object
//---------------------------------------------------------------------------
tNvramTable *tNvramTable::GetSignupTable(NVRAM_AREA_TYPE handle)
{
  static tNvramTable signupTable_(SIGNUP_NVRAM_ENTRY_ACTUAL_SIZE
                                 ,MAX_ENTRY_SIZE
                                 ,PSC_DB_SIGNUP_ENTRIES
                                 ,MAX_TABLE_SIZE
                                 ,PSC_DB_NVRAM_ENTRIES * PSC_NVRAM_ENTRY_ACTUAL_SIZE
                                 ,handle);

  return &signupTable_;
}

//---------------------------------------------------------------------------
// Class:    tNvramTable
// Method:   GetSuppressTable
// Purpose:  Returns instance to the suppress table
// Arguments:
// Returns:  Pointer to the suppress table object
//---------------------------------------------------------------------------
tNvramTable *tNvramTable::GetSuppressTable(NVRAM_AREA_TYPE handle)
{
  static tNvramTable suppressTable_(SUPPRESS_NVRAM_ENTRY_ACTUAL_SIZE
                                   ,MAX_ENTRY_SIZE 
                                   ,PSC_DB_SUPPRESS_ENTRIES
                                   ,MAX_TABLE_SIZE
                                   ,PSC_DB_NVRAM_ENTRIES*PSC_NVRAM_ENTRY_ACTUAL_SIZE 
                                    +
                                    PSC_DB_SIGNUP_ENTRIES * SIGNUP_NVRAM_ENTRY_ACTUAL_SIZE
                                   ,handle);

  return &suppressTable_;
}


//---------------------------------------------------------------------------
// Class: tNvramTable
// Method: APIRead
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
XSTATUS tNvramTable::APIRead(unsigned short addr, unsigned short data_length, void* data_addr)
{
/*
  PSC_TRACE_INFO(("******** tNvramTable::APIRead *******"))

  if (APIReadNVRAM(handle_, (unsigned short)addr, data_length, data_addr) != OK)
    return XSTATUS_ERROR;
*/
  return XSTATUS_OK;
}//APIRead

//---------------------------------------------------------------------------
// Class: tNvramTable
// Method: APIWrite
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
XSTATUS tNvramTable::APIWrite(unsigned short addr, unsigned short data_length, void* data_addr)
{
/*
  PSC_TRACE_INFO(("******** tNvramTable::APIWrite *******"))

  if (APIWriteNVRAM(handle_, (unsigned short)addr, data_length, data_addr) != OK)
    return XSTATUS_ERROR;
*/
  return XSTATUS_OK;
}//APIWrite
