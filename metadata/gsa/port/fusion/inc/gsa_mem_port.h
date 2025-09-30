/*****************************************************************************
*  Copyright (c) 2009  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Global Search Engine
*  Task/Module Name    :
*  File Name           :
*  Author              :
*  Originated          :
*
*  Description         :
*
*                      :
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#ifndef _GSA_MEM_PORT_H_
#define _GSA_MEM_PORT_H_

void* GSA_PORT_memcpy( void *dest_mem,
                       const void *src_mem,
                       uint32_t num_of_bytes );


void* GSA_PORT_memset( void *mem_addr,
                       int val,
                       uint32_t num_of_bytes );

void *GSA_PORT_malloc(uint32_t size);

void GSA_PORT_free(void *mem_addr);

uint32_t GSA_PORT_StringLen(const uint8_t *p_str);

GSA_BASIC_STATUS GSA_PORT_StringCopy(uint8_t *dest_str, const uint8_t *source_str, uint16_t str_len);


GSA_BASIC_STATUS GSA_PORT_MemInit( void );
GSA_BASIC_STATUS GSA_PORT_MemTerm( void );
int32_t GSA_PORT_StringCmp( const int8_t *str1, const int8_t *str2 );
void GSA_PORT_free(void *ptr);


#endif





