/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/uri.h>
#ifndef SII_GLOBAL_H
#include <sii/global.h>
#endif
#ifndef SII_MEMORY_H
#include <sii/memory.h>
#endif
#ifndef SII_VOCAB_SCHEME_INFO_H
#include <sii/vocab_scheme_info.h>
#endif

#define URI_ISRFC3986_UNRESERVED    0x0001
#define URI_ISRFC3986_RESERVED      0x0002
#define URI_ISRFC3986_SCHEME        0x0004
#define URI_ISRFC3986_USERINFO      0x0008
#define URI_ISRFC3986_HOST          0x0010
#define URI_ISRFC3986_PORT          0x0020
#define URI_ISRFC3986_PATH          0x0040
#define URI_ISRFC3986_QUERY         0x0080
#define URI_ISRFC3986_FRAGMENT      0x0100
#define URI_ISRFC2396_UNRESERVED    0x0200
#define URI_ISRFC2396_RESERVED      0x0400
#define URI_ISESCAPED               0x0800

/* uri_isxxx*/
SII_PRIVATE SII_ROM sii_half URI_IsCtypeASCIITable[256] = {
    /* 0x00 (NULL) */ 0,
    /* 0x01 (SOH)  */ 0,
    /* 0x02 (STX)  */ 0,
    /* 0x03 (ETX)  */ 0,
    /* 0x04 (EOT)  */ 0,
    /* 0x05 (ENQ)  */ 0,
    /* 0x06 (ACK)  */ 0,
    /* 0x07 (BEL)  */ 0,
    /* 0x08 (BS)   */ 0,
    /* 0x09 (TAB)  */ 0,
    /* 0x0A (LF)   */ 0,
    /* 0x0B (VT)   */ 0,
    /* 0x0C (FF)   */ 0,
    /* 0x0D (CR)   */ 0,
    /* 0x0E (SO)   */ 0,
    /* 0x0F (SI)   */ 0,
    /* 0x10 (DLE)  */ 0,
    /* 0x11 (DC1)  */ 0,
    /* 0x12 (DC2)  */ 0,
    /* 0x13 (DC3)  */ 0,
    /* 0x14 (DC4)  */ 0,
    /* 0x15 (NAK)  */ 0,
    /* 0x16 (SYN)  */ 0,
    /* 0x17 (ETB)  */ 0,
    /* 0x18 (CAN)  */ 0,
    /* 0x19 (EM)   */ 0,
    /* 0x1A (SUB)  */ 0,
    /* 0x1B (ESC)  */ 0,
    /* 0x1C (FS)   */ 0,
    /* 0x1D (GS)   */ 0,
    /* 0x1E (RS)   */ 0,
    /* 0x1F (US)   */ 0,
    /* 0x20 (SP)   */ URI_ISESCAPED,
    /* 0x21 ('!')  */ URI_ISRFC3986_RESERVED | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x22 ('"')  */ URI_ISESCAPED,
    /* 0x23 ('#')  */ URI_ISRFC3986_RESERVED,
    /* 0x24 ('$')  */ URI_ISRFC3986_RESERVED | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_RESERVED,
    /* 0x25 ('%')  */ 0,
    /* 0x26 ('&')  */ URI_ISRFC3986_RESERVED | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_RESERVED,
    /* 0x27 (''')  */ URI_ISRFC3986_RESERVED | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x28 ('(')  */ URI_ISRFC3986_RESERVED | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x29 (')')  */ URI_ISRFC3986_RESERVED | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x2A ('*')  */ URI_ISRFC3986_RESERVED | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x2B ('+')  */ URI_ISRFC3986_RESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_RESERVED,
    /* 0x2C (',')  */ URI_ISRFC3986_RESERVED | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_RESERVED,
    /* 0x2D ('-')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x2E ('.')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x2F ('/')  */ URI_ISRFC3986_RESERVED | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_RESERVED,
    /* 0x30 ('0')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PORT | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x31 ('1')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PORT | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x32 ('2')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PORT | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x33 ('3')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PORT | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x34 ('4')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PORT | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x35 ('5')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PORT | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x36 ('6')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PORT | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x37 ('7')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PORT | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x38 ('8')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PORT | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x39 ('9')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PORT | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x3A (':')  */ URI_ISRFC3986_RESERVED | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_RESERVED,
    /* 0x3B (';')  */ URI_ISRFC3986_RESERVED | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_RESERVED,
    /* 0x3C ('<')  */ URI_ISESCAPED,
    /* 0x3D ('=')  */ URI_ISRFC3986_RESERVED | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_RESERVED,
    /* 0x3E ('>')  */ URI_ISESCAPED,
    /* 0x3F ('?')  */ URI_ISRFC3986_RESERVED | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_RESERVED,
    /* 0x40 ('@')  */ URI_ISRFC3986_RESERVED | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_RESERVED,
    /* 0x41 ('A')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x42 ('B')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x43 ('C')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x44 ('D')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x45 ('E')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x46 ('F')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x47 ('G')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x48 ('H')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x49 ('I')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x4A ('J')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x4B ('K')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x4C ('L')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x4D ('M')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x4E ('N')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x4F ('O')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x50 ('P')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x51 ('Q')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x52 ('R')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x53 ('S')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x54 ('T')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x55 ('U')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x56 ('V')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x57 ('W')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x58 ('X')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x59 ('Y')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x5A ('Z')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x5B ('[')  */ URI_ISRFC3986_RESERVED | URI_ISRFC3986_HOST,
    /* 0x5C ('\')  */ URI_ISESCAPED,
    /* 0x5D (']')  */ URI_ISRFC3986_RESERVED | URI_ISRFC3986_HOST,
    /* 0x5E ('^')  */ URI_ISESCAPED,
    /* 0x5F ('_')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x60 ('`')  */ URI_ISESCAPED,
    /* 0x61 ('a')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x62 ('b')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x63 ('c')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x64 ('d')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x65 ('e')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x66 ('f')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x67 ('g')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x68 ('h')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x69 ('i')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x6A ('j')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x6B ('k')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x6C ('l')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x6D ('m')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x6E ('n')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x6F ('o')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x70 ('p')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x71 ('q')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x72 ('r')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x73 ('s')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x74 ('t')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x75 ('u')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x76 ('v')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x77 ('w')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x78 ('x')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x79 ('y')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x7A ('z')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x7B ('{')  */ URI_ISESCAPED,
    /* 0x7C ('|')  */ 0,
    /* 0x7D ('}')  */ URI_ISESCAPED,
    /* 0x7E ('~')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT | URI_ISRFC2396_UNRESERVED,
    /* 0x7F (DEL)  */ 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

static sii_bool
sii_uri_ac_isctype(sii_int in_c, sii_int in_ctype)
{
    SII_ASSERT(0 <= in_c && in_c < 256);
    return (URI_IsCtypeASCIITable[in_c] & in_ctype);
}

#define sii_uri_ac_isrfc3986_unreserved(c) (sii_uri_ac_isctype((c), URI_ISRFC3986_UNRESERVED))
#define sii_uri_ac_isrfc3986_reserved(c) (sii_uri_ac_isctype((c), URI_ISRFC3986_RESERVED))
#define sii_uri_ac_isrfc3986_scheme(c) (sii_uri_ac_isctype((c), URI_ISRFC3986_SCHEME))
#define sii_uri_ac_isrfc3986_userinfo(c) (sii_uri_ac_isctype((c), URI_ISRFC3986_USERINFO))
#define sii_uri_ac_isrfc3986_host(c) (sii_uri_ac_isctype((c), URI_ISRFC3986_HOST))
#define sii_uri_ac_isrfc3986_port(c) (sii_uri_ac_isctype((c), URI_ISRFC3986_PORT))
#define sii_uri_ac_isrfc3986_path(c) (sii_uri_ac_isctype((c), URI_ISRFC3986_PATH))
#define sii_uri_ac_isrfc3986_query(c) (sii_uri_ac_isctype((c), URI_ISRFC3986_QUERY))
#define sii_uri_ac_isrfc3986_fragment(c) (sii_uri_ac_isctype((c), URI_ISRFC3986_FRAGMENT))
#define sii_uri_ac_isescaped(c) (sii_uri_ac_isctype((c), URI_ISESCAPED))

/* RFC3986 5.2.4.  Remove Dot Segments */
SII_PRIVATE SII_ROM sii_wchar prefix_a1[] = {'.', '.', '/'};
SII_PRIVATE SII_ROM sii_wchar prefix_a2[] = {'.', '/'};
SII_PRIVATE SII_ROM sii_wchar prefix_b1[] = {'/', '.', '/'};
SII_PRIVATE SII_ROM sii_wchar prefix_b2[] = {'/', '.'};
SII_PRIVATE SII_ROM sii_wchar prefix_c1[] = {'/', '.', '.', '/'};
SII_PRIVATE SII_ROM sii_wchar prefix_c2[] = {'/', '.', '.'};
SII_PRIVATE SII_ROM sii_wchar prefix_d1[] = {'.'};
SII_PRIVATE SII_ROM sii_wchar prefix_d2[] = {'.', '.'};

/* Ugh! : Content of in_s might be rewrote. */
static sii_int
sii_uri_make_removed_dot_segments(sii_wchar *in_s, sii_int in_len, sii_wchar **out_t, sii_int *out_len)
{
    sii_wchar *buf, *t;
    sii_int index;

    if (in_len == 0) {
        *out_t = sii_nil;
        *out_len = 0;
        return SII_E_OK;
    }

    buf = sii_memory_alloc(sii_sizeof(sii_wchar) * in_len); /* remove_dot_segments does not increase the length of the input string. */
    if (buf == sii_nil)
        return SII_E_NOMEM;

    t = buf;
    while (0 < in_len) {
        if ((index = 3, sii_uc_ss_prefix_ss(in_s, in_len, sii_const_cast(sii_wchar *, prefix_a1) ,SII_ARRAYSIZE(prefix_a1))) || (index = 2, sii_uc_ss_prefix_ss(in_s, in_len, sii_const_cast(sii_wchar *, prefix_a2), SII_ARRAYSIZE(prefix_a2)))) {
            in_s += index;
            in_len -= index;
        } else if ((index = 2, sii_uc_ss_prefix_ss(in_s, in_len, sii_const_cast(sii_wchar *, prefix_b1), SII_ARRAYSIZE(prefix_b1))) || (in_len == 2 && (index = 1, sii_uc_ss_prefix_ss(in_s, in_len, sii_const_cast(sii_wchar *, prefix_b2), SII_ARRAYSIZE(prefix_b2))))) {
            in_s += index;
            in_len -= index;
            *in_s = '/';
        } else if ((index = 3, sii_uc_ss_prefix_ss(in_s, in_len, sii_const_cast(sii_wchar *, prefix_c1), SII_ARRAYSIZE(prefix_c1))) || (in_len == 3 && (index = 2, sii_uc_ss_prefix_ss(in_s, in_len, sii_const_cast(sii_wchar *, prefix_c2), SII_ARRAYSIZE(prefix_c2))))) {
            in_s += index;
            in_len -= index;
            *in_s = '/';
            while (buf != t) {
                t--;
                if (*t == '/') {
                    break;
                }
            }
        } else if ((in_len == 1 && (index = 1, sii_uc_ss_prefix_ss(in_s, in_len, sii_const_cast(sii_wchar *, prefix_d1), SII_ARRAYSIZE(prefix_d1)))) || (in_len == 2 && (index = 2, sii_uc_ss_prefix_ss(in_s, in_len, sii_const_cast(sii_wchar *, prefix_d2), SII_ARRAYSIZE(prefix_d2))))) {
            in_s += index;
            in_len -= index;
        } else {
            *t++ = *in_s++;
            in_len--;
            while (0 < in_len) {
                if (*in_s == '/') {
                    break;
                }
                *t++ = *in_s++;
                in_len--;
            }
        }
    }
    *out_t = buf;
    *out_len = t - buf;
    return SII_E_OK;
}

static sii_bool
sii_uri_isvalid_port(sii_wchar *in_s, sii_int in_len)
{
    sii_int c, n, port_num;

    SII_ASSERT(-1 <= in_len);
    if (in_len <= 0) { /* If port is empty (ex."scheme://host:/path") or undefined (ex."scheme://host/path"), return sii_true. */
        return sii_true;
    }
    /* in_len must be at most 5 because of the range of the port-number (0 <= port-number <= 65535). */
    if (5 < in_len) {
        return sii_false;
    }
    port_num = 0;
    while (0 < in_len) {
        c = *in_s++;
        in_len--;
        if (c < 128 && (n = sii_uc_ctoi(c)) < 10) {
            port_num = port_num * 10 + n;
        } else {
            return sii_false;
        }
    }
    if (PORT_MAX < port_num) {
        return sii_false;
    }
    return sii_true;
}

/* Input substring does not begin with ':'. */
/* sii_uri_isvalid_port() must be called beforehand. */
static int
sii_uri_get_port(sii_wchar *in_s, sii_int in_len)
{
    sii_int c, n, port_num;

    SII_ASSERT(0 < in_len);
    port_num = 0;
    while (0 < in_len) {
        c = *in_s++;
        in_len--;
        SII_ASSERT(c < 128);
        n = sii_uc_ctoi(c);
        SII_ASSERT(n < 10);
        port_num = port_num * 10 + n;
    }
    SII_ASSERT(0 <= port_num && port_num <= 65535);
    return port_num;
}

static sii_int
sii_uri_make_percentencoded_string(sii_char *in_s, sii_int in_len, sii_int in_uri_ctype, sii_char **out_t, sii_int *out_len)
{
    sii_int c, c1, c2, n1, n2;
    sii_char *buf, *t;

    SII_ASSERT(0 < in_len);
    buf = sii_memory_alloc(sii_sizeof(sii_char) * (in_len * 3)); /* One character is expanded 3 characters at a maximum. */
    if (buf == sii_nil)
        return SII_E_NOMEM;

    t = buf;
    while (0 < in_len) {
        c = *in_s;
        SII_ASSERT(c <= 0xff);
        if (c == '%' && 2 <= in_len) {
            c1 = *(in_s + 1);
            c2 = *(in_s + 2);
            if (c1 < 128 && (n1 = sii_uc_ctoi(c1)) < 16 && c2 < 128 && (n2 = sii_uc_ctoi(c2)) < 16) { /* If in_s begins with "%" HEXDIG HEXDIG, do nothing. */
                *t++ = *in_s++;
                *t++ = *in_s++;
                *t++ = *in_s++;
                in_len -= 3;
            } else { /* Apply percent encode to '%'. */
                *t++ = '%';
                *t++ = '2';
                *t++ = '5';
                in_s++;
                in_len--;
            }
        } else if (!sii_uri_ac_isctype(c, in_uri_ctype)) {
            *t++ = '%';
            *t++ = sii_reint_cast(sii_char, sii_ac_itoc_upper(c >> 4));
            *t++ = sii_reint_cast(sii_char, sii_ac_itoc_upper(c & 0x0f));
            in_s++;
            in_len--;
        } else {
            *t++ = sii_reint_cast(sii_char, c);
            in_s++;
            in_len--;
        }
    }
    *out_t = buf;
    *out_len = t - buf;
    return SII_E_OK;
}

/* @todo [TBD] Punycode is not implemented yet. For now, this process only convert sii_wchar string to sii_char string. */
static sii_int
sii_uri_make_punycoded_string(sii_wchar *in_s, sii_int in_len, sii_char **out_s, sii_int *out_len)
{
    sii_char *buf, *s;

    SII_ASSERT(0 < in_len);
    buf = sii_memory_alloc(sii_sizeof(sii_char) * in_len);
    if (buf == sii_nil)
        return SII_E_NOMEM;

    s = buf;
    while (0 < in_len) {
        *s++ = sii_reint_cast(sii_char, *in_s++);
        in_len--;
    }

    *out_s = buf;
    *out_len = s - buf;
    return SII_E_OK;
}

static sii_int
sii_uri_make_encoded_string(sii_wchar *in_s, sii_int in_len, sii_int in_charset, sii_char **out_s, sii_int *out_len)
{
    sii_bool ok;
    sii_int err, cur_len, fmt_len;
    sii_char *pcdst, *tmp, *buf, *cp;
    sii_wchar *pwsrc;
    FCodec codec;

    ok = FCodec_Initialize(&codec, in_charset);
    if (!ok)
        return SII_E_GENERIC;

    cur_len = 0;
    buf = sii_nil;
    while (0 < in_len) {
        err = FCodec_Encode(&codec, in_s, in_len, sii_nil, -1, &pwsrc, &pcdst);
        if (FCodec_ERROR(err) && err != FCodec_ERR_UNMAPPING) {
            err = SII_E_GENERIC;
            goto error_exit;
        }
        fmt_len = sii_reint_cast(sii_int, pcdst);
        if (0 < fmt_len) {
            tmp = sii_memory_realloc(buf, sii_sizeof(sii_char) * (cur_len + fmt_len));
            if (tmp == sii_nil) {
                err = SII_E_NOMEM;
                goto error_exit;
            }
            buf = tmp;
            cp = buf + cur_len;
            err = FCodec_Encode(&codec, in_s, in_len, cp, fmt_len, &pwsrc, &pcdst);
            if (FCodec_ERROR(err) && err != FCodec_ERR_UNMAPPING) {
                err = SII_E_GENERIC;
                goto error_exit;
            }
            cur_len += fmt_len;
            in_len -= (pwsrc - in_s);
            in_s = pwsrc;
        }

        if (err == FCodec_ERR_UNMAPPING) {
            fmt_len = sii_ac_format_int_radix10(sii_nil, sii_numeric_cast(sii_int, *in_s)) + 3; /* 3 means "&#" + ";" */
            tmp = sii_memory_realloc(buf, cur_len + fmt_len);
            if (tmp == sii_nil) {
                err = SII_E_NOMEM;
                goto error_exit;
            }
            buf = tmp;
            cp = buf + cur_len;
            *cp++ = SII_C('&');
            *cp++ = SII_C('#');
            cp += sii_ac_format_int_radix10(cp, sii_numeric_cast(sii_int, *in_s));
            *cp++ = SII_C(';');
            cur_len += fmt_len;
            in_len--;
            in_s++;
        }
    }

    FCodec_Finalize(&codec);
    *out_s = buf;
    *out_len = cur_len;
    return SII_E_OK;

error_exit:
    FCodec_Finalize(&codec);
    if (buf != sii_nil)
        sii_memory_free(buf);
    return err;
}

/* tolower */
static sii_int
sii_uri_make_normalized_string_scheme(sii_wchar *in_s, sii_int in_len, sii_char **out_t, sii_int *out_len)
{
    sii_int c;
    sii_char *buf, *t;

    SII_ASSERT(0 < in_len);
    buf = sii_memory_alloc(sii_sizeof(sii_char) * in_len); /* percent decode, toupper and tolower process do not increase the length of the input string. */
    if (buf == sii_nil)
        return SII_E_NOMEM;

    t = buf;
    /* scheme normalization : case normalization */
    while (0 < in_len) {
        c = *in_s++;
        SII_ASSERT(c <= 0xff);
        *t++ = sii_reint_cast(sii_char, sii_ac_tolower(c));
        in_len--;
    }

    *out_t = buf;
    *out_len = t - buf;
    return SII_E_OK;
}

/* toupper, charset-conv, percent-encode */
static sii_int
sii_uri_make_normalized_string_xxx(sii_wchar *in_s, sii_int in_len, sii_int in_charset, sii_int in_uri_ctype, sii_char **out_t, sii_int *out_len)
{
    sii_int err, len;
    sii_char *buf;

    buf = sii_nil;

    err = sii_uri_make_encoded_string(in_s, in_len, in_charset, &buf, &len);
    if (err != SII_E_OK)
        goto error_exit0;

    err = sii_uri_make_percentencoded_string(buf, len, in_uri_ctype, out_t, out_len);

    if (buf != sii_nil)
        sii_memory_free(buf);
error_exit0:
    return err;
}

#define sii_uri_make_normalized_string_query(s, len_s, charset, t, len_t) sii_uri_make_normalized_string_xxx((s), (len_s), (charset), URI_ISRFC3986_QUERY, (t), (len_t))
#define sii_uri_make_normalized_string_userinfo(s, len_s, charset, t, len_t) sii_uri_make_normalized_string_xxx((s), (len_s), (charset), URI_ISRFC3986_USERINFO, (t), (len_t))
#define sii_uri_make_normalized_string_fragment(s, len_s, charset, t, len_t) sii_uri_make_normalized_string_xxx((s), (len_s), (charset), URI_ISRFC3986_FRAGMENT, (t), (len_t))

static sii_int
sii_uri_make_lower_string(sii_wchar *in_s, sii_int in_len, sii_wchar **out_t, sii_int *out_len)
{
    sii_wchar *buf, *t, w[3];
    
    SII_ASSERT(in_len >= 0);

    /* One character is expanded 3 characters at the maximum. */
    buf = sii_memory_alloc(in_len * 3 * sii_sizeof(sii_wchar));
    if (!buf)
        return SII_E_NOMEM;
    t = buf;
    if (in_len == 0) {
        /* do nothing */
    } else if (in_len == 1) {
        w[0] = 0; w[1] = *in_s; w[2] = 0;
        t += sii_uc_tolower_full(w, 0, t);
    } else {
        w[0] = 0; w[1] = *in_s; w[2] = *(in_s + 1);
        t += sii_uc_tolower_full(w, 0, t);
        while (--in_len > 1) {
            t += sii_uc_tolower_full(in_s++, 0, t);
        }
        w[0] = *in_s++; w[1] = *in_s; w[2] = 0;
        t += sii_uc_tolower_full(w, 0, t);
    }
    *out_t = buf;
    *out_len = t - buf;
    return SII_E_OK;
}

/* toupper, tolower, charset-conv, percent-encode or punycode */
/* assume that remove-default-host process has done by caller function. */
static sii_int
sii_uri_make_normalized_string_host(sii_wchar *in_s, sii_int in_len, sii_char **out_t, sii_int *out_len)
{
    sii_int c, c1, c2, n1, n2, len, err;
    sii_wchar *s, *buf;

    /* @todo [TBD] Support IDN. */
    s = in_s;
    len = in_len;
    while (0 < len) {
        c = *s;
        if (c == '%' && 2 <= in_len) {
            c1 = *(s + 1);
            c2 = *(s + 2);
            if (c1 < 128 && (n1 = sii_uc_ctoi(c1)) < 16 && c2 < 128 && (n2 = sii_uc_ctoi(c2)) < 16) { /* "%" HEXDIG HEXDIG is permitted at host. */
                s += 3;
                len -= 3;
                continue;
            } else {
                return SII_E_INVAL;
            }
        } else if (c <= 0xff && sii_uri_ac_isrfc3986_host(c)) {
            s++;
            len--;
            continue;
        } else {
            return SII_E_INVAL;
        }
    }

    err = sii_uri_make_lower_string(in_s, in_len, &buf, &len);
    if (err != SII_E_OK)
        return err;

    err = sii_uri_make_punycoded_string(buf, len, out_t, out_len);

    sii_memory_free(buf);
    return err;
}

/* complete_empty_path, toupper, remove-dot-segments, charset-conv, percent-encode */
/* path normalization for hierarchical URI */
static sii_int
sii_uri_make_normalized_string_path(sii_wchar *in_s, sii_int in_len, sii_int in_charset, sii_char **out_t, sii_int *out_len)
{
    sii_int err, len1, len2;
    sii_char *buf2;
    sii_wchar *buf1;

    buf1 = sii_nil;
    buf2 = sii_nil;

    if (in_len == 0) {
        sii_char *buf;

        buf = sii_memory_alloc(sii_sizeof(sii_char) * 1);
        if (buf == sii_nil)
            return SII_E_NOMEM;
        *buf = SII_C('/');
        *out_t = buf;
        *out_len = 1;
        return SII_E_OK;
    }

    SII_ASSERT(0 < in_len);

    err = sii_uri_make_removed_dot_segments(in_s, in_len, &buf1, &len1);
    if (err != SII_E_OK)
        goto error_exit0;

    err = sii_uri_make_encoded_string(buf1, len1, in_charset, &buf2, &len2);
    if (err != SII_E_OK)
        goto error_exit1;

    err = sii_uri_make_percentencoded_string(buf2, len2, URI_ISRFC3986_PATH, out_t, out_len);

    if (buf2 != sii_nil)
        sii_memory_free(buf2);
error_exit1:
    if (buf1 != sii_nil)
        sii_memory_free(buf1);
error_exit0:
    return err;
}

static sii_int
sii_uri_make_normalized_string_port(sii_wchar *in_s, sii_int in_len, FURIStringSchemeInfo *in_info, sii_char **out_t, sii_int *out_len)
{
    sii_char *buf, *t;

    SII_ASSERT(0 < in_len);
    if (sii_uri_get_port(in_s, in_len) == in_info->fDefaultPort) {
        *out_t = sii_nil;
        *out_len = FURIString_COMPONENT_UNDEFINED; /* Remove (undefine) port. */
        return SII_E_OK;
    } else {
        buf = sii_memory_alloc(sii_sizeof(sii_char) * (in_len));
        if (buf == sii_nil)
            return SII_E_NOMEM;
        t = buf;
        while (0 < in_len) {
            *t++ = sii_reint_cast(sii_char, *in_s++);
            in_len--;
        }
        *out_t = buf;
        *out_len = t - buf;
        return SII_E_OK;
    }
}

/* RFC3986 Appendix B.  Parsing a URI Reference with a Regular Expression */
void
FURIStringGENERIC__Split(sii_wchar *in_s, sii_int in_len, sii_uc_split_ss out_ss[])
{
    /*       |<---------AUTHORITY-------->|                             */
    /* foo://user:password@example.com:8042/over/there?name=ferret#nose   */
    /* |_|   |___________| |_________| |__||_________| |_________| |__|   */
    /*  |          |            |        |      |           |       |     */
    /* SCHEME   USERINFO       HOST     PORT   PATH       QUERY  FRAGMENT */
    sii_wchar *s_base, *s, *s_scheme, *s_authority, *s_userinfo, *s_host, *s_port, *s_path, *s_query, *s_fragment;
    sii_int len, len_scheme, len_authority, len_userinfo, len_host, len_port, len_path, len_query, len_fragment, c;

    len = in_len;
    s_base = s = in_s;
    s_scheme = s_authority = s_userinfo = s_host = s_port = s_path = s_query = s_fragment = sii_nil;
    len_scheme = len_authority = len_userinfo = len_port = len_query = len_fragment = FURIString_COMPONENT_UNDEFINED;
    len_host = len_path = 0;
    /* parse scheme */
    if (len <= 0 || s == sii_nil)
        goto store_result;
    c = *s;
    switch(c) {
    case ':':
        s++; len--;
        SII_ASSERT(s_base == in_s);
        goto parse_path;
    case '/':
        if ((2 <= len) && (*(s + 1) == SII_C('/'))) {
            s += 2; len -= 2;
            s_base = s;
            goto parse_authority;
        } else {
            s++; len--;
            SII_ASSERT(s_base == in_s);
            goto parse_path;
        }
    case '?':
        s++; len--;
        s_base = s;
        goto parse_query;
    case '#':
        s++; len--;
        s_base = s;
        goto parse_fragment;
    default:
        if (0xff < c || !sii_uri_ac_isrfc3986_scheme(c)) { /* the previous string turns out to be PATH component and the following string may have PATH component. */
            s++; len--;
            SII_ASSERT(s_base == in_s);
            goto parse_path;
        }
        break;
    }
    s++; len--;
    while (len > 0 && (c = *s) != 0) {
        switch (c) {
        case ':':
            s_scheme = s_base;
            len_scheme = s - s_base;
            s++; len--;
            if ((2 <= len) && (*s == SII_C('/')) && (*(s + 1) == SII_C('/'))) {
                s += 2; len -= 2;
                s_base = s;
                goto parse_authority;
            } else {
                s_base = s;
                goto parse_path;
            }
        case '/': /* the previous string turns out to be PATH component and the following string may have PATH component. */
            s++; len--;
            SII_ASSERT(s_base == in_s);
            goto parse_path;
        case '?': /* the previous string turns out to be PATH component. */
            s_path = s_base;
            len_path = s - s_base;
            s++; len--;
            s_base = s;
            goto parse_query;
        case '#': /* the previous string turns out to be PATH component. */
            s_path = s_base;
            len_path = s - s_base;
            s++; len--;
            s_base = s;
            goto parse_fragment;
        default:
            if (128 < c || !sii_uri_ac_isrfc3986_scheme(c)) { /* the previous string turns out to be PATH component and the following string may have PATH component. */
                s++; len--;
                SII_ASSERT(s_base == in_s);
                goto parse_path;
            }
            break;
        }
        s++;
        len--;
    }
    s_path = s_base; /* input substring consists entirely of PATH. */
    len_path = in_len;
    goto store_result;
 parse_authority:
    s_authority = s_base;
    while (len > 0 && (c = *s) != 0) {
        switch (c) {
        case '/':
            len_authority = s - s_base;
            s_base = s;
            s++; len--;
            goto parse_path;
        case '?':
            len_authority = s - s_base;
            s++; len--;
            s_base = s;
            goto parse_query;
        case '#':
            len_authority = s - s_base;
            s++; len--;
            s_base = s;
            goto parse_fragment;
        default:
            break;
        }
        s++;
        len--;
    }
    len_authority = s - s_base;
    s = s_base; len = len_authority;
    goto parse_userinfo;
 parse_path:
    s_path = s_base;
    while (len > 0 && (c = *s) != 0) {
        switch (c) {
        case '?':
            len_path = s - s_base;
            s++; len--;
            s_base = s;
            goto parse_query;
        case '#':
            len_path = s - s_base;
            s++; len--;
            s_base = s;
            goto parse_fragment;
        default :
            break;
        }
        s++; len--;
    }
    len_path = s - s_base;
    if (len_authority != FURIString_COMPONENT_UNDEFINED) {
        SII_ASSERT(s_authority != sii_nil);
        s_base = s = s_authority;
        len = len_authority;
        goto parse_userinfo;
    } else {
        goto store_result;
    }
 parse_query:
    s_query = s_base;
    while (len > 0 && (c = *s) != 0) {
        if (c == '#') {
            len_query = s - s_base;
            s++; len--;
            s_base = s;
            goto parse_fragment;
        }
        s++; len--;
    }
    len_query = s - s_base;
    if (len_authority != FURIString_COMPONENT_UNDEFINED) {
        SII_ASSERT(s_authority != sii_nil);
        s_base = s = s_authority;
        len = len_authority;
        goto parse_userinfo;
    } else {
        goto store_result;
    }
 parse_fragment:
    s_fragment = s_base;
    while (len > 0 && (c = *s) != 0) {
        s++; len--;
    }
    len_fragment = s - s_base;
    if (len_authority != FURIString_COMPONENT_UNDEFINED) {
        SII_ASSERT(s_authority != sii_nil);
        s_base = s = s_authority;
        len = len_authority;
        goto parse_userinfo;
    } else {
        goto store_result;
    }
 parse_userinfo: /* SCHEME, AUTHORITY, PATH, QUERY, FRAGMENT has been parsed. */
    while (len > 0) {
        c = *s;
        if (c == '@') {
            s_userinfo = s_base;
            len_userinfo = s - s_base;
            s_base = s = s_authority + len_authority - 1; /* tail of AUTHORITY. */
            len--;
            goto parse_port;
        }
        s++; len--;
    }
    s_base = s = s_authority + len_authority - 1; /* tail of AUTHORITY. */
    len = len_authority;
    goto parse_port;
 parse_port:
    while (len > 0) {
        c = *s;
        if (c == ':') {
            s_port = s + 1;
            len_port = s_base - s;
            len--;
            goto parse_host;
        }
        s--; len--;
    }
    len = s_base - s;
    goto parse_host;
 parse_host:
    SII_ASSERT(len_authority != FURIString_COMPONENT_UNDEFINED);
    if (len_userinfo != FURIString_COMPONENT_UNDEFINED) {
        s_host = s_userinfo + len_userinfo + 1; /* Add 1 for '@'. */
    } else {
        s_host = s_authority;
    }
    len_host = len;
    goto store_result;
 store_result:
    out_ss[FURIString_COMPONENT_TYPE_SCHEME].chars = len_scheme;
    out_ss[FURIString_COMPONENT_TYPE_SCHEME].s = s_scheme;
    out_ss[FURIString_COMPONENT_TYPE_AUTHORITY].chars = len_authority; 
    out_ss[FURIString_COMPONENT_TYPE_AUTHORITY].s = s_authority;
    out_ss[FURIString_COMPONENT_TYPE_USERINFO].chars = len_userinfo;
    out_ss[FURIString_COMPONENT_TYPE_USERINFO].s = s_userinfo;
    out_ss[FURIString_COMPONENT_TYPE_HOST].chars = len_host;
    out_ss[FURIString_COMPONENT_TYPE_HOST].s = s_host;
    out_ss[FURIString_COMPONENT_TYPE_PORT].chars = len_port;
    out_ss[FURIString_COMPONENT_TYPE_PORT].s = s_port;
    out_ss[FURIString_COMPONENT_TYPE_PATH].chars = len_path;
    out_ss[FURIString_COMPONENT_TYPE_PATH].s = s_path;
    out_ss[FURIString_COMPONENT_TYPE_QUERY].chars = len_query;
    out_ss[FURIString_COMPONENT_TYPE_QUERY].s = s_query;
    out_ss[FURIString_COMPONENT_TYPE_FRAGMENT].chars = len_fragment;
    out_ss[FURIString_COMPONENT_TYPE_FRAGMENT].s = s_fragment;
    return;
}

sii_int
FURIStringHTTP__MakeNormalized(FURIStringSchemeInfo *in_info, sii_uc_split_ss in_ss[], sii_int in_charset, sii_ac_split_ss out_ss[])
{
    sii_int len_scheme, len_authority, len_userinfo, len_host, len_port, len_path, len_query, len_fragment, err;
    sii_char *buf_scheme, *buf_authority, *buf_userinfo, *buf_host, *buf_port, *buf_path, *buf_query, *buf_fragment;

    buf_scheme = buf_userinfo = buf_host = buf_port = buf_path = buf_query = buf_fragment = sii_nil;

    len_scheme = in_ss[FURIString_COMPONENT_TYPE_SCHEME].chars;
    len_authority = in_ss[FURIString_COMPONENT_TYPE_AUTHORITY].chars;
    len_userinfo = in_ss[FURIString_COMPONENT_TYPE_USERINFO].chars;
    len_host = in_ss[FURIString_COMPONENT_TYPE_HOST].chars;
    len_port = in_ss[FURIString_COMPONENT_TYPE_PORT].chars;
    len_path = in_ss[FURIString_COMPONENT_TYPE_PATH].chars;
    len_query = in_ss[FURIString_COMPONENT_TYPE_QUERY].chars;
    len_fragment = in_ss[FURIString_COMPONENT_TYPE_FRAGMENT].chars;

    if (len_host == 0 || !sii_uri_isvalid_port(in_ss[FURIString_COMPONENT_TYPE_PORT].s, len_port)) /* http scheme does not permit empty host. */
        return SII_E_INVAL;

    SII_ASSERT(len_scheme != FURIString_COMPONENT_UNDEFINED && len_scheme != 0);
    err = sii_uri_make_normalized_string_scheme(in_ss[FURIString_COMPONENT_TYPE_SCHEME].s, len_scheme, &buf_scheme, &len_scheme);
    if (err != SII_E_OK)
        goto error_exit0;

    if (len_userinfo != FURIString_COMPONENT_UNDEFINED && len_userinfo != 0) {
        err = sii_uri_make_normalized_string_userinfo(in_ss[FURIString_COMPONENT_TYPE_USERINFO].s, len_userinfo, in_charset, &buf_userinfo, &len_userinfo);
        if (err != SII_E_OK)
            goto error_exit1;
    }

    SII_ASSERT(len_host != FURIString_COMPONENT_UNDEFINED && len_host != 0 && in_info->fDefaultHost == sii_nil); /* http scheme does not have default host and no need to deal with remove_default_host process. */
    err = sii_uri_make_normalized_string_host(in_ss[FURIString_COMPONENT_TYPE_HOST].s, len_host, &buf_host, &len_host);
    if (err != SII_E_OK)
        goto error_exit2;

    if (len_port != FURIString_COMPONENT_UNDEFINED && len_port != 0) {
        err = sii_uri_make_normalized_string_port(in_ss[FURIString_COMPONENT_TYPE_PORT].s, len_port, in_info, &buf_port, &len_port);
        if (err != SII_E_OK)
            goto error_exit3;
    } else {
        len_port = FURIString_COMPONENT_UNDEFINED; /* Empty port is undefined by normalization. ex. "http://host:/path"->"http://host/path" */
    }

    SII_ASSERT(len_path == 0 || len_path != FURIString_COMPONENT_UNDEFINED && len_path != 0);
    err = sii_uri_make_normalized_string_path(in_ss[FURIString_COMPONENT_TYPE_PATH].s, len_path, FCodec_CHARSET_UTF8, &buf_path, &len_path);
    if (err != SII_E_OK)
        goto error_exit4;

    if (len_query != FURIString_COMPONENT_UNDEFINED && len_query != 0) {
        err = sii_uri_make_normalized_string_query(in_ss[FURIString_COMPONENT_TYPE_QUERY].s, len_query, in_charset, &buf_query, &len_query);
        if (err != SII_E_OK)
            goto error_exit5;
    }

    if (len_fragment != FURIString_COMPONENT_UNDEFINED && len_fragment != 0) {
        err = sii_uri_make_normalized_string_fragment(in_ss[FURIString_COMPONENT_TYPE_FRAGMENT].s, len_fragment, in_charset, &buf_fragment, &len_fragment);
        if (err != SII_E_OK)
            goto error_exit6;
    }

    SII_AC_SPLIT_SS_SET(out_ss[FURIString_COMPONENT_TYPE_SCHEME], buf_scheme, len_scheme);
    SII_AC_SPLIT_SS_SET(out_ss[FURIString_COMPONENT_TYPE_PATH], buf_path, len_path);
    SII_AC_SPLIT_SS_SET(out_ss[FURIString_COMPONENT_TYPE_QUERY], buf_query, len_query);
    SII_AC_SPLIT_SS_SET(out_ss[FURIString_COMPONENT_TYPE_FRAGMENT], buf_fragment, len_fragment);

    buf_authority = sii_memory_alloc(sii_sizeof(sii_char) * (len_userinfo + len_host + len_port + 2)); /* Add 2 for delimiters([userinfo]@[host]:[port]). */
    if (buf_authority == sii_nil) {
        err = SII_E_NOMEM;
        goto error_exit7;
    }
    len_authority = 0;

    SII_AC_SPLIT_SS_SET(out_ss[FURIString_COMPONENT_TYPE_USERINFO], buf_authority, len_userinfo); /* Head of USERINFO is the head of AUTHORITY. */
    if (len_userinfo != FURIString_COMPONENT_UNDEFINED && len_userinfo != 0) {
        sii_memcpy(buf_authority, buf_userinfo, len_userinfo); len_authority += len_userinfo;
        *(buf_authority + len_authority) = SII_C('@'); len_authority++;
    } else if (len_userinfo == 0) {
        *(buf_authority + len_authority) = SII_C('@'); len_authority++;
    } else {
        /* If userinfo is undefined, do nothing. */
    }

    SII_AC_SPLIT_SS_SET(out_ss[FURIString_COMPONENT_TYPE_HOST], buf_authority + len_authority, len_host);
    SII_ASSERT(len_host != FURIString_COMPONENT_UNDEFINED && len_host != 0);
    sii_memcpy(buf_authority + len_authority, buf_host, len_host); len_authority += len_host;

    SII_AC_SPLIT_SS_SET(out_ss[FURIString_COMPONENT_TYPE_PORT], buf_authority + len_authority, len_port);
    if (len_port != FURIString_COMPONENT_UNDEFINED && len_port != 0) {
        *(buf_authority + len_authority) = SII_C(':'); len_authority++;
        sii_memcpy(buf_authority + len_authority, buf_port, len_port); len_authority += len_port;
    } else {
        /* If port is empty or undefined, do nothing. */
    }

    SII_AC_SPLIT_SS_SET(out_ss[FURIString_COMPONENT_TYPE_AUTHORITY], buf_authority, len_authority);

    if (buf_port != sii_nil)
        sii_memory_free(buf_port);
    if (buf_host != sii_nil)
        sii_memory_free(buf_host);
    if (buf_userinfo != sii_nil)
        sii_memory_free(buf_userinfo);
    return SII_E_OK;

error_exit7:
    if (buf_fragment != sii_nil)
        sii_memory_free(buf_fragment);
error_exit6:
    if (buf_query != sii_nil)
        sii_memory_free(buf_query);
error_exit5:
    if (buf_path != sii_nil)
        sii_memory_free(buf_path);
error_exit4:
    if (buf_port != sii_nil)
        sii_memory_free(buf_port);
error_exit3:
    if (buf_host != sii_nil)
        sii_memory_free(buf_host);
error_exit2:
    if (buf_userinfo != sii_nil)
        sii_memory_free(buf_userinfo);
error_exit1:
    if (buf_scheme != sii_nil)
        sii_memory_free(buf_scheme);
error_exit0:
    return err;
}

sii_wchar *
FURIStringGENERIC__MakeReadable(FURIString *self, sii_int *out_err)
{
    SII_ASSERT_MSG(sii_false, "FURIStringGENERIC__MakeReadable is not yet implemented.");
    return sii_nil;
}

/* length of inout_buf is in_uri->fLength at most. */
/* in_uri->fBuffer must be percent-encoded. */
sii_int
FURIString_PercentDecode(FURIString *in_uri, sii_char *inout_buf)
{
    sii_int c0, c1, c2, n0, n1, n2, i;
    sii_wchar *s;
    sii_char *t, *buf;

    SII_ASSERT(*(in_uri->fBuffer + in_uri->fLength) == '\0');
    buf = sii_memory_alloc(in_uri->fLength * sii_sizeof(sii_char));
    if (!buf) {
        return SII_E_NOMEM;
    }
    s = in_uri->fBuffer;
    t = buf;

    while ((c0 = *s) != 0) {
        if (c0 == '%') {
            SII_ASSERT(3 <= in_uri->fLength - (s - in_uri->fBuffer));
            c1 = *(s + 1);
            c2 = *(s + 2);
            SII_ASSERT(c1 < 128 && c2 < 128);
            n1 = sii_uc_ctoi(c1);
            n2 = sii_uc_ctoi(c2);
            SII_ASSERT(n1 < 16 && n2 < 16);
            n0 = (n1 << 4) + n2;
            *t++ = sii_reint_cast(sii_char, n0);
            s += 3;
        } else {
            *t++ = sii_reint_cast(sii_char, *s++);
        }
    }
    i = t - buf;
    if (inout_buf) {
        sii_memcpy(inout_buf, buf, i * sii_sizeof(sii_char));
    }
    sii_memory_free(buf);
    return i;
}

void
FURIStringUNKNOWN__Split(sii_wchar *in_s, sii_int in_len, sii_uc_split_ss out_ss[])
{
    /* scheme:path  */
    /* |____| |__|  */
    /*    |     |   */
    /*  SCHEME PATH */
    sii_int len, len_scheme, len_path, c;
    sii_wchar *s_base, *s, *s_scheme, *s_path;

    len = in_len;
    s_base = s = in_s;
    s_scheme = s_path = sii_nil;
    len_scheme = FURIString_COMPONENT_UNDEFINED;
    len_path = 0;

    if (len <= 0 || s == sii_nil)
        goto store_result;

    c = *s;
    if (0xff < c || !sii_ac_isalpha(c)) { /* If in_s has scheme component, first character of scheme must be alphabet(cf. RFC3986). */
        s_path = in_s;
        len_path = in_len;
        goto store_result;
    }
    s++; len--;
    while (len > 0 && (c = *s) != 0) {
        if (c == SII_C(':')) {
            s_scheme = s_base;
            len_scheme = s - s_base;
            s_path = s + 1; /* Add 1 for ':'. */
            len_path = in_len - len_scheme - 1; /* Sub 1 for ':'. */
            goto store_result;
        } else if (0xff < c || !sii_uri_ac_isrfc3986_scheme(c)) { /* input substring consists entirely of PATH. */
            s_path = in_s;
            len_path = in_len;
            goto store_result;
        }
        s++; len--;
    }
    s_path = in_s;
    len_path = in_len; /* input substring consists entirely of PATH. */
store_result:
    out_ss[FURIString_COMPONENT_TYPE_SCHEME].chars = len_scheme;
    out_ss[FURIString_COMPONENT_TYPE_SCHEME].s = s_scheme;
    out_ss[FURIString_COMPONENT_TYPE_AUTHORITY].chars = FURIString_COMPONENT_UNDEFINED; 
    out_ss[FURIString_COMPONENT_TYPE_AUTHORITY].s = sii_nil;
    out_ss[FURIString_COMPONENT_TYPE_USERINFO].chars = FURIString_COMPONENT_UNDEFINED;
    out_ss[FURIString_COMPONENT_TYPE_USERINFO].s = sii_nil;
    out_ss[FURIString_COMPONENT_TYPE_HOST].chars = FURIString_COMPONENT_UNDEFINED;
    out_ss[FURIString_COMPONENT_TYPE_HOST].s = sii_nil;
    out_ss[FURIString_COMPONENT_TYPE_PORT].chars = FURIString_COMPONENT_UNDEFINED;
    out_ss[FURIString_COMPONENT_TYPE_PORT].s = sii_nil;
    out_ss[FURIString_COMPONENT_TYPE_PATH].chars = len_path;
    out_ss[FURIString_COMPONENT_TYPE_PATH].s = s_path;
    out_ss[FURIString_COMPONENT_TYPE_QUERY].chars = FURIString_COMPONENT_UNDEFINED;
    out_ss[FURIString_COMPONENT_TYPE_QUERY].s = sii_nil;
    out_ss[FURIString_COMPONENT_TYPE_FRAGMENT].chars = FURIString_COMPONENT_UNDEFINED;
    out_ss[FURIString_COMPONENT_TYPE_FRAGMENT].s = sii_nil;
    return;
}

sii_int
FURIStringUNKNOWN__MakeNormalized(FURIStringSchemeInfo *in_info, sii_uc_split_ss in_ss[], sii_int in_charset, sii_ac_split_ss out_ss[])
{
    sii_int len_scheme, len_path, err;
    sii_char *buf_scheme, *buf_path1, *buf_path2;

    buf_scheme = buf_path1 = buf_path2 = sii_nil;

    len_scheme = in_ss[FURIString_COMPONENT_TYPE_SCHEME].chars;
    len_path = in_ss[FURIString_COMPONENT_TYPE_PATH].chars;

    SII_ASSERT(len_scheme != FURIString_COMPONENT_UNDEFINED && len_scheme != 0);
    err = sii_uri_make_normalized_string_scheme(in_ss[FURIString_COMPONENT_TYPE_SCHEME].s, len_scheme, &buf_scheme, &len_scheme);
    if (err != SII_E_OK)
        goto error_exit0;

    if (len_path != FURIString_COMPONENT_UNDEFINED && len_path != 0) {
        err = sii_uri_make_encoded_string(in_ss[FURIString_COMPONENT_TYPE_PATH].s, len_path, FCodec_CHARSET_UTF8, &buf_path1, &len_path);
        if (err != SII_E_OK)
            goto error_exit1;

        err = sii_uri_make_percentencoded_string(buf_path1, len_path, URI_ISRFC3986_UNRESERVED, &buf_path2, &len_path);
        if (err != SII_E_OK)
            goto error_exit2;
    }

    SII_AC_SPLIT_SS_SET(out_ss[FURIString_COMPONENT_TYPE_SCHEME], buf_scheme, len_scheme);
    SII_AC_SPLIT_SS_SET(out_ss[FURIString_COMPONENT_TYPE_AUTHORITY], sii_nil, FURIString_COMPONENT_UNDEFINED);
    SII_AC_SPLIT_SS_SET(out_ss[FURIString_COMPONENT_TYPE_USERINFO], sii_nil, FURIString_COMPONENT_UNDEFINED);
    SII_AC_SPLIT_SS_SET(out_ss[FURIString_COMPONENT_TYPE_HOST], sii_nil, FURIString_COMPONENT_UNDEFINED);
    SII_AC_SPLIT_SS_SET(out_ss[FURIString_COMPONENT_TYPE_PORT], sii_nil, FURIString_COMPONENT_UNDEFINED);
    SII_AC_SPLIT_SS_SET(out_ss[FURIString_COMPONENT_TYPE_PATH], buf_path2, len_path);
    SII_AC_SPLIT_SS_SET(out_ss[FURIString_COMPONENT_TYPE_QUERY], sii_nil, FURIString_COMPONENT_UNDEFINED);
    SII_AC_SPLIT_SS_SET(out_ss[FURIString_COMPONENT_TYPE_FRAGMENT], sii_nil, FURIString_COMPONENT_UNDEFINED);

    if (buf_path1 != sii_nil)
        sii_memory_free(buf_path1);
    return SII_E_OK;

 error_exit2:
    if (buf_path1 != sii_nil)
        sii_memory_free(buf_path1);
 error_exit1:
    if (buf_scheme != sii_nil)
        sii_memory_free(buf_scheme);
 error_exit0:
    return err;
}

/*                */
/* Unknown scheme */
/*                */
#define FURIStringUNKNOWN__MakeReadable FURIStringGENERIC__MakeReadable

SII_PRIVATE SII_ROM FURIStringSchemeInfo cFURIStringUnknownSchemeInfo = {
    sii_nil,        /* scheme literal */
    0,              /* scheme literal length */
    FURIStringSchemeInfo_SCHEME_ID_UNKNOWN,             /* scheme ID */
    sii_nil,        /* default literal */
    0,              /* default literal length */
    -1,             /* default port */
    0,
    FURIStringUNKNOWN__Split,
    FURIStringUNKNOWN__MakeNormalized,
    FURIStringUNKNOWN__MakeReadable
};

/*             */
/* http scheme */
/*             */
#define FURIStringHTTP__Split FURIStringGENERIC__Split
#define FURIStringHTTP__MakeReadable FURIStringGENERIC__MakeReadable

SII_PRIVATE SII_ROM FURIStringSchemeInfo cFURIStringHTTPSchemeInfo = {
    SII_VCNAM_SCHEME_INFO_HTTP,    /* scheme literal */
    SII_VCLEN_SCHEME_INFO_HTTP,              /* scheme literal length */
    FURIStringSchemeInfo_SCHEME_ID_HTTP, /* scheme ID */
    sii_nil,        /* default host literal */
    0,              /* default host literal length */
    80,             /* default port */
    FURIStringSchemeInfo_HIERARCHICAL,
    FURIStringHTTP__Split,
    FURIStringHTTP__MakeNormalized,
    FURIStringHTTP__MakeReadable
};

/*             */
/* https scheme */
/*             */
#define FURIStringHTTPS__Split FURIStringGENERIC__Split
#define FURIStringHTTPS__MakeNormalized FURIStringHTTP__MakeNormalized
#define FURIStringHTTPS__MakeReadable FURIStringGENERIC__MakeReadable

SII_PRIVATE SII_ROM FURIStringSchemeInfo cFURIStringHTTPSSchemeInfo = {
    SII_VCNAM_SCHEME_INFO_HTTPS,    /* scheme literal */
    SII_VCLEN_SCHEME_INFO_HTTPS,              /* scheme literal length */
    FURIStringSchemeInfo_SCHEME_ID_HTTPS, /* scheme ID */
    sii_nil,        /* default host literal */
    0,              /* default host literal length */
    443,             /* default port */
    FURIStringSchemeInfo_HIERARCHICAL,
    FURIStringHTTPS__Split,
    FURIStringHTTPS__MakeNormalized,
    FURIStringHTTPS__MakeReadable
};

/*             */
/* file scheme */
/*             */
void
FURIStringFILE__Split(sii_wchar *in_s, sii_int in_len, sii_uc_split_ss out_ss[])
{
    /**********************************************************************************************/
    /* The "file" URI scheme does not define AUTHORITY as mentioned in [RFC 1738] and [RFC 3986], */
    /* but this specification conflicts with [RFC 3986 5.3. Component Recomposition].             */
    /* The "file" URI scheme defines AUTHORITY in this module.                                    */
    /**********************************************************************************************/
    /* file://host/path */
    /* |__|   |__||___| */
    /*   |      |   |   */
    /* SCHEME HOST PATH */
    /* AUTHORITY is the same as HOST. */
    sii_int len, len_scheme, len_authority, len_host, len_path, c;
    sii_wchar *s_base, *s, *s_scheme, *s_authority, *s_host, *s_path;

    len = in_len;
    s_base = s = in_s;
    s_scheme = s_authority = s_host = s_path = sii_nil;
    len_scheme = len_authority = FURIString_COMPONENT_UNDEFINED;
    len_host = len_path = 0;
    /* parse scheme */
    if (len <= 0 || s == sii_nil)
        goto store_result;
    c = *s;
    switch(c) {
    case ':':
        s_path = in_s;
        len_path = in_len; /* input substring consists entirely of PATH. */
        goto store_result;
    case '/':
        if ((2 <= len) && (*(s + 1) == SII_C('/'))) {
            s += 2; len -= 2;
            s_base = s;
            goto parse_host;
        } else {
            s_path = in_s;
            len_path = in_len; /* input substring consists entirely of PATH. */
            goto store_result;
        }
    default:
        if (0xff < c || !sii_uri_ac_isrfc3986_scheme(c)) { /* input substring consists entirely of PATH. */
            s_path = in_s;
            len_path = in_len;
            goto store_result;
        }
        break;
    }
    s++; len--;
    while (len > 0 && (c = *s) != 0) {
        switch (c) {
        case ':':
            s_scheme = in_s;
            len_scheme = s - in_s;
            s++; len--;
            if ((2 <= len) && (*s == SII_C('/')) && (*(s + 1) == SII_C('/'))) {
                s += 2; len -= 2;
                s_base = s;
                goto parse_host;
            } else {
                s_path = s;
                len_path = in_len - len_scheme - 1; /* Sub 1 for ':'. */
                goto store_result;
            }
        case '/': /* input substring consists entirely of PATH. */
            s_path = in_s;
            len_path = in_len;
            goto store_result;
        default:
            if (128 < c || !sii_uri_ac_isrfc3986_scheme(c)) { /* input substring consists entirely of PATH. */
                s_path = in_s;
                len_path = in_len;
                goto store_result;
            }
            break;
        }
        s++;
        len--;
    }
    s_path = in_s; /* input substring consists entirely of PATH. */
    len_path = in_len;
    goto store_result;
 parse_host:
    s_host = s_authority = s_base;
    while (len > 0 && (c = *s) != 0) {
        switch (c) {
        case '/':
            len_host = len_authority =  s - s_base;
            s_path = s;
            len_path = len;
            goto store_result;
        default:
            break;
        }
        s++; len--;
    }
    len_host = len_authority = s - s_base;
    goto store_result;
 store_result:
    out_ss[FURIString_COMPONENT_TYPE_SCHEME].chars = len_scheme;
    out_ss[FURIString_COMPONENT_TYPE_SCHEME].s = s_scheme;
    out_ss[FURIString_COMPONENT_TYPE_AUTHORITY].chars = len_authority;
    out_ss[FURIString_COMPONENT_TYPE_AUTHORITY].s = s_authority;
    out_ss[FURIString_COMPONENT_TYPE_USERINFO].chars = FURIString_COMPONENT_UNDEFINED;
    out_ss[FURIString_COMPONENT_TYPE_USERINFO].s = sii_nil;
    out_ss[FURIString_COMPONENT_TYPE_HOST].chars = len_host;
    out_ss[FURIString_COMPONENT_TYPE_HOST].s = s_host;
    out_ss[FURIString_COMPONENT_TYPE_PORT].chars = FURIString_COMPONENT_UNDEFINED;
    out_ss[FURIString_COMPONENT_TYPE_PORT].s = sii_nil;
    out_ss[FURIString_COMPONENT_TYPE_PATH].chars = len_path;
    out_ss[FURIString_COMPONENT_TYPE_PATH].s = s_path;
    out_ss[FURIString_COMPONENT_TYPE_QUERY].chars = FURIString_COMPONENT_UNDEFINED;
    out_ss[FURIString_COMPONENT_TYPE_QUERY].s = sii_nil;
    out_ss[FURIString_COMPONENT_TYPE_FRAGMENT].chars = FURIString_COMPONENT_UNDEFINED;
    out_ss[FURIString_COMPONENT_TYPE_FRAGMENT].s = sii_nil;
    return;
}

/* remove_default_host */
static sii_int
sii_uri_make_normalized_string_filescheme_host(sii_wchar *in_s, sii_int in_len, FURIStringSchemeInfo *in_info, sii_char **out_t, sii_int *out_len)
{
    sii_int len, i;
    sii_char *buf, *t;
    sii_wchar *s;

#ifdef SII_CONFIG_DEBUG
    s = in_s;
    for (i = 0; i < in_len; i++) {
        SII_ASSERT(sii_reint_cast(sii_int, *s++) <= 0x7f);
    }
#endif

    SII_ASSERT(0 < in_len);
    if (sii_uc_ss_istreq_ss(in_info->fDefaultHost, in_info->fDefaultHostLength, in_s, in_len)) { /* Remove default host. */
        *out_t = sii_nil;
        *out_len = 0;
        return SII_E_OK;
    }

    len = in_len;
    buf = sii_memory_alloc(sii_sizeof(sii_char) * len);
    if (buf == sii_nil)
        return SII_E_NOMEM;

    s = in_s;
    t = buf;
    for (i = 0; i < len; i++) {
        *t++ = sii_reint_cast(sii_char, *s++);
    }
    *out_t = buf;
    *out_len = len;
    return SII_E_OK;
}

/* complete_empty_path, remove_dot_segments */
static sii_int
sii_uri_make_normalized_string_filescheme_path(sii_wchar *in_s, sii_int in_len, sii_int in_charset, sii_char **out_t, sii_int *out_len)
{
    sii_int len1, len2, i, err;
    sii_char *buf2, *t;
    sii_wchar *buf1, *s;

    buf1 = sii_nil;
    buf2 = sii_nil;

#ifdef SII_CONFIG_DEBUG
    s = in_s;
    for (i = 0; i < in_len; i++) {
        SII_ASSERT(sii_reint_cast(sii_int, *s++) <= 0x7f);
    }
#endif

    if (in_len == 0) {
        sii_char *buf;

        buf = sii_memory_alloc(sii_sizeof(sii_char) * 1);
        if (buf == sii_nil)
            return SII_E_NOMEM;
        *buf = SII_C('/');
        *out_t = buf;
        *out_len = 1;
        return SII_E_OK;
    }

    SII_ASSERT(0 < in_len);

    err = sii_uri_make_removed_dot_segments(in_s, in_len, &buf1, &len1);
    if (err != SII_E_OK)
        goto error_exit0;

    len2 = len1;
    buf2 = sii_memory_alloc(sii_sizeof(sii_char) * len2);
    if (buf2 == sii_nil) {
        err = SII_E_NOMEM;
        goto error_exit1;
    }
    s = buf1;
    t = buf2;
    for (i = 0; i < len1; i++) {
        *t++ = sii_reint_cast(sii_char, *s++);
    }
    *out_t = buf2;
    *out_len = len2;
    err = SII_E_OK;

error_exit1:
    if (buf1 != sii_nil)
        sii_memory_free(buf1);
error_exit0:
    return err;
}

sii_int
FURIStringFILE__MakeNormalized(FURIStringSchemeInfo *in_info, sii_uc_split_ss in_ss[], sii_int in_charset, sii_ac_split_ss out_ss[])
{
    sii_int len_scheme, len_authority, len_host, len_path, err;
    sii_char *buf_scheme, *buf_host, *buf_path;

    buf_scheme = buf_host = buf_path = sii_nil;

    len_scheme = in_ss[FURIString_COMPONENT_TYPE_SCHEME].chars;
    len_authority = in_ss[FURIString_COMPONENT_TYPE_AUTHORITY].chars;
    len_host = in_ss[FURIString_COMPONENT_TYPE_HOST].chars;
    len_path = in_ss[FURIString_COMPONENT_TYPE_PATH].chars;

    if (len_authority == FURIString_COMPONENT_UNDEFINED) /* File scheme must have "//"(cf. RFC 1738). */
        return SII_E_INVAL;

    SII_ASSERT(len_scheme != FURIString_COMPONENT_UNDEFINED && len_scheme != 0);
    err = sii_uri_make_normalized_string_scheme(in_ss[FURIString_COMPONENT_TYPE_SCHEME].s, len_scheme, &buf_scheme, &len_scheme);
    if (err != SII_E_OK)
        goto error_exit0;

    if (len_host != FURIString_COMPONENT_UNDEFINED && len_host != 0) {
        err = sii_uri_make_normalized_string_filescheme_host(in_ss[FURIString_COMPONENT_TYPE_HOST].s, len_host, in_info, &buf_host, &len_host);
        if (err != SII_E_OK)
            goto error_exit1;
    }

    SII_ASSERT(len_path == 0 || len_path != FURIString_COMPONENT_UNDEFINED && len_path != 0);
    err = sii_uri_make_normalized_string_filescheme_path(in_ss[FURIString_COMPONENT_TYPE_PATH].s, len_path, FCodec_CHARSET_UTF8, &buf_path, &len_path);
    if (err != SII_E_OK)
        goto error_exit2;

    SII_AC_SPLIT_SS_SET(out_ss[FURIString_COMPONENT_TYPE_SCHEME], buf_scheme, len_scheme);
    SII_AC_SPLIT_SS_SET(out_ss[FURIString_COMPONENT_TYPE_AUTHORITY], buf_host, len_host); /* Head of AUTHORITY is the head of HOST. */
    SII_AC_SPLIT_SS_SET(out_ss[FURIString_COMPONENT_TYPE_USERINFO], sii_nil, FURIString_COMPONENT_UNDEFINED);
    SII_AC_SPLIT_SS_SET(out_ss[FURIString_COMPONENT_TYPE_HOST], buf_host, len_host);
    SII_AC_SPLIT_SS_SET(out_ss[FURIString_COMPONENT_TYPE_PORT], sii_nil, FURIString_COMPONENT_UNDEFINED);
    SII_AC_SPLIT_SS_SET(out_ss[FURIString_COMPONENT_TYPE_PATH], buf_path, len_path);
    SII_AC_SPLIT_SS_SET(out_ss[FURIString_COMPONENT_TYPE_QUERY], sii_nil, FURIString_COMPONENT_UNDEFINED);
    SII_AC_SPLIT_SS_SET(out_ss[FURIString_COMPONENT_TYPE_FRAGMENT], sii_nil, FURIString_COMPONENT_UNDEFINED);
    return err;

 error_exit2:
    if (buf_host != sii_nil)
        sii_memory_free(buf_host);
 error_exit1:
    if (buf_scheme != sii_nil)
        sii_memory_free(buf_scheme);
 error_exit0:
    return SII_E_OK;
}

#define FURIStringFILE__MakeReadable FURIStringGENERIC__MakeReadable

SII_PRIVATE SII_ROM sii_wchar host_file[] = {'l', 'o', 'c', 'a', 'l', 'h', 'o', 's', 't'};
SII_PRIVATE SII_ROM FURIStringSchemeInfo cFURIStringFILESchemeInfo = {
    SII_VCNAM_SCHEME_INFO_FILE,
    SII_VCLEN_SCHEME_INFO_FILE,
    FURIStringSchemeInfo_SCHEME_ID_FILE,
    sii_const_cast(sii_wchar *, host_file),
    9,
    -1,
    FURIStringSchemeInfo_HIERARCHICAL,
    FURIStringFILE__Split,
    FURIStringFILE__MakeNormalized,
    FURIStringFILE__MakeReadable
};

/*                */
/* Data scheme    */
/*                */
static sii_int
sii_uri_make_normalized_string_datascheme_path(sii_wchar *in_s, sii_int in_len, sii_int in_charset, sii_char **out_t, sii_int *out_len)
{
    sii_int err, len;
    sii_char *buf;

    buf = sii_nil;

    if (in_len == 0) {
        *out_t = sii_nil;
        *out_len = 0;
        return SII_E_OK;
    }

    SII_ASSERT(0 < in_len);

    err = sii_uri_make_encoded_string(in_s, in_len, in_charset, &buf, &len);
    if (err != SII_E_OK)
        goto error_exit0;

    err = sii_uri_make_percentencoded_string(buf, len, URI_ISRFC2396_UNRESERVED | URI_ISRFC2396_RESERVED, out_t, out_len);

    if (buf != sii_nil)
        sii_memory_free(buf);
error_exit0:
    return err;
}

sii_int
FURIStringDATA__MakeNormalized(FURIStringSchemeInfo *in_info, sii_uc_split_ss in_ss[], sii_int in_charset, sii_ac_split_ss out_ss[])
{
    sii_int len_scheme, len_path, err;
    sii_char *buf_scheme, *buf_path;

    buf_scheme = buf_path = sii_nil;

    len_scheme = in_ss[FURIString_COMPONENT_TYPE_SCHEME].chars;
    len_path = in_ss[FURIString_COMPONENT_TYPE_PATH].chars;

    SII_ASSERT(len_scheme != FURIString_COMPONENT_UNDEFINED && len_scheme != 0);
    err = sii_uri_make_normalized_string_scheme(in_ss[FURIString_COMPONENT_TYPE_SCHEME].s, len_scheme, &buf_scheme, &len_scheme);
    if (err != SII_E_OK)
        goto error_exit0;

    if (len_path != FURIString_COMPONENT_UNDEFINED && len_path != 0) {
        err = sii_uri_make_normalized_string_datascheme_path(in_ss[FURIString_COMPONENT_TYPE_PATH].s, len_path, in_charset, &buf_path, &len_path);
        if (err != SII_E_OK)
            goto error_exit1;
    }

    SII_AC_SPLIT_SS_SET(out_ss[FURIString_COMPONENT_TYPE_SCHEME], buf_scheme, len_scheme);
    SII_AC_SPLIT_SS_SET(out_ss[FURIString_COMPONENT_TYPE_AUTHORITY], sii_nil, FURIString_COMPONENT_UNDEFINED);
    SII_AC_SPLIT_SS_SET(out_ss[FURIString_COMPONENT_TYPE_USERINFO], sii_nil, FURIString_COMPONENT_UNDEFINED);
    SII_AC_SPLIT_SS_SET(out_ss[FURIString_COMPONENT_TYPE_HOST], sii_nil, FURIString_COMPONENT_UNDEFINED);
    SII_AC_SPLIT_SS_SET(out_ss[FURIString_COMPONENT_TYPE_PORT], sii_nil, FURIString_COMPONENT_UNDEFINED);
    SII_AC_SPLIT_SS_SET(out_ss[FURIString_COMPONENT_TYPE_PATH], buf_path, len_path);
    SII_AC_SPLIT_SS_SET(out_ss[FURIString_COMPONENT_TYPE_QUERY], sii_nil, FURIString_COMPONENT_UNDEFINED);
    SII_AC_SPLIT_SS_SET(out_ss[FURIString_COMPONENT_TYPE_FRAGMENT], sii_nil, FURIString_COMPONENT_UNDEFINED);
    return SII_E_OK;

 error_exit1:
    if (buf_scheme != sii_nil)
        sii_memory_free(buf_scheme);
 error_exit0:
    return err;
}

#define FURIStringDATA__Split FURIStringUNKNOWN__Split
#define FURIStringDATA__MakeReadable FURIStringGENERIC__MakeReadable

SII_PRIVATE SII_ROM FURIStringSchemeInfo cFURIStringDATASchemeInfo = {
    SII_VCNAM_SCHEME_INFO_DATA,    /* scheme literal */
    SII_VCLEN_SCHEME_INFO_DATA,              /* scheme literal length */
    FURIStringSchemeInfo_SCHEME_ID_DATA, /* scheme ID */
    sii_nil,        /* default host literal */
    0,              /* default host literal length */
    -1,             /* default port */
    0,
    FURIStringDATA__Split,
    FURIStringDATA__MakeNormalized,
    FURIStringDATA__MakeReadable
};

/*              */
/* about scheme */
/*              */
#define FURIStringABOUT__Split FURIStringUNKNOWN__Split
#define FURIStringABOUT__MakeNormalized FURIStringDATA__MakeNormalized
#define FURIStringABOUT__MakeReadable FURIStringGENERIC__MakeReadable
SII_PRIVATE SII_ROM FURIStringSchemeInfo cFURIStringABOUTSchemeInfo = {
    SII_VCNAM_SCHEME_INFO_ABOUT,    /* scheme literal */
    SII_VCLEN_SCHEME_INFO_ABOUT,              /* scheme literal length */
    FURIStringSchemeInfo_SCHEME_ID_ABOUT, /* scheme ID */
    sii_nil,        /* default host literal */
    0,              /* default host literal length */
    -1,             /* default port */
    FURIStringSchemeInfo_HIERARCHICAL, /* @todo [TBD] about scheme is non-hierarchical. Clear this flag after sii_browsingcontext_resolve_uri() uses the document base URL of the creator Document. */
    FURIStringABOUT__Split,
    FURIStringABOUT__MakeNormalized,
    FURIStringABOUT__MakeReadable
};

/*                   */
/* javascript scheme */
/*                   */
#define FURIStringJAVASCRIPT__Split FURIStringUNKNOWN__Split
#define FURIStringJAVASCRIPT__MakeNormalized FURIStringUNKNOWN__MakeNormalized
#define FURIStringJAVASCRIPT__MakeReadable FURIStringGENERIC__MakeReadable
SII_PRIVATE SII_ROM FURIStringSchemeInfo cFURIStringJAVASCRIPTSchemeInfo = {
    SII_VCNAM_SCHEME_INFO_JAVASCRIPT,    /* scheme literal */
    SII_VCLEN_SCHEME_INFO_JAVASCRIPT,              /* scheme literal length */
    FURIStringSchemeInfo_SCHEME_ID_JAVASCRIPT, /* scheme ID */
    sii_nil,        /* default host literal */
    0,              /* default host literal length */
    -1,             /* default port */
    0,
    FURIStringJAVASCRIPT__Split,
    FURIStringJAVASCRIPT__MakeNormalized,
    FURIStringJAVASCRIPT__MakeReadable
};

/*                  */
/* FURIStringGlobal */
/*                  */

static sii_bool
FURIStringGlobal_AddSchemeInfo(FURIStringGlobal *self, FURIStringSchemeInfo *in_info)
{
    FURIStringSchemeInfo **info;
    
    info = FList_NewItem(&self->fSchemeInfoList, sii_sizeof(*info));
    if (!info) {
        return sii_false;
    }
    *info = in_info;
    FList_Append(&self->fSchemeInfoList, info);
    return sii_true;
}

/*            */
/* FURIString */
/*            */

/* RFC3986 5.2.3.  Merge Paths */
static sii_int
sii_uri_make_merged_path(sii_uc_split_ss in_ss_base[], sii_uc_split_ss in_ss_rel[], sii_wchar **out_t, sii_int *out_len)
{
    sii_wchar *s, *t, *buf, *s_path_base, *s_path_rel;
    sii_int c, len, len_path_base, len_path_rel;

    s_path_base = in_ss_base[FURIString_COMPONENT_TYPE_PATH].s;
    len_path_base = in_ss_base[FURIString_COMPONENT_TYPE_PATH].chars;
    s_path_rel = in_ss_rel[FURIString_COMPONENT_TYPE_PATH].s;
    len_path_rel = in_ss_rel[FURIString_COMPONENT_TYPE_PATH].chars;

    buf = sii_memory_alloc(sii_sizeof(sii_wchar) * (len_path_base + len_path_rel + 1));
    if (buf == sii_nil)
        return SII_E_NOMEM;

    t = buf;
    if (in_ss_base[FURIString_COMPONENT_TYPE_AUTHORITY].chars != FURIString_COMPONENT_UNDEFINED && len_path_base == 0) {
        *t++ = '/';
        sii_uc_strncpy(t, s_path_rel, len_path_rel);
        *out_t = buf;
        *out_len = 1 + len_path_rel;
        return SII_E_OK;
    } else {
        s = s_path_base + len_path_base - 1; /* tail of base path. */
        len = len_path_base;
        while (0 < len) {
            c = *s--;
            if (c == '/') {
                break;
            }
            len--;
        }
        s = s_path_base;
        while (0 < len--) {
            *t++ = *s++;
        }
        s = s_path_rel;
        len = len_path_rel;
        while (0 < len--) {
            *t++ = *s++;
        }
        *out_t = buf;
        *out_len = t - buf;
        return SII_E_OK;
    }
}

/* RFC3986 5.2.2.  Transform References */
/* Note: Caller function must free out_target_ss[FURIString_COMPONENT_TYPE_PATH]. */
static sii_int
sii_uri_make_transformed_reference(sii_uc_split_ss in_base_ss[], sii_uc_split_ss in_rel_ss[], sii_uc_split_ss out_target_ss[])
{
    sii_int len_scheme, len_authority, len_path, len_query, len_fragment, len_userinfo, len_host, len_port, err;
    sii_wchar *s_scheme, *s_authority, *s_userinfo, *s_host, *s_port, *s_path, *s_query, *s_fragment, *buf;

    s_scheme = s_authority = s_userinfo = s_host = s_port = s_path = s_query = s_fragment = buf = sii_nil;
    len_scheme = len_authority = len_userinfo = len_port = len_query = len_fragment = FURIString_COMPONENT_UNDEFINED;
    len_host = len_path = 0;

    if (in_rel_ss[FURIString_COMPONENT_TYPE_SCHEME].chars != FURIString_COMPONENT_UNDEFINED) {
        s_scheme = in_rel_ss[FURIString_COMPONENT_TYPE_SCHEME].s;
        len_scheme = in_rel_ss[FURIString_COMPONENT_TYPE_SCHEME].chars;
        s_authority = in_rel_ss[FURIString_COMPONENT_TYPE_AUTHORITY].s;
        len_authority = in_rel_ss[FURIString_COMPONENT_TYPE_AUTHORITY].chars;
        s_userinfo = in_rel_ss[FURIString_COMPONENT_TYPE_USERINFO].s;
        len_userinfo = in_rel_ss[FURIString_COMPONENT_TYPE_USERINFO].chars;
        s_host = in_rel_ss[FURIString_COMPONENT_TYPE_HOST].s;
        len_host = in_rel_ss[FURIString_COMPONENT_TYPE_HOST].chars;
        s_port = in_rel_ss[FURIString_COMPONENT_TYPE_PORT].s;
        len_port = in_rel_ss[FURIString_COMPONENT_TYPE_PORT].chars;
        err = sii_uri_make_removed_dot_segments(in_rel_ss[FURIString_COMPONENT_TYPE_PATH].s, in_rel_ss[FURIString_COMPONENT_TYPE_PATH].chars, &s_path, &len_path);
        if (err != SII_E_OK)
            goto error_exit0;
        s_query = in_rel_ss[FURIString_COMPONENT_TYPE_QUERY].s;
        len_query = in_rel_ss[FURIString_COMPONENT_TYPE_QUERY].chars;
    } else {
        if (in_rel_ss[FURIString_COMPONENT_TYPE_AUTHORITY].chars != FURIString_COMPONENT_UNDEFINED) {
            s_authority = in_rel_ss[FURIString_COMPONENT_TYPE_AUTHORITY].s;
            len_authority = in_rel_ss[FURIString_COMPONENT_TYPE_AUTHORITY].chars;
            s_userinfo = in_rel_ss[FURIString_COMPONENT_TYPE_USERINFO].s;
            len_userinfo = in_rel_ss[FURIString_COMPONENT_TYPE_USERINFO].chars;
            s_host = in_rel_ss[FURIString_COMPONENT_TYPE_HOST].s;
            len_host = in_rel_ss[FURIString_COMPONENT_TYPE_HOST].chars;
            s_port = in_rel_ss[FURIString_COMPONENT_TYPE_PORT].s;
            len_port = in_rel_ss[FURIString_COMPONENT_TYPE_PORT].chars;
            err = sii_uri_make_removed_dot_segments(in_rel_ss[FURIString_COMPONENT_TYPE_PATH].s, in_rel_ss[FURIString_COMPONENT_TYPE_PATH].chars, &s_path, &len_path);
            if (err != SII_E_OK)
                goto error_exit0;
            s_query = in_rel_ss[FURIString_COMPONENT_TYPE_QUERY].s;
            len_query = in_rel_ss[FURIString_COMPONENT_TYPE_QUERY].chars;
        } else {
            if (in_rel_ss[FURIString_COMPONENT_TYPE_PATH].chars == 0) {
                len_path = in_base_ss[FURIString_COMPONENT_TYPE_PATH].chars;
                s_path = sii_memory_alloc(sii_sizeof(sii_wchar) * len_path);
                if (s_path == sii_nil) {
                    err = SII_E_NOMEM;
                    goto error_exit0;
                }
                sii_memcpy(s_path, in_base_ss[FURIString_COMPONENT_TYPE_PATH].s, sii_sizeof(sii_wchar) * len_path);
                if (in_rel_ss[FURIString_COMPONENT_TYPE_QUERY].chars != FURIString_COMPONENT_UNDEFINED) {
                    s_query = in_rel_ss[FURIString_COMPONENT_TYPE_QUERY].s;
                    len_query = in_rel_ss[FURIString_COMPONENT_TYPE_QUERY].chars;
                } else {
                    s_query = in_base_ss[FURIString_COMPONENT_TYPE_QUERY].s;
                    len_query = in_base_ss[FURIString_COMPONENT_TYPE_QUERY].chars;
                }
            } else {
                if (*(in_rel_ss[FURIString_COMPONENT_TYPE_PATH].s) == SII_C('/')) {
                    err = sii_uri_make_removed_dot_segments(in_rel_ss[FURIString_COMPONENT_TYPE_PATH].s, in_rel_ss[FURIString_COMPONENT_TYPE_PATH].chars, &s_path, &len_path);
                    if (err != SII_E_OK)
                        goto error_exit0;
                } else {
                    err = sii_uri_make_merged_path(in_base_ss, in_rel_ss, &buf, &len_path);
                    if (err != SII_E_OK)
                        goto error_exit0;
                    err = sii_uri_make_removed_dot_segments(buf, len_path, &s_path, &len_path);
                    if (err != SII_E_OK)
                        goto error_exit1;
                }
                s_query = in_rel_ss[FURIString_COMPONENT_TYPE_QUERY].s;
                len_query = in_rel_ss[FURIString_COMPONENT_TYPE_QUERY].chars;
            }
            s_authority = in_base_ss[FURIString_COMPONENT_TYPE_AUTHORITY].s;
            len_authority = in_base_ss[FURIString_COMPONENT_TYPE_AUTHORITY].chars;
            s_userinfo = in_base_ss[FURIString_COMPONENT_TYPE_USERINFO].s;
            len_userinfo = in_base_ss[FURIString_COMPONENT_TYPE_USERINFO].chars;
            s_host = in_base_ss[FURIString_COMPONENT_TYPE_HOST].s;
            len_host = in_base_ss[FURIString_COMPONENT_TYPE_HOST].chars;
            s_port = in_base_ss[FURIString_COMPONENT_TYPE_PORT].s;
            len_port = in_base_ss[FURIString_COMPONENT_TYPE_PORT].chars;
        }
        s_scheme = in_base_ss[FURIString_COMPONENT_TYPE_SCHEME].s;
        len_scheme = in_base_ss[FURIString_COMPONENT_TYPE_SCHEME].chars;
    }
    s_fragment = in_rel_ss[FURIString_COMPONENT_TYPE_FRAGMENT].s;
    len_fragment = in_rel_ss[FURIString_COMPONENT_TYPE_FRAGMENT].chars;

    out_target_ss[FURIString_COMPONENT_TYPE_SCHEME].s = s_scheme;
    out_target_ss[FURIString_COMPONENT_TYPE_SCHEME].chars = len_scheme;
    out_target_ss[FURIString_COMPONENT_TYPE_AUTHORITY].s = s_authority;
    out_target_ss[FURIString_COMPONENT_TYPE_AUTHORITY].chars = len_authority;
    out_target_ss[FURIString_COMPONENT_TYPE_USERINFO].s = s_userinfo;
    out_target_ss[FURIString_COMPONENT_TYPE_USERINFO].chars = len_userinfo;
    out_target_ss[FURIString_COMPONENT_TYPE_HOST].s = s_host;
    out_target_ss[FURIString_COMPONENT_TYPE_HOST].chars = len_host;
    out_target_ss[FURIString_COMPONENT_TYPE_PORT].s = s_port;
    out_target_ss[FURIString_COMPONENT_TYPE_PORT].chars = len_port;
    out_target_ss[FURIString_COMPONENT_TYPE_PATH].s = s_path;
    out_target_ss[FURIString_COMPONENT_TYPE_PATH].chars = len_path;
    out_target_ss[FURIString_COMPONENT_TYPE_QUERY].s = s_query;
    out_target_ss[FURIString_COMPONENT_TYPE_QUERY].chars = len_query;
    out_target_ss[FURIString_COMPONENT_TYPE_FRAGMENT].s = s_fragment;
    out_target_ss[FURIString_COMPONENT_TYPE_FRAGMENT].chars = len_fragment;
    err = SII_E_OK;

error_exit1:
    if (buf != sii_nil)
        sii_memory_free(buf);
error_exit0:
    return err;
}

/* RFC3986 5.3.  Component Recomposition */
static sii_int
sii_uri_make_recomposed_string(sii_ac_split_ss in_ss[], sii_char **out_s, sii_int *out_len)
{
    sii_int len, len_scheme, len_authority, len_path, len_query, len_fragment;
    sii_char *buf;

    len = 0;
    len_scheme = in_ss[FURIString_COMPONENT_TYPE_SCHEME].chars;
    len_authority = in_ss[FURIString_COMPONENT_TYPE_AUTHORITY].chars;
    len_path = in_ss[FURIString_COMPONENT_TYPE_PATH].chars;
    len_query = in_ss[FURIString_COMPONENT_TYPE_QUERY].chars;
    len_fragment = in_ss[FURIString_COMPONENT_TYPE_FRAGMENT].chars;

    buf = sii_memory_alloc(sii_sizeof(sii_char) * (len_scheme + len_authority + len_path + len_query + len_fragment + 5)); /* Add 5 for delimiters([scheme]://[authority][path]?[query]#[fragment]). */
    if (buf == sii_nil)
        return SII_E_NOMEM;

    SII_ASSERT(len_scheme != FURIString_COMPONENT_UNDEFINED);
    SII_ASSERT(0 < len_scheme);
    sii_memcpy(buf, in_ss[FURIString_COMPONENT_TYPE_SCHEME].s, sii_sizeof(sii_char) * len_scheme); len += len_scheme;
    *(buf + len) = SII_C(':'); len++;
    if (len_authority != FURIString_COMPONENT_UNDEFINED) {
        *(buf + len) = SII_C('/'); len++;
        *(buf + len) = SII_C('/'); len++;
        if (0 < len_authority) {
            sii_memcpy(buf + len, in_ss[FURIString_COMPONENT_TYPE_AUTHORITY].s, sii_sizeof(sii_char) * len_authority); len += len_authority;
        } else {
            /* do nothing. */
        }
    }
    if (len_path != FURIString_COMPONENT_UNDEFINED && len_path != 0) {
        sii_memcpy(buf + len, in_ss[FURIString_COMPONENT_TYPE_PATH].s, sii_sizeof(sii_char) * len_path); len += len_path;
    } else {
        SII_ASSERT(len_path == 0); /* javascript, about and data scheme allow empty path. */
        /* do nothing. */
    }
    if (len_query != FURIString_COMPONENT_UNDEFINED) {
        *(buf + len) = SII_C('?'); len++;
        if (0 < len_query) {
            sii_memcpy(buf + len, in_ss[FURIString_COMPONENT_TYPE_QUERY].s, sii_sizeof(sii_char) * len_query); len += len_query;
        } else {
            /* do nothing. */
        }
    }
    if (len_fragment != FURIString_COMPONENT_UNDEFINED) {
        *(buf + len) = SII_C('#'); len++;
        if (0 < len_fragment) {
            sii_memcpy(buf + len, in_ss[FURIString_COMPONENT_TYPE_FRAGMENT].s, sii_sizeof(sii_char) * len_fragment); len += len_fragment;
        } else {
            /* do nothing. */
        }
    }

    *out_s = buf;
    *out_len = len;
    return SII_E_OK;
}

/* Split and validate scheme. Empty scheme(ex.":foo/bar") is invalid. */
/* out_len does not include ':' */
static sii_bool
sii_uri_split_scheme(sii_wchar *in_s, sii_int in_len, sii_wchar **out_s, sii_int *out_len)
{
    sii_wchar *s;
    sii_int c, i;

    SII_ASSERT(0 < in_len);
    s = in_s;
    c = *s;
    if (0xff < c || !sii_ac_isalpha(c)) /* First character of scheme must be alphabet(cf. RFC3986). */
        return sii_false;
    s++;
    for (i = 1; i < in_len; i++) {
        c = *s;
        if (c == SII_C(':')) {
            *out_s = in_s;
            *out_len = s - in_s;
            return sii_true;
        } else if (0xff < c || !sii_uri_ac_isrfc3986_scheme(c)) {
            return sii_false;
        } else {
            s++;
        }
    }
    return sii_false;
}

/* out_status         */
/* SII_E_OK           */
/* SII_E_INVAL        */
/* SII_E_NOMEM        */
/* SII_E_GENERIC      */
/* FURIString->fBuffer is null-terminated just like FString. */
FURIString *
FURIString_MakeAbsSS(FURIString *in_uri_base, sii_wchar *in_s_rel, sii_int in_len_rel, sii_int in_charset, sii_int *out_err)
{
    sii_bool ok, local_alloc;
    sii_int i, len, len_target, len_normalized, charset, err, offset;
    sii_char *cs, *s_normalized;
    sii_wchar *s, *s_target;
    sii_ac_split_ss ss_normalized[FURIString_COMPONENT_TYPE_Enums];
    sii_uc_split_ss ss_rel[FURIString_COMPONENT_TYPE_Enums], ss_target[FURIString_COMPONENT_TYPE_Enums];
    FURIStringGlobal *us_g;
    FURIStringSchemeInfo **_info, *info;
    FURIString *uri;

    if (in_s_rel == sii_nil || in_len_rel <= 0) {
        err = SII_E_GENERIC;
        uri = sii_nil;
        goto error_exit0;
    }

    us_g = sii_global_variable_get(SII_PACKAGE_GLOBAL_URI);

    /* Find schemeinfo */
    ok = sii_uri_split_scheme(in_s_rel, in_len_rel, &s, &len);
    if(ok) { /* scheme found */
        _info = FList_First(&us_g->fSchemeInfoList);
        while (_info) {
            if (sii_uc_ss_istreq_ss((*_info)->fScheme, (*_info)->fSchemeLength, s , len)) {
                info = *_info;
                goto schemeinfo_found;
            }
            _info = FList_Next(&us_g->fSchemeInfoList, _info);
        }
        _info = FList_Last(&us_g->fSchemeInfoList); /* Scheme is regarded as UnknownScheme. Dirty. */
        info = *_info;
    } else {
        if (in_uri_base == sii_nil) {
            err = SII_E_INVAL;
            uri = sii_nil;
            goto error_exit0;
        } else {
            if (!in_uri_base->fSchemeInfo->fFlag & FURIStringSchemeInfo_HIERARCHICAL) {
                /* "data:hogehoge" + "http://host/path" is assumed. */
                /* "data:hogehoge" + "/path?fragment" is not assumed. */
                err = SII_E_GENERIC;
                uri = sii_nil;
                goto error_exit0;
            }
            info = in_uri_base->fSchemeInfo;
        }
    }
schemeinfo_found:
    /* Transform URI-reference to the target URI. */
    if ((info->fFlag & FURIStringSchemeInfo_HIERARCHICAL) && in_uri_base != sii_nil) {
        (*info->fSplitProc)(in_s_rel, in_len_rel, ss_rel);
        err = sii_uri_make_transformed_reference(in_uri_base->fComponentSS, ss_rel, ss_target);
/*        err = sii_uri_make_recomposed_string(in_uri_base->fBuffer, in_uri_base->fComponentOffLen, in_s_rel, offlen_rel, &s_target, offlen_target, &len_target); */
        if (err != SII_E_OK) {
            uri = sii_nil;
            goto error_exit0;
        }
        local_alloc = sii_true;
    } else { /* (in_uri_base == sii_nil) or (in_s_rel has scheme component) */
        len_target = in_len_rel;
        s_target = in_s_rel;
        local_alloc = sii_false;

        (*info->fSplitProc)(in_s_rel, in_len_rel, ss_target);
    }

    /* Normalize target URI. */
    /* If in_charset == FCodec_CHARSET_UTFXXX, then in_s_rel is encoded to UTF8. This is the same action of FireFox3.0.8. */
    if (in_charset == FCodec_CHARSET_UTF16BE ||
        in_charset == FCodec_CHARSET_UTF16LE ||
        in_charset == FCodec_CHARSET_UTF16NE ||
        in_charset == FCodec_CHARSET_UTF32BE ||
        in_charset == FCodec_CHARSET_UTF32LE ||
        in_charset == FCodec_CHARSET_UTF32NE) {
            charset = FCodec_CHARSET_UTF8;
    } else {
        charset = in_charset;
    }
    err = (*info->fMakeNormalizedProc)(info, ss_target, charset, ss_normalized);
    if (err != SII_E_OK) {
        uri = sii_nil;
        goto error_exit1;
    }

    /* Construct FURIString. */
    err = sii_uri_make_recomposed_string(ss_normalized, &s_normalized, &len_normalized);
    if (err != SII_E_OK) {
        uri = sii_nil;
        goto error_exit2;
    }
    uri = FBag_NewItem(&us_g->fURIStringBag, SII_OFFSETOF(FURIString, fBuffer) + sii_sizeof(sii_wchar) * len_normalized);
    uri->fSchemeInfo = info;
    uri->fLength = len_normalized;
    /* @todo [TBD] Type of FURIString::fComponentSS should be sii_char. */
    offset = 0;
    SII_UC_SPLIT_SS_SET(uri->fComponentSS[FURIString_COMPONENT_TYPE_SCHEME], uri->fBuffer + offset, ss_normalized[FURIString_COMPONENT_TYPE_SCHEME].chars);
    offset += ss_normalized[FURIString_COMPONENT_TYPE_SCHEME].chars + 1; /* Add 1 for ':'. */
    if (ss_normalized[FURIString_COMPONENT_TYPE_AUTHORITY].chars != FURIString_COMPONENT_UNDEFINED) {
        offset += 2; /* Add 2 for "//". */
    }
    SII_UC_SPLIT_SS_SET(uri->fComponentSS[FURIString_COMPONENT_TYPE_AUTHORITY], uri->fBuffer + offset, ss_normalized[FURIString_COMPONENT_TYPE_AUTHORITY].chars);
    SII_UC_SPLIT_SS_SET(uri->fComponentSS[FURIString_COMPONENT_TYPE_USERINFO], uri->fBuffer + offset, ss_normalized[FURIString_COMPONENT_TYPE_USERINFO].chars);
    if (ss_normalized[FURIString_COMPONENT_TYPE_USERINFO].chars != FURIString_COMPONENT_UNDEFINED) {
        offset += ss_normalized[FURIString_COMPONENT_TYPE_USERINFO].chars + 1; /* Add 1 for '@'. */
    }
    SII_UC_SPLIT_SS_SET(uri->fComponentSS[FURIString_COMPONENT_TYPE_HOST], uri->fBuffer + offset, ss_normalized[FURIString_COMPONENT_TYPE_HOST].chars);
    if (ss_normalized[FURIString_COMPONENT_TYPE_HOST].chars != FURIString_COMPONENT_UNDEFINED) {
        offset += ss_normalized[FURIString_COMPONENT_TYPE_HOST].chars;
    }
    if (ss_normalized[FURIString_COMPONENT_TYPE_PORT].chars != FURIString_COMPONENT_UNDEFINED) {
        offset++; /* Add 1 for ':'. */
    }
    SII_UC_SPLIT_SS_SET(uri->fComponentSS[FURIString_COMPONENT_TYPE_PORT], uri->fBuffer + offset, ss_normalized[FURIString_COMPONENT_TYPE_PORT].chars);
    if (ss_normalized[FURIString_COMPONENT_TYPE_PORT].chars != FURIString_COMPONENT_UNDEFINED) {
        offset += ss_normalized[FURIString_COMPONENT_TYPE_PORT].chars;
    }
    SII_UC_SPLIT_SS_SET(uri->fComponentSS[FURIString_COMPONENT_TYPE_PATH], uri->fBuffer + offset, ss_normalized[FURIString_COMPONENT_TYPE_PATH].chars);
    offset += ss_normalized[FURIString_COMPONENT_TYPE_PATH].chars;
    if (ss_normalized[FURIString_COMPONENT_TYPE_QUERY].chars != FURIString_COMPONENT_UNDEFINED) {
        offset += 1; /* Add 1 for '?'. */
    }
    SII_UC_SPLIT_SS_SET(uri->fComponentSS[FURIString_COMPONENT_TYPE_QUERY], uri->fBuffer + offset, ss_normalized[FURIString_COMPONENT_TYPE_QUERY].chars);
    if (ss_normalized[FURIString_COMPONENT_TYPE_QUERY].chars != FURIString_COMPONENT_UNDEFINED) {
        offset += ss_normalized[FURIString_COMPONENT_TYPE_QUERY].chars;
    }
    if (ss_normalized[FURIString_COMPONENT_TYPE_FRAGMENT].chars != FURIString_COMPONENT_UNDEFINED) {
        offset += 1; /* Add 1 for '#'. */
    }
    SII_UC_SPLIT_SS_SET(uri->fComponentSS[FURIString_COMPONENT_TYPE_FRAGMENT], uri->fBuffer + offset, ss_normalized[FURIString_COMPONENT_TYPE_FRAGMENT].chars);
    uri->fRefCount = 1;
    cs = s_normalized;
    for (i = 0; i < len_normalized; i++) { /* @todo [TBD] Type of FURIString::fBuffer should be sii_char. */
        uri->fBuffer[i] = sii_reint_cast(sii_wchar, *cs++);
    }
    err = SII_E_OK;

    sii_memory_free(s_normalized);
error_exit2:
    if (ss_normalized[FURIString_COMPONENT_TYPE_SCHEME].chars != FURIString_COMPONENT_UNDEFINED && ss_normalized[FURIString_COMPONENT_TYPE_SCHEME].chars != 0) {
        sii_memory_free(ss_normalized[FURIString_COMPONENT_TYPE_SCHEME].s);
    }
    if (ss_normalized[FURIString_COMPONENT_TYPE_AUTHORITY].chars != FURIString_COMPONENT_UNDEFINED && ss_normalized[FURIString_COMPONENT_TYPE_AUTHORITY].chars != 0) {
        sii_memory_free(ss_normalized[FURIString_COMPONENT_TYPE_AUTHORITY].s); /* USERINFO, HOST and PORT component is substring of AUTHORITY. */
    }
    if (ss_normalized[FURIString_COMPONENT_TYPE_PATH].chars != FURIString_COMPONENT_UNDEFINED && ss_normalized[FURIString_COMPONENT_TYPE_PATH].chars != 0) {
        sii_memory_free(ss_normalized[FURIString_COMPONENT_TYPE_PATH].s);
    }
    if (ss_normalized[FURIString_COMPONENT_TYPE_QUERY].chars != FURIString_COMPONENT_UNDEFINED && ss_normalized[FURIString_COMPONENT_TYPE_QUERY].chars != 0) {
        sii_memory_free(ss_normalized[FURIString_COMPONENT_TYPE_QUERY].s);
    }
    if (ss_normalized[FURIString_COMPONENT_TYPE_FRAGMENT].chars != FURIString_COMPONENT_UNDEFINED && ss_normalized[FURIString_COMPONENT_TYPE_FRAGMENT].chars != 0) {
        sii_memory_free(ss_normalized[FURIString_COMPONENT_TYPE_FRAGMENT].s);
    }
error_exit1:
    if (local_alloc && ss_target[FURIString_COMPONENT_TYPE_PATH].s != sii_nil)
        sii_memory_free(ss_target[FURIString_COMPONENT_TYPE_PATH].s);
error_exit0:
    *out_err = err;
    return uri;
}

FURIString *
FURIString_MakeAbsSSA(FURIString *in_uri_base, sii_char *in_s_rel, sii_int in_len_rel, sii_int in_charset, sii_int *out_err)
{
    sii_int len;
    sii_wchar *s_rel, *s;
    FURIString *uri;
    
    if (in_s_rel == sii_nil || in_len_rel <= 0) {
        *out_err = SII_E_GENERIC;
        return sii_nil;
    }
    s_rel = sii_memory_alloc(in_len_rel * sii_sizeof(sii_wchar));
    if (!s_rel) {
        *out_err = SII_E_NOMEM;
        return sii_nil;
    }
    s = s_rel;
    len = in_len_rel;
    while (0 < len) {
        *s++ = *in_s_rel++;
        len--;
    }
    uri = FURIString_MakeAbsSS(in_uri_base, s_rel, in_len_rel, in_charset, out_err);
    sii_memory_free(s_rel);
    
    return uri;
}

FURIString *
FURIString_MakeFUS(FURIString *in_s)
{
    in_s->fRefCount++;
    return in_s;
}

FURIString *
FURIString_MakeFUSForFormSubmission(FURIString *self, sii_char *in_s, sii_int in_len)
{
    sii_int len, scheme_len, authority_len, userinfo_len, host_len, port_len, path_len, query_len, fragment_len, cur_len, i;
    sii_wchar *buf;
    FURIString *uri;
    FURIStringGlobal *us_g;

    scheme_len = FURIString_SchemeStringLength(self);
    authority_len = FURIString_AuthorityStringLength(self);
    userinfo_len = FURIString_UserinfoStringLength(self);
    host_len = FURIString_HostStringLength(self);
    port_len = FURIString_PortStringLength(self);
    path_len = FURIString_PathStringLength(self);
    query_len = FURIString_QueryStringLength(self);
    fragment_len = FURIString_FragmentStringLength(self);

    SII_ASSERT(in_len != FURIString_COMPONENT_UNDEFINED);
    SII_ASSERT(in_len == 0 || in_s != sii_nil);

    /* Output uri includes '?' even if in_len == 0. */
    if (query_len == FURIString_COMPONENT_UNDEFINED) {
        len = FURIString_Length(self) + 1 + in_len; /* Add 1 for '?'. */
    } else {
        len = FURIString_Length(self) - query_len + in_len;
    }

    us_g = sii_global_variable_get(SII_PACKAGE_GLOBAL_URI);

    uri = FBag_NewItem(&us_g->fURIStringBag, SII_OFFSETOF(FURIString, fBuffer) + sii_sizeof(sii_wchar) * len);
    if (uri == sii_nil) {
        return sii_nil;
    }
    uri->fSchemeInfo = self->fSchemeInfo;
    uri->fLength = len;

    cur_len = 0;
    buf = uri->fBuffer;

    /* scheme */
    SII_UC_SPLIT_SS_SET(uri->fComponentSS[FURIString_COMPONENT_TYPE_SCHEME], buf, scheme_len);
    sii_memcpy(buf, FURIString_PeekSchemeStringBuffer(self), sii_sizeof(sii_wchar) * scheme_len); cur_len += scheme_len;
    SII_ASSERT(scheme_len != FURIString_COMPONENT_UNDEFINED && scheme_len != 0);
    *(buf + cur_len) = SII_C(':'); cur_len++;

    /* authority */
    if (authority_len != FURIString_COMPONENT_UNDEFINED) {
        *(buf + cur_len) = SII_C('/'); cur_len++;
        *(buf + cur_len) = SII_C('/'); cur_len++;
        SII_UC_SPLIT_SS_SET(uri->fComponentSS[FURIString_COMPONENT_TYPE_AUTHORITY], buf + cur_len, authority_len);
        if (authority_len != 0) {
            sii_memcpy(buf + cur_len, FURIString_PeekAuthorityStringBuffer(self), sii_sizeof(sii_wchar) * authority_len); cur_len += authority_len;
        } else {
            /* do nothing. */
        }
    } else {
        SII_UC_SPLIT_SS_SET(uri->fComponentSS[FURIString_COMPONENT_TYPE_AUTHORITY], sii_nil, authority_len);
    }

    /* path */
    SII_UC_SPLIT_SS_SET(uri->fComponentSS[FURIString_COMPONENT_TYPE_PATH], buf + cur_len, path_len);
    if (path_len != FURIString_COMPONENT_UNDEFINED && path_len != 0) {
        sii_memcpy(buf + cur_len, FURIString_PeekPathStringBuffer(self), sii_sizeof(sii_wchar) * path_len); cur_len += path_len;
    }

    /* query */
    *(buf + cur_len) = SII_C('?'); cur_len++;
    /* @todo [TBD] buf(FURIString::fBuffer) should be sii_char string. */
    SII_UC_SPLIT_SS_SET(uri->fComponentSS[FURIString_COMPONENT_TYPE_QUERY], buf + cur_len, in_len);
    for (i = 0; i < in_len; i++) {
        *(buf + cur_len) = sii_reint_cast(sii_wchar, *in_s++); cur_len++;
    }

    /* fragment */
    if (fragment_len != FURIString_COMPONENT_UNDEFINED) {
        *(buf + cur_len) = SII_C('#'); cur_len++;
        SII_UC_SPLIT_SS_SET(uri->fComponentSS[FURIString_COMPONENT_TYPE_FRAGMENT], buf + cur_len, fragment_len);
        if (fragment_len != 0) {
            sii_memcpy(buf + cur_len, FURIString_PeekFragmentStringBuffer(self), sii_sizeof(sii_wchar) * fragment_len); cur_len += fragment_len;
        } else {
            /* do nothing. */
        }
    } else {
        SII_UC_SPLIT_SS_SET(uri->fComponentSS[FURIString_COMPONENT_TYPE_FRAGMENT], sii_nil, fragment_len);
    }
    SII_ASSERT(len == cur_len);

    /* userinfo */
    cur_len = scheme_len + 1; /* Add 1 for ':'. */
    if (authority_len != FURIString_COMPONENT_UNDEFINED) {
        cur_len += 2; /* Add 2 for "//". */
    }
    SII_UC_SPLIT_SS_SET(uri->fComponentSS[FURIString_COMPONENT_TYPE_USERINFO], buf + cur_len, userinfo_len);

    /* host */
    if (userinfo_len != FURIString_COMPONENT_UNDEFINED) {
        cur_len += userinfo_len + 1;
    }
    SII_UC_SPLIT_SS_SET(uri->fComponentSS[FURIString_COMPONENT_TYPE_HOST], buf + cur_len, host_len);

    /* port */
    if (host_len != FURIString_COMPONENT_UNDEFINED) {
        cur_len += host_len;
    }
    if (port_len != FURIString_COMPONENT_UNDEFINED) {
        cur_len++; /* Add 1 for ':'. */
    }
    SII_UC_SPLIT_SS_SET(uri->fComponentSS[FURIString_COMPONENT_TYPE_PORT], buf + cur_len, port_len);

    uri->fRefCount = 1;

    return uri;
}

void
FURIString_Delete(FURIString *self)
{
    FURIStringGlobal *us_g;

    us_g = sii_global_variable_get(SII_PACKAGE_GLOBAL_URI);

    SII_ASSERT(0 < self->fRefCount);
    if (self->fRefCount == 1) {
        FBag_DeleteItem(&us_g->fURIStringBag, self);
    } else {
        self->fRefCount--;
    }
}

#ifdef SII_CONFIG_DEBUG

sii_int
FURIString_GetSchemeId(FURIString *self)
{
    return FURIString_GetSchemeId_(self);
}

sii_int
FURIString_Length(FURIString *self)
{
    return FURIString_Length_(self);
}

sii_wchar *
FURIString_PeekBuffer(FURIString *self)
{
    return FURIString_PeekBuffer_(self);
}

sii_bool
FURIString_Equal(FURIString *self, FURIString *in_other)
{
    return FURIString_Equal_(self, in_other);
}

#endif

sii_bool FURIString_EqualComponent(FURIString *self, FURIString *in_other, sii_int in_flag)
{
    sii_int offset1, offset2;

    SII_ASSERT_MSG(in_flag & FURIString_EQUAL_TYPE_NOFRAGMENT, "FURIString_EqualComponent is not yet implemented.");

    offset1 = FURIString_PeekQueryStringBuffer(self) + FURIString_QueryStringLength(self) - FURIString_PeekBuffer(self);
    offset2 = FURIString_PeekQueryStringBuffer(in_other) + FURIString_QueryStringLength(in_other) - FURIString_PeekBuffer(in_other);
    return sii_uc_ss_streq_ss(FURIString_PeekBuffer(self), offset1, FURIString_PeekBuffer(in_other), offset2);
}

sii_char *
FURIString_MakeCSA(FURIString *self)
{
    sii_char *base_s, *s;
    sii_int i;
    
    base_s = s = sii_memory_alloc(sii_sizeof(sii_char) * self->fLength + 1);
    if (!base_s)
        return sii_nil;
    for (i = 0; i < self->fLength; i++) {
        *s++ = sii_reint_cast(sii_char, self->fBuffer[i]);
    }
    *s = '\0';
    return base_s;
}

sii_int
FURIString_MakeSourceString(FURIString *in_uri, sii_wchar **out_s, sii_int *out_len)
{
    sii_bool ok;
    sii_int c0, c1, c2, u1, u2, len, len_pctdecoded, len_decoded, err;
    sii_char *buf_pctdecoded, *t;
    sii_wchar *buf_decoded, *s;
    FCodec codec;

    SII_ASSERT(FURIString_IsJavascriptScheme(in_uri));

    /* Percent decode */
    len_pctdecoded = FURIString_PathStringLength(in_uri); /* One character is converted into 1 character at the maximum. */
    s = FURIString_PeekPathStringBuffer(in_uri);
    SII_ASSERT(0 < len_pctdecoded);
    buf_pctdecoded = sii_memory_alloc(sii_sizeof(sii_char) * len_pctdecoded);
    if (buf_pctdecoded == sii_nil) {
        err = SII_E_NOMEM;
        goto error_exit0;
    }
    len = len_pctdecoded;
    t = buf_pctdecoded;
    while (0 < len--) {
        c0 = *s++;
        if (c0 == '%' && 2 <= len) {
            c1 = *s;
            c2 = *(s + 1);
            if (c1 < 128 && (u1 = sii_uc_ctoi(c1)) < 16 && c2 < 128 && (u2 = sii_uc_ctoi(c2)) < 16) { /* @todo[TBD] Declare FURIString::fBuffer to be sii_char string. */
                *t++ = sii_reint_cast(sii_char, (u1 << 4) | u2);
                len -= 2;
                s += 2;
                continue;
            }
        }
        *t++ = sii_reint_cast(sii_char, c0);
    }
    len_pctdecoded = t - buf_pctdecoded;

    /* Decode */
    ok = FCodec_Initialize(&codec, FCodec_CHARSET_UTF8);
    if (!ok) {
        err = SII_E_GENERIC;
        goto error_exit1;
    }
    len_decoded = len_pctdecoded / FCodec_MinBytesPerChar(&codec);
    buf_decoded = sii_memory_alloc(sii_sizeof(sii_wchar) * len_decoded);
    if (buf_decoded == sii_nil) {
        err = SII_E_NOMEM;
        goto error_exit2;
    }
    err = FCodec_Decode(&codec, buf_pctdecoded, len_pctdecoded, buf_decoded, len_decoded, sii_nil, sii_nil);
    if (FCodec_ERROR(err))
        goto error_exit3;

    FCodec_Finalize(&codec);
    sii_memory_free(buf_pctdecoded);
    *out_s = buf_decoded;
    *out_len = err;
    return SII_E_OK;

error_exit3:
    sii_memory_free(buf_decoded);
error_exit2:
    FCodec_Finalize(&codec);
error_exit1:
    sii_memory_free(buf_pctdecoded);
error_exit0:
    return err;
}

sii_int
FURIString_GetPort(FURIString *self)
{
    sii_wchar *s;
    sii_int len;

    len = self->fComponentSS[FURIString_COMPONENT_TYPE_PORT].chars;
    /* "len == 0" means that PORT component is empty(i.e. only ':' is defined)(ex."scheme:host:/path"). */
    /* Empty PORT component must have been deleted during normalize process in FURIString_New()(ex."scheme:host:/path" is normalized to "scheme:host/path"), resulting "len != 0". */
    SII_ASSERT(len != 0);
    if (len == FURIString_COMPONENT_UNDEFINED) {
        return self->fSchemeInfo->fDefaultPort;
    }
    s = self->fComponentSS[FURIString_COMPONENT_TYPE_PORT].s;
    SII_ASSERT(0 < len);
    return sii_uri_get_port(s, len);
}

/* Component reference */

/* scheme without suffix ':' */
#ifdef SII_CONFIG_DEBUG

sii_wchar *
FURIString_PeekSchemeStringBuffer(FURIString *self)
{
    return FURIString_PeekSchemeStringBuffer_(self);
}

sii_int
FURIString_SchemeStringLength(FURIString *self)
{
    SII_ASSERT(self->fComponentSS[FURIString_COMPONENT_TYPE_SCHEME].chars != FURIString_COMPONENT_UNDEFINED && self->fComponentSS[FURIString_COMPONENT_TYPE_SCHEME].chars != 0);
    return FURIString_SchemeStringLength_(self);
}

/* authority without prefix "//" */

sii_wchar *
FURIString_PeekAuthorityStringBuffer(FURIString *self)
{
    return FURIString_PeekAuthorityStringBuffer_(self);
}

sii_int
FURIString_AuthorityStringLength(FURIString *self)
{
    return FURIString_AuthorityStringLength_(self);
}

/* userinfo without suffix '@' */

sii_wchar *
FURIString_PeekUserinfoStringBuffer(FURIString *self)
{
    return FURIString_PeekUserinfoStringBuffer_(self);
}

sii_int
FURIString_UserinfoStringLength(FURIString *self)
{
    return FURIString_UserinfoStringLength_(self);
}

/* host */

sii_wchar *
FURIString_PeekHostStringBuffer(FURIString *self)
{
    return FURIString_PeekHostStringBuffer_(self);
}

sii_int
FURIString_HostStringLength(FURIString *self)
{
    return FURIString_HostStringLength_(self);
}

/* port without prefix ':' */

sii_wchar *
FURIString_PeekPortStringBuffer(FURIString *self)
{
    return FURIString_PeekPortStringBuffer_(self);
}

sii_int
FURIString_PortStringLength(FURIString *self)
{
    return FURIString_PortStringLength_(self);
}

/* path */

sii_wchar *
FURIString_PeekPathStringBuffer(FURIString *self)
{
    return FURIString_PeekPathStringBuffer_(self);
}

sii_int
FURIString_PathStringLength(FURIString *self)
{
    return FURIString_PathStringLength_(self);
}

/* query without prefix '?' */

sii_wchar *
FURIString_PeekQueryStringBuffer(FURIString *self)
{
    return FURIString_PeekQueryStringBuffer_(self);
}

sii_int
FURIString_QueryStringLength(FURIString *self)
{
    return FURIString_QueryStringLength_(self);
}

/* fragment without prefix '#' */

sii_wchar *
FURIString_PeekFragmentStringBuffer(FURIString *self)
{
    return FURIString_PeekFragmentStringBuffer_(self);
}

sii_int
FURIString_FragmentStringLength(FURIString *self)
{
    return FURIString_FragmentStringLength_(self);
}

#endif

/* package initializer/finalizer */
sii_bool
sii_package_uri_initialize(void)
{
    FURIStringGlobal *uris_g;

    uris_g = sii_memory_alloc(sii_sizeof(FURIStringGlobal));
    if (!uris_g) {
        goto error_exit0;
    }
    if (!FVarBag_Initialize(&uris_g->fVarBag)) {
        goto error_exit1;
    }
    if (!FList_Initialize(&uris_g->fSchemeInfoList, &uris_g->fVarBag)) {
        goto error_exit2;
    }
    if (!FURIStringGlobal_AddSchemeInfo(uris_g, sii_const_cast(FURIStringSchemeInfo *, &cFURIStringHTTPSchemeInfo))) {
        goto error_exit3;
    }
    if (!FURIStringGlobal_AddSchemeInfo(uris_g, sii_const_cast(FURIStringSchemeInfo *, &cFURIStringHTTPSSchemeInfo))) {
        goto error_exit3;
    }
    if (!FURIStringGlobal_AddSchemeInfo(uris_g, sii_const_cast(FURIStringSchemeInfo *, &cFURIStringFILESchemeInfo))) {
        goto error_exit3;
    }
    if (!FURIStringGlobal_AddSchemeInfo(uris_g, sii_const_cast(FURIStringSchemeInfo *, &cFURIStringDATASchemeInfo))) {
        goto error_exit3;
    }
    if (!FURIStringGlobal_AddSchemeInfo(uris_g, sii_const_cast(FURIStringSchemeInfo *, &cFURIStringABOUTSchemeInfo))) {
        goto error_exit3;
    }
    if (!FURIStringGlobal_AddSchemeInfo(uris_g, sii_const_cast(FURIStringSchemeInfo *, &cFURIStringJAVASCRIPTSchemeInfo))) {
        goto error_exit3;
    }
    /* Add some defalut schemes here */
    /* Note that cFURIStringUnknownSchemeInfo must be tail of the list. */
    if (!FURIStringGlobal_AddSchemeInfo(uris_g, sii_const_cast(FURIStringSchemeInfo *, &cFURIStringUnknownSchemeInfo))) {
        goto error_exit3;
    }
    if (!FBag_Initialize(&uris_g->fURIStringBag, &uris_g->fVarBag)) {
        goto error_exit3;
    }

    sii_global_variable_set(SII_PACKAGE_GLOBAL_URI, uris_g);

    return sii_true;
    
 error_exit3:
    FList_MakeEmpty(&uris_g->fSchemeInfoList);
    FList_Finalize(&uris_g->fSchemeInfoList);
 error_exit2:
    FVarBag_Finalize(&uris_g->fVarBag);
 error_exit1:
    sii_memory_free(uris_g);
 error_exit0:
    return sii_false;
}

void
sii_package_uri_finalize(void)
{
    FURIStringGlobal *uris_g;

    uris_g = sii_global_variable_get(SII_PACKAGE_GLOBAL_URI);
    FBag_Finalize(&uris_g->fURIStringBag);
    FList_MakeEmpty(&uris_g->fSchemeInfoList);
    FList_Finalize(&uris_g->fSchemeInfoList);
    FVarBag_Finalize(&uris_g->fVarBag);
    sii_memory_free(uris_g);
}
/* newline added for ST20 toolchain compatibility */

