#ifndef _LIGHTTPD_SYSTEMUTIL_H_
#define _LIGHTTPD_SYSTEMUTIL_H_

#include <string.h>
#include <stdio.h>
#include <stdint.h>
#include <systemutil_hash_md5.h>

extern SYSTEMUTIL_CTX_Context g_HTTPSERVER_context;

#ifdef USE_SYSTEMUTIL_MD5
void hs_MD5_Init(SYSTEMUTIL_HASH_MD5_Context_t * mdContext);

void hs_MD5_Final (unsigned char * digest,
                   SYSTEMUTIL_HASH_MD5_Context_t * mdContext);

void hs_MD5_Update (SYSTEMUTIL_HASH_MD5_Context_t * mdContext,
                    const void * inBuf,
                    unsigned int inLen);

void hs_MD5_Init_ext(SYSTEMUTIL_HASH_MD5_Context_t * mdContext,
                     const char *file,
                     int32_t line);
void hs_MD5_Final_ext(unsigned char * digest,
                      SYSTEMUTIL_HASH_MD5_Context_t * mdContext,
                      const char *file,
                      int32_t line);
void hs_MD5_Update_ext(SYSTEMUTIL_HASH_MD5_Context_t * mdContext,
                       const void * inBuf,
                       unsigned int inLen,
                       const char *file,
                       int32_t line);

#define hs_MD5_Init(x) hs_MD5_Init_ext(x,__FILE__, __LINE__)
#define hs_MD5_Final(x,y) hs_MD5_Final_ext(x,y,__FILE__, __LINE__)
#define hs_MD5_Update(x,y,z) hs_MD5_Update_ext(x,y,z,__FILE__, __LINE__)
#endif

#endif
