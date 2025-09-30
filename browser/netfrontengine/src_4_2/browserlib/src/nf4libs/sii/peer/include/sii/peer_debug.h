/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#ifndef SII_PEER_DEBUG_H
#define SII_PEER_DEBUG_H

#ifndef SII_BASE_H
#include <sii/base.h>
#endif

SII_BEGIN_C_LINKAGE

void sii_peer_debug_printf(char *in_format, ...);
void sii_peer_debug_printf_w(char *in_format, ...);
void sii_peer_debug_assert_fail(char *in_condition, char *in_filename, int in_lineno, int in_verbosity, char *in_msg);

sii_int sii_peer_debug_backtrace(sii_int in_buffer_size, void **out_buffer);
sii_opaque sii_peer_debug_load_symbol_info(void);
void sii_peer_debug_unload_symbol_info(sii_opaque in_info);
sii_int sii_peer_debug_address_to_symbol(sii_opaque in_info, void *in_address, sii_int in_buffer_size, sii_char *out_buffer);

SII_END_C_LINKAGE

#endif /* SII_PEER_DEBUG_H */
