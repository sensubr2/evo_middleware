/*
Copyright (c) NDS Limited 2012

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
 */
/*
 * iscdhcp_systemutil_md5.h contains the declaration of md5 functions that overrides the opensource md5 functions.
 */

#ifndef _ISCDHCP_SYSTEMUTIL_H_
#define _ISCDHCP_SYSTEMUTIL_H_

#include <string.h>
#include <stdio.h>
#include <stdint.h>
#include <systemutil_hash_md5.h>
#include <iscdhcp_diag.h>

extern SYSTEMUTIL_CTX_Context g_DHCP_context;

#ifdef USE_SYSTEMUTIL_MD5
void dhcp_MD5_xInit(SYSTEMUTIL_HASH_MD5_Context_t * mdContext,
                    const char *file,
                    int32_t line);
void dhcp_MD5_xFinal(unsigned char * digest,
                     SYSTEMUTIL_HASH_MD5_Context_t * mdContext,
                     const char *file,
                     int32_t line);
void dhcp_MD5_xUpdate(SYSTEMUTIL_HASH_MD5_Context_t * mdContext,
                      const void * inBuf,
                      unsigned int inLen,
                      const char *file,
                      int32_t line);

#define dhcp_MD5_Init(x) dhcp_MD5_xInit(x,__FILE__, __LINE__)
#define dhcp_MD5_Final(x,y) dhcp_MD5_xFinal(x,y,__FILE__, __LINE__)
#define dhcp_MD5_Update(x,y,z) dhcp_MD5_xUpdate(x,y,z,__FILE__, __LINE__)
#endif

#endif
