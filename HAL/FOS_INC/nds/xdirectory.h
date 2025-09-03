/*
Copyright ((c)) NDS Limited 2005-2017

P R O P R I E T A R Y  &  C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

P L E A S E     N O T E :

This header file has been automatically generated from a source
Specification file in XML format.
*/
/*
FOS Helper Issue 19
*/

/*
FOS header file for the directory structure helper.
This file is immutable. Do not edit.
*/

#ifndef __NDS_OSI_XDIRECTORY_H__
#define __NDS_OSI_XDIRECTORY_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdint.h>
/* Usage Definitions definitions. */
#define XDIRECTORY_USAGE_FIFO          (1U)
#define XDIRECTORY_USAGE_TEMP_FILES    (2U)
#define XDIRECTORY_USAGE_DEVICES       (3U)
#define XDIRECTORY_USAGE_MOUNT         (4U)
#define XDIRECTORY_USAGE_FOS_CLIENT    (5U)

int xget_directory(uint32_t usage,
                   uint8_t * path,
                   uint32_t * pathSize);

#ifdef __cplusplus
};
#endif

#endif /* __NDS_OSI_XDIRECTORY_H__ */
/* End of File. */
