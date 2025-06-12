/*
Copyright ((c)) NDS Limited 2005-2012

P R O P R I E T A R Y  &  C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

P L E A S E     N O T E :

This header file has been automatically generated from a source CDI
Specification file in XML format.
*/
/*
FOS Utilities Helper Issue 11
*/

/*
CDI header file for the manipulation of strings helper.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_XSTRING_H__
#define __NDS_CDI_XSTRING_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include <sys/types.h>
size_t xstrlcpy(char * dst,
                const char * src,
                size_t size);

size_t xstrlcat(char * dst,
                const char * src,
                size_t size);

#ifdef __cplusplus
};
#endif

#endif /* __NDS_CDI_XSTRING_H__ */
/* End of File. */
