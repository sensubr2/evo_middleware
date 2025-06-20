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
*  File Name           :  FlashDB.c
*  Author              :  IBRISKMA
*  Originated          :  2005/12/6 17:11:02 GMT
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

#include "flashdb.hpp"

COMPONENT_TYPE(TRACE_DB)

tFlashDB tFlashDB::flashDB_;

#define PSC_FLASH_DATABASE_SIZE PSC_FLASH_ENTRY_ACTUAL_SIZE*PSC_DB_FLASH_CATALOG_ENTRIES
#define SIGNUP_FLASH_DATABASE_SIZE SIGNUP_FLASH_ENTRY_ACTUAL_SIZE*PSC_DB_FLASH_SIGNUP_ENTRIES
//---------------------------------------------------------------------------
// Class: tFlashDB
// Method: Init
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
XSTATUS tFlashDB::Init()
{
  XSTATUS status = XSTATUS_OK;
  FM_FILE catalogFile;
  FM_FILE signupFile;
  unsigned long signupSize = SIGNUP_FLASH_DATABASE_SIZE;
  unsigned long catalogSize = PSC_FLASH_DATABASE_SIZE;

  //TBD do we really need to create files or it pre-created
  status = flashDB_.Allocate("EPGS_CatalogTable.bin", catalogSize, &catalogFile);
  status = flashDB_.Allocate("EPGS_SignupTable.bin", signupSize, &signupFile);

  status |= tFlashTable::GetCatalogTable(&catalogFile)->Open();
  status |= tFlashTable::GetSignupTable(&signupFile)->Open();

  return status;
}//Init

//---------------------------------------------------------------------------
// Class: tFlashDB
// Method: Allocate
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
XSTATUS tFlashDB::Allocate(const char* file_name, unsigned long fileSize, FM_FILE* file_handle)
{
  PSC_TRACE_INFO(("tFlashDb::Allocate: open file %s with size %d", file_name, fileSize));
  UBYTE* cache = NULL;

  if (APIFMOpen((const unsigned char*)file_name,(const unsigned char*)"fr+",&fileSize, file_handle, &cache) == OK)
    return XSTATUS_OK;
  PSC_TRACE_INFO(("tFlashDB::Allocate FFS file %s doesn't exist. Creates new.", file_name))
  
  if (APIFMOpen((const unsigned char*)file_name,(const unsigned char*)"fw+",&fileSize, file_handle, &cache) == OK)
    return XSTATUS_OK;

  PSC_TRACE_RETURN_ERROR(("tFlashDB::Allocate Open FFS file %s failed.", file_name), XSTATUS_ERROR)
}//Allocate

//---------------------------------------------------------------------------
// Class:    tFlashTable
// Method:   tFlashTable
// Purpose:  Constructor of tFlashTable class.
// Arguments: IN entrySize - size of the table entry
//               tableSize - maximal number of entries in the table
//               offset - offset of the table in nvram area
//               nvramArea - number of nvram area where the table is stored
// Returns:
//---------------------------------------------------------------------------
tFlashTable::tFlashTable(unsigned short entrySize
                        ,unsigned short maxEntrySize
                        ,unsigned short tableSize
                        ,unsigned short maxTableSize
                        ,unsigned long offset
                        ,FM_FILE* handle) 
:tNonVolatileTable(entrySize,maxEntrySize,tableSize,maxTableSize,offset)
,handle_(*handle)
{
}//tFlashTable

//---------------------------------------------------------------------------
// Class: tFlashTable
// Method: GetCatalogTable
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
tNonVolatileTable* tFlashTable::GetCatalogTable(FM_FILE* handle)
{
  static tFlashTable flashTable(PSC_FLASH_ENTRY_ACTUAL_SIZE
                               ,MAX_ENTRY_SIZE
                               ,PSC_DB_FLASH_CATALOG_ENTRIES
                               ,MAX_TABLE_SIZE
                               ,0
                               ,handle);
  return &flashTable;
}//GetCatalogTable

//---------------------------------------------------------------------------
// Class: tFlashTable
// Method: GetSignupTable
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
tNonVolatileTable* tFlashTable::GetSignupTable(FM_FILE* handle)
{
  static tFlashTable flashTable(SIGNUP_FLASH_ENTRY_ACTUAL_SIZE
                               ,MAX_ENTRY_SIZE
                               ,PSC_DB_FLASH_SIGNUP_ENTRIES
                               ,MAX_TABLE_SIZE
                               ,0//in case we store FFS data in one file  - supply offset
                               ,handle);
  return &flashTable;
}//GetSignupTable

//---------------------------------------------------------------------------
// Class: tFlashTable
// Method: GetSignupTable
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
tNonVolatileTable* tFlashTable::GetSuppressTable(FM_FILE* handle)
{
  return NULL;
}//GetSignupTable

//---------------------------------------------------------------------------
// Class: tFlashTable
// Method: APIRead
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
XSTATUS tFlashTable::APIRead(unsigned short addr, unsigned short data_length, void* data_addr)
{
  PSC_TRACE_INFO(("******** tFlashTable::APIRead *******"))
  unsigned long length = 0;

  if (APIFMSeek(&handle_, addr, FM_SEEK_SET) != OK)
    PSC_TRACE_IF_ERROR_RETURN(("tFlashTable::APIRead APIFMSeek failed"), XSTATUS_ERROR)

  if(APIFMRead(data_addr, data_length, &handle_, &length) != OK)
    PSC_TRACE_IF_ERROR_RETURN(("tFlashTable::APIRead APIFMRead failed"), XSTATUS_ERROR)

  if (length != data_length)
    PSC_TRACE_IF_ERROR_RETURN(("tFlashTable::APIRead Size of actully read data is not equal to requested."), XSTATUS_ERROR)

  return XSTATUS_OK;
}//APIRead

//---------------------------------------------------------------------------
// Class: tFlashTable
// Method: APIWrite
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
XSTATUS tFlashTable::APIWrite(unsigned short addr, unsigned short data_length, void* data_addr)
{
  PSC_TRACE_INFO(("******** tFlashTable::APIWrite *******"))
  unsigned long length = 0;

  if (APIFMSeek(&handle_, addr, FM_SEEK_SET) != OK)
    PSC_TRACE_IF_ERROR_RETURN(("tFlashTable::APIRead APIFMSeek failed"), XSTATUS_ERROR)

  if(APIFMWrite(data_addr, data_length, &handle_, &length) != OK)
    PSC_TRACE_IF_ERROR_RETURN(("tFlashTable::APIRead APIFMWrite failed"), XSTATUS_ERROR)

  if (length != data_length)
    PSC_TRACE_IF_ERROR_RETURN(("tFlashTable::APIRead Size of actully wrote data is not equal to requested."), XSTATUS_ERROR)

  return XSTATUS_OK;
}//APIWrite
