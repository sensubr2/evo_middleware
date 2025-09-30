#ifndef _UNZIP_UTIL_H
#define _UNZIP_UTIL_H

/*
Copyright (c) NDS Limited 2006

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/


/*===========================================================================*/
/**  \brief To unzip files with the original directory structure.
  *
  *  \retval int - as returned by the zlib source code
  *
  */
/*===========================================================================*/
int unzip_directory(char* path_name, char* file_name);
int unzip_directory_to(char* path_name, char* file_name, char *dest_path);

#endif /* _UNZIP_UTIL_H */
