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
*  File Name           :  FlashDB.hpp
*  Author              :  IBRISKMA
*  Originated          :  2005/12/6 17:10:57 GMT
*
******************************************************************************/
#ifndef FLASH_DB_HPP
#define FLASH_DB_HPP

extern "C" 
{
#include <xtvtypes.h>
#include <apiofs.h>
#include <api_cmm.h>
#include "fm.h"
}

#include "nonvolatiledb.hpp"
//-----------------------------------------------------------------------
//Class name:  tFlashTable
//Description: 
//Base class:
// -----------------------------------------------------------------------
class tFlashTable : public tNonVolatileTable
{
public:
  tFlashTable(unsigned short entrySize
             ,unsigned short maxEntrySize
             ,unsigned short tableSize
             ,unsigned short maxTableSize
             ,unsigned long offset
             ,FM_FILE* handle);

  static tNonVolatileTable* GetCatalogTable(FM_FILE* handle = 0);
  static tNonVolatileTable* GetSignupTable(FM_FILE* handle = 0);
  static tNonVolatileTable* GetSuppressTable(FM_FILE* handle = 0);
protected:
  FM_FILE handle_; //flash file handle

  virtual XSTATUS APIRead(unsigned short addr, unsigned short data_length, void* data_addr);
  virtual XSTATUS APIWrite(unsigned short addr, unsigned short data_length, void* data_addr);

};//tFlashTable


class tFlashDB
{
public:
  static XSTATUS Init();
protected:
  static XSTATUS Allocate(const char* file_name, unsigned long fileSize, FM_FILE* file_handle);
  static tFlashDB flashDB_;
};
#endif //FLASH_DB_HPP
