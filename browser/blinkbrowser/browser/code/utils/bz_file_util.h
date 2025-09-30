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
* File Name        : bz_file_util.h
* Author           : Santosh
* Description      : Provides File operation abstraction.
*
***********************************************************************/
#ifndef BROWSER_CODE_UTILS_BZ_FILE_UTIL_H_
#define BROWSER_CODE_UTILS_BZ_FILE_UTIL_H_

#include <stdlib.h>
#include <string>


class BzFileUtil {
 public:
  static bool GetFileSize(const std::string& filename, size_t* size);
  static bool ReadAll(const std::string& filename, void* buffer,
                      size_t filesize);

 private:
  BzFileUtil() {}
};

#endif  // BROWSER_CODE_UTILS_BZ_FILE_UTIL_H_
