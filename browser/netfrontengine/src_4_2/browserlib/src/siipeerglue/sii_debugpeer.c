/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */
#ifdef WIN32
#include <windows.h>
#endif
#include <stdio.h>
#include <stdarg.h>

#include <slim/slim.h>

#ifdef SLIM_CONFIG_LOOM	/* LOOM */
#ifndef WIN32
#define _vsnprintf vsnprintf
#endif

#define WIN32_DEBUG_FORMAT_MAX_LENGTH (4 * 1024)
#define WIN32_DEBUG_MESSAGE_MAX_LENGTH (32 * 1024)

static char g_message[WIN32_DEBUG_MESSAGE_MAX_LENGTH];

void
sii_peer_debug_printf(char *in_format, ...)
{
#ifdef SLIM_CONFIG_DEBUG
    int i, len;
    va_list ap;
    static char format[WIN32_DEBUG_FORMAT_MAX_LENGTH];
    char s;

    va_start(ap, in_format);

#ifndef STB_PATCHES_ST20
    len = slim_strlen(in_format);
#else
    len = slim_strlen((slim_char *) in_format);
#endif
    
    if (len > WIN32_DEBUG_FORMAT_MAX_LENGTH)
        len = WIN32_DEBUG_FORMAT_MAX_LENGTH - 1;
    for (i = 0; i < len; i++) {
        if (in_format[i] == '%') {
            format[i] = '%';
            do {
                i++;
                s = in_format[i];
                if (s == '.' || s == '*' || s == '+' || s == '-' || s == '#' || ('0' <= s && s <= '9')) {
                    format[i] = in_format[i];
                } else {
                    break;
                }
            } while (i < len);

            /* http://msdn.microsoft.com/en-us/library/hf4y5e3w%28VS.80%29.aspx */
            if (s == 's') {
                format[i] = 'S';
            } else if (s == 'w') {
                format[i] = 's';
            } else {
                format[i] = s;
            }
        } else {
            format[i] = in_format[i];
        }
    }
    format[len] = '\0';
    len = _vsnprintf(g_message, WIN32_DEBUG_MESSAGE_MAX_LENGTH, format, ap);
    va_end(ap);
    if (len < 0)
        len = WIN32_DEBUG_MESSAGE_MAX_LENGTH;
    slimDebugPrintfPeer("%.*s", len, g_message);
#endif
}


void
sii_peer_debug_printf_w(char *in_format, ...)
{
#ifdef SLIM_CONFIG_DEBUG
    int i, len;
    va_list ap;
    static char format[WIN32_DEBUG_FORMAT_MAX_LENGTH];
    char s;

    va_start(ap, in_format);

#ifndef STB_PATCHES_ST20
    len = slim_strlen(in_format);
#else
    len = slim_strlen((slim_char *) in_format);
#endif

    if (len > WIN32_DEBUG_FORMAT_MAX_LENGTH)
        len = WIN32_DEBUG_FORMAT_MAX_LENGTH - 1;
    for (i = 0; i < len; i++) {
        if (in_format[i] == '%') {
            format[i] = '%';
            do {
                i++;
                s = in_format[i];
                if (s == '.' || s == '*' || s == '+' || s == '-' || s == '#' || ('0' <= s && s <= '9')) {
                    format[i] = in_format[i];
                } else {
                    break;
                }
            } while (i < len);

            /* http://msdn.microsoft.com/en-us/library/hf4y5e3w%28VS.80%29.aspx */
            if (s == 's') {
                format[i] = 'S';
            } else if (s == 'w') {
                format[i] = 's';
            } else {
                format[i] = s;
            }
        } else {
            format[i] = in_format[i];
        }
    }
    format[len] = '\0';
    len = _vsnprintf(g_message, WIN32_DEBUG_MESSAGE_MAX_LENGTH, format, ap);
    va_end(ap);
    if (len < 0)
        len = WIN32_DEBUG_MESSAGE_MAX_LENGTH;
    slimDebugPrintfWPeer("%.*s", len, g_message);
#endif
}

void
sii_peer_debug_assert_fail(char *in_condition, char *in_filename, int in_lineno, int in_arg, char *in_msg)
{
#ifdef SLIM_CONFIG_DEBUG
    slimDebugAssertFailPeer(in_condition, in_filename, in_lineno, in_arg, in_msg);
#endif
}

sii_int
sii_peer_debug_backtrace(sii_int in_buffer_size, void **out_buffer)
{
    /* Note; If you cannot handle this, return 0. */
    return 0;
}

sii_int
sii_peer_debug_address_to_symbol(sii_opaque in_info, void *in_address, sii_int in_buffer_size, sii_char *out_buffer)
{
    /* Note; If you cannot handle this, return 0. */
    return 0;
}

#endif /* SLIM_CONFIG_LOOM */
