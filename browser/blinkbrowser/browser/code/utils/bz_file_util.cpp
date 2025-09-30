/**********************************************************************
*
* Copyright (c) Cisco Systems Inc. 2014
*
* P R O P R I E T A R Y  &  C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with any other
* associated intellectual property rights are vested in Cisco Systems and may
* not be used except in accordance with the terms of the license that you have
* entered into with Cisco Systems Inc.. Use of this material without an express
* license from Cisco Systems Inc. shall be an infringement of copyright and any
* other intellectual property rights that may be incorporated with this
* material.
*
***********************************************************************
*
* Project Name     : blink
* Task/Module Name :
* File Name        : bz_file_util.cpp
* Author           : Santosh
* Description      : Provides File operation abstraction.
*
***********************************************************************/
#include "browser/code/utils/bz_file_util.h"

#include <stdio.h>
#include <sys/stat.h>

#include "browser/code/log/bz_app_debug.h"

bool BzFileUtil::GetFileSize(const std::string& filename, size_t* size) {
  BZAPP_FUNC_TRACE0();

  bool status = true;
  struct stat st;

  int ret = stat(filename.c_str(), &st);

  if (!ret) {
    *size = st.st_size;
  } else {
    status = false;
    BZAPP_ERR() << "Unable to get size for file : " << filename;
  }

  return status;
}

bool BzFileUtil::ReadAll(const std::string& filename, void* buffer,
                         size_t buffer_len) {
  BZAPP_FUNC_TRACE0();
  bool status = true;

  FILE* fp = fopen(filename.c_str(), "r");

  if (fp != NULL) {
    size_t read_count = fread(buffer, 1, buffer_len, fp);
    fclose(fp);

    if (read_count != buffer_len) {
      status = false;
      BZAPP_ERR() << "File Reading failed for file : " << filename;
    }
  } else {
    status = false;
    BZAPP_ERR() << "File Opening failed for file : " << filename;
  }

  return status;
}
