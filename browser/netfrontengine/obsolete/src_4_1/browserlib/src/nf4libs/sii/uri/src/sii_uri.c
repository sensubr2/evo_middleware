/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/uri.h>
#ifndef SII_CLIB_H
#include <sii/clib.h>
#endif
#ifndef SII_UNICODE_H
#include <sii/unicode.h>
#endif
#ifndef SII_ENCODE_H
#include <sii/encode.h>
#endif
#ifndef SII_GLOBAL_H
#include <sii/global.h>
#endif
#ifndef SII_GLOBAL_ENV_H
#include <sii/global_env.h>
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
#define URI_ISESCAPED               0x0200

/* uri_isxxx*/
SII_PRIVATE SII_ROM sii_half URI_IsCtypeASCIITable[128] = {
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
    /* 0x21 ('!')  */ URI_ISRFC3986_RESERVED | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x22 ('"')  */ URI_ISESCAPED,
    /* 0x23 ('#')  */ URI_ISRFC3986_RESERVED,
    /* 0x24 ('$')  */ URI_ISRFC3986_RESERVED | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x25 ('%')  */ URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x26 ('&')  */ URI_ISRFC3986_RESERVED | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x27 (''')  */ URI_ISRFC3986_RESERVED | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x28 ('(')  */ URI_ISRFC3986_RESERVED | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x29 (')')  */ URI_ISRFC3986_RESERVED | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x2A ('*')  */ URI_ISRFC3986_RESERVED | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x2B ('+')  */ URI_ISRFC3986_RESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x2C (',')  */ URI_ISRFC3986_RESERVED | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x2D ('-')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x2E ('.')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x2F ('/')  */ URI_ISRFC3986_RESERVED | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x30 ('0')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PORT | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x31 ('1')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PORT | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x32 ('2')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PORT | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x33 ('3')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PORT | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x34 ('4')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PORT | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x35 ('5')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PORT | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x36 ('6')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PORT | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x37 ('7')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PORT | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x38 ('8')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PORT | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x39 ('9')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PORT | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x3A (':')  */ URI_ISRFC3986_RESERVED | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x3B (';')  */ URI_ISRFC3986_RESERVED | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x3C ('<')  */ URI_ISESCAPED,
    /* 0x3D ('=')  */ URI_ISRFC3986_RESERVED | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x3E ('>')  */ URI_ISESCAPED,
    /* 0x3F ('?')  */ URI_ISRFC3986_RESERVED | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x40 ('@')  */ URI_ISRFC3986_RESERVED | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x41 ('A')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x42 ('B')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x43 ('C')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x44 ('D')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x45 ('E')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x46 ('F')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x47 ('G')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x48 ('H')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x49 ('I')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x4A ('J')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x4B ('K')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x4C ('L')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x4D ('M')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x4E ('N')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x4F ('O')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x50 ('P')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x51 ('Q')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x52 ('R')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x53 ('S')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x54 ('T')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x55 ('U')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x56 ('V')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x57 ('W')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x58 ('X')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x59 ('Y')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x5A ('Z')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x5B ('[')  */ URI_ISRFC3986_RESERVED | URI_ISRFC3986_HOST,
    /* 0x5C ('\')  */ URI_ISESCAPED,
    /* 0x5D (']')  */ URI_ISRFC3986_RESERVED | URI_ISRFC3986_HOST,
    /* 0x5E ('^')  */ URI_ISESCAPED,
    /* 0x5F ('_')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x60 ('`')  */ URI_ISESCAPED,
    /* 0x61 ('a')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x62 ('b')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x63 ('c')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x64 ('d')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x65 ('e')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x66 ('f')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x67 ('g')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x68 ('h')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x69 ('i')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x6A ('j')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x6B ('k')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x6C ('l')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x6D ('m')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x6E ('n')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x6F ('o')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x70 ('p')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x71 ('q')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x72 ('r')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x73 ('s')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x74 ('t')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x75 ('u')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x76 ('v')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x77 ('w')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x78 ('x')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x79 ('y')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x7A ('z')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_SCHEME | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x7B ('{')  */ URI_ISESCAPED,
    /* 0x7C ('|')  */ 0,
    /* 0x7D ('}')  */ URI_ISESCAPED,
    /* 0x7E ('~')  */ URI_ISRFC3986_UNRESERVED | URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT,
    /* 0x7F (DEL)  */ 0
};

static sii_bool
sii_uri_ac_isctype(sii_int in_c, sii_int in_ctype)
{
    SII_ASSERT(0 <= in_c && in_c < 128);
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

#define sii_uri_getctype(c) (!((c) & ~0x7f) ? URI_IsCtypeASCIITable[(c)] : URI_ISRFC3986_USERINFO | URI_ISRFC3986_HOST | URI_ISRFC3986_PATH | URI_ISRFC3986_QUERY | URI_ISRFC3986_FRAGMENT)

/* uri component length/offset without delimiters. */
#define URI_LEN_SCHEME(offlen) ((offlen)[FURIString_COMPONENT_TYPE_SCHEME].len - 1) /* If scheme is not defined, URI_LEN_SCHEME() returns minus number. If empty, 0. */
#define URI_LEN_AUTHORITY(offlen) ((offlen)[FURIString_COMPONENT_TYPE_AUTHORITY].len - 2)
#define URI_LEN_USERINFO(offlen) ((offlen)[FURIString_COMPONENT_TYPE_USERINFO].len - 1)
#define URI_LEN_HOST(offlen) ((offlen)[FURIString_COMPONENT_TYPE_HOST].len)
#define URI_LEN_PORT(offlen) ((offlen)[FURIString_COMPONENT_TYPE_PORT].len - 1)
#define URI_LEN_PATH(offlen) ((offlen)[FURIString_COMPONENT_TYPE_PATH].len)
#define URI_LEN_QUERY(offlen) ((offlen)[FURIString_COMPONENT_TYPE_QUERY].len - 1)
#define URI_LEN_FRAGMENT(offlen) ((offlen)[FURIString_COMPONENT_TYPE_FRAGMENT].len - 1)

#define URI_OFF_SCHEME(offlen) 0
#define URI_OFF_AUTHORITY(offlen) ((offlen)[FURIString_COMPONENT_TYPE_AUTHORITY].len == 0 \
                                        ? (offlen)[FURIString_COMPONENT_TYPE_AUTHORITY].off \
                                        : (offlen)[FURIString_COMPONENT_TYPE_AUTHORITY].off + 2)
#define URI_OFF_USERINFO(offlen) URI_OFF_AUTHORITY(offlen)
#define URI_OFF_HOST(offlen) ((offlen)[FURIString_COMPONENT_TYPE_HOST].off)
#define URI_OFF_PORT(offlen) ((offlen)[FURIString_COMPONENT_TYPE_PORT].len == 0 \
                                   ? (offlen)[FURIString_COMPONENT_TYPE_PORT].off \
                                   : (offlen)[FURIString_COMPONENT_TYPE_PORT].off + 1)
#define URI_OFF_PATH(offlen) ((offlen)[FURIString_COMPONENT_TYPE_PATH].off)
#define URI_OFF_QUERY(offlen) ((offlen)[FURIString_COMPONENT_TYPE_QUERY].len == 0 \
                                    ? (offlen)[FURIString_COMPONENT_TYPE_QUERY].off \
                                    : (offlen)[FURIString_COMPONENT_TYPE_QUERY].off + 1)
#define URI_OFF_FRAGMENT(offlen) ((offlen)[FURIString_COMPONENT_TYPE_FRAGMENT].len == 0 \
                                       ? (offlen)[FURIString_COMPONENT_TYPE_FRAGMENT].off \
                                       : (offlen)[FURIString_COMPONENT_TYPE_FRAGMENT].off + 1)

/* Ugh! : would be wrong. */
#define URI_MAX_BYTES_PER_CHAR_PUNYCODE 1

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
static void
sii_uri_remove_dot_segments(sii_wchar *in_s, sii_int in_len, sii_wchar *out_t, sii_int *out_len)
{
    sii_wchar *t;
    sii_int index;

    t = out_t;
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
            while (out_t != t) {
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
    *out_len = t - out_t;
    return;
}

/* returns -1 when input PORT string is invalid. */
/* Input substring does not begin with ':'. */
/* sii_uri_isvalid_port() must be called beforehand. */
static int
sii_uri_get_port(sii_wchar *in_s, sii_int in_len)
{
    sii_int c, n, port_num;

    SII_ASSERT(0 <= in_len);
    port_num = 0;
    if (in_len == 0)
        return -1;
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

/* RFC3986 6.2.2.2.  Percent-Encoding Normalization */
/* RFC3986 6.2.2.1.  Case Normalization */
static void
sii_uri_percentdecode_and_toupper_and_tolower(sii_wchar *in_s, sii_int in_len, sii_int in_uri_ctype, sii_bool in_tolower, sii_wchar *out_t, sii_int *out_len)
{
    sii_int c0, c1, c2, n0, n1, n2;
    sii_wchar *t;

    t = out_t;
    while (0 < in_len) {
        c0 = *in_s;
        if (c0 == '%') {
            if (in_len >= 3) {
                c1 = *(in_s + 1);
                c2 = *(in_s + 2);
                if (c1 < 128 && (n1 = sii_uc_ctoi(c1)) < 16 && c2 < 128 && (n2 = sii_uc_ctoi(c2)) < 16) {
                    n0 = (n1 << 4) + n2;
                    if (sii_uri_ac_isctype(n0, in_uri_ctype)) {
                        if (in_tolower) {
                            *t++ = sii_uc_tolower_latin1(n0);
                        } else {
                            *t++ = n0;
                        }
                        in_s += 3;
                        in_len -= 3;
                        continue;
                    }
                    *t++ = '%';
                    *t++ = sii_uc_toupper_latin1(c1);
                    *t++ = sii_uc_toupper_latin1(c2);
                    in_s += 3;
                    in_len -= 3;
                    continue;
                }
            }
        }
        *t++ = *in_s++;
        in_len--;
    }
    *out_len = t - out_t;
    return;
}

static void
sii_uri_percentencode(sii_char *in_s, sii_int in_len, sii_int in_uri_ctype, sii_wchar *out_t, sii_int *out_len)
{
    sii_int c;
    sii_wchar *t;

    t = out_t;
    while (0 < in_len) {
        c = *in_s++;
        in_len--;
        if (128 <= c || !sii_uri_ac_isctype(c, in_uri_ctype)) {
            *t++ = '%';
            *t++ = sii_uc_itoc_upper(c >> 4);
            *t++ = sii_uc_itoc_upper(c & 0x0f);
        } else {
            *t++ = c;
        }
    }
    *out_len = t - out_t;
}

/* percent-decode, toupper, charset-conv, percent-encode */
static sii_int
sii_uri_normalize_xxx(sii_wchar *in_s, sii_int in_len, sii_int in_charset, sii_int in_uri_ctype, sii_wchar *out_t, sii_int *out_len)
{
    sii_int len_buf1, len_buf2, len_written, out_status;
    sii_wchar *buf, *buf1;
    sii_char *buf2;
    sii_bool ok;
    FCodec codec;

    ok = FCodec_Initialize(&codec, in_charset);
    if (!ok) {
        out_status = SII_E_GENERIC;
        goto error_exit0;
    }
    /* buf1 is a work buffer for percent-decode and toupper. These processes do not increase the length of the input string. */
    len_buf1 = in_len;
    len_buf2 = len_buf1 * FCodec_MaxBytesPerChar(&codec);
    buf = sii_memory_alloc(sii_sizeof(sii_wchar) * len_buf1 + len_buf2);
    if (!buf) {
        out_status = SII_E_NOMEM;
        goto error_exit1;
    }
    buf1 = buf;
    buf2 = sii_reint_cast(sii_char *, buf1 + len_buf1);

    sii_uri_percentdecode_and_toupper_and_tolower(in_s, in_len, in_uri_ctype, sii_false, buf1, &len_written);
    len_buf2 = FCodec_Encode(&codec, buf1, len_written, buf2, -1, sii_nil, sii_nil);
    if (len_buf2 < 0) {
        out_status = SII_E_GENERIC;
        goto error_exit2;
    }
    sii_uri_percentencode(buf2, len_buf2, in_uri_ctype, out_t, &len_written);
    FCodec_Finalize(&codec);
    sii_memory_free(buf);
    *out_len = len_written;
    return SII_E_OK;
error_exit2:
    sii_memory_free(buf);
error_exit1:
    FCodec_Finalize(&codec);
error_exit0:
    *out_len = 0;
    return out_status;
}

#define sii_uri_normalize_query(s, len_s, charset, t, len_t) sii_uri_normalize_xxx((s), (len_s), (charset), URI_ISRFC3986_QUERY, (t), (len_t))
#define sii_uri_normalize_userinfo(s, len_s, t, len_t) sii_uri_normalize_xxx((s), (len_s), FCodec_CHARSET_UTF8, URI_ISRFC3986_USERINFO, (t), (len_t))
#define sii_uri_normalize_fragment(s, len_s, t, len_t) sii_uri_normalize_xxx((s), (len_s), FCodec_CHARSET_UTF8, URI_ISRFC3986_FRAGMENT, (t), (len_t))

/* percent-decode, toupper, tolower, charset-conv, percent-encode or punycode */
/* assume that remove-default-host process has done by caller function. */
static sii_int
sii_uri_normalize_host(sii_wchar *in_s, sii_int in_len, sii_wchar *out_t, sii_int *out_len)
{
    sii_int len_buf1, len_buf2, len_written, out_status;
    sii_wchar *buf, *buf1;
    sii_char *buf2;
    sii_bool ok;
    FCodec codec;

    /* Ugh! : Should use IDN. */
    ok = FCodec_Initialize(&codec, FCodec_CHARSET_UTF8);
    if (!ok) {
        out_status = SII_E_GENERIC;
        goto error_exit0;
    }
    /* buf1 is a work buffer for percent-decode and toupper and tolower. These processes do not increase the length of the input string. */
    len_buf1 = in_len;
    len_buf2 = len_buf1 * FCodec_MaxBytesPerChar(&codec);
    buf = sii_memory_alloc(sii_sizeof(sii_wchar) * len_buf1 + len_buf2);
    if (!buf) {
        out_status = SII_E_NOMEM;
        goto error_exit1;
    }
    buf1 = buf;
    buf2 = sii_reint_cast(sii_char *, buf1 + len_buf1);

    sii_uri_percentdecode_and_toupper_and_tolower(in_s, in_len, URI_ISRFC3986_HOST, sii_true, buf1, &len_written);
    len_written = FCodec_Encode(&codec, buf1, len_written, buf2, -1, sii_nil, sii_nil);
    SII_ASSERT(len_written <= len_buf2);
    if (len_written < 0) {
        out_status = SII_E_GENERIC;
        goto error_exit2;
    }
    sii_uri_percentencode(buf2, len_written, URI_ISRFC3986_HOST, out_t, &len_written);
    FCodec_Finalize(&codec);
    sii_memory_free(buf);
    *out_len = len_written;
    return SII_E_OK;
error_exit2:
    sii_memory_free(buf);
error_exit1:
    FCodec_Finalize(&codec);
error_exit0:
    *out_len = 0;
    return out_status;
}

/* percent-decode, toupper, remove-dot-segments, charset-conv, percent-encode */
static sii_int
sii_uri_normalize_path(FURIStringSchemeInfo *in_info, sii_wchar *in_s, sii_int in_len, sii_int in_charset, sii_wchar *out_t, sii_int *out_len)
{
    sii_int len_buf1, len_buf2, len_buf3, len_written, out_status;
    sii_wchar *buf, *buf1, *buf2;
    sii_char *buf3;
    sii_bool ok;
    FCodec codec;

    if (in_len == 0 && in_info->fDefaultFlag & FURIStringSchemeInfo_COMPLETE_EMPTY_PATH) {
        *out_t = '/';
        *out_len = 1;
        return SII_E_OK;
    } else {
        ok = FCodec_Initialize(&codec, in_charset);
        if (!ok) {
            out_status = SII_E_GENERIC;
            goto error_exit0;
        }
        /* buf1 is a work buffer for percent-decode and toupper. These processes do not increase the length of the input string. */
        len_buf1 = in_len;
        /* buf2 is a work buffer for remove-dot-segments. These processes do not increase the length of the input string. */
        len_buf2 = len_buf1;
        len_buf3 = len_buf2 * FCodec_MaxBytesPerChar(&codec);
        buf = sii_memory_alloc(sii_sizeof(sii_wchar) * len_buf1 + sii_sizeof(sii_wchar) * len_buf2 + len_buf3);
        if (!buf) {
            out_status = SII_E_NOMEM;
            goto error_exit1;
        }
        buf1 = buf;
        buf2 = buf1 + len_buf1;
        buf3 = sii_reint_cast(sii_char *, buf2 + len_buf2);
        sii_uri_percentdecode_and_toupper_and_tolower(in_s, in_len, URI_ISRFC3986_PATH, sii_false, buf1, &len_written);
        sii_uri_remove_dot_segments(buf1, len_written, buf2, &len_written);
        len_written = FCodec_Encode(&codec, buf2, len_written, buf3, -1, sii_nil, sii_nil);
        SII_ASSERT(len_written <= len_buf3);
        if (len_written < 0) {
            out_status = SII_E_GENERIC;
            goto error_exit2;
        }
        sii_uri_percentencode(buf3, len_written, URI_ISRFC3986_PATH, out_t, &len_written);
        FCodec_Finalize(&codec);
        sii_memory_free(buf);
        *out_len = len_written;
        return SII_E_OK;
error_exit2:
        sii_memory_free(buf);
error_exit1:
        FCodec_Finalize(&codec);
error_exit0:
        *out_len = 0;
        return out_status;
    }
}

sii_int
FURIStringGENERIC__MakeNormalized(FURIStringSchemeInfo *in_info, sii_wchar *in_s, sii_offlen in_offlen[], sii_int in_charset, sii_wchar *out_t, sii_offlen out_offlen[], sii_int *out_len)
{
    sii_int i, len, authority_len, userinfo_len, host_len, port_len, path_len, query_len, fragment_len, port_num, len_written, c, out_status;
    sii_wchar *s, *t, *authority_s, *userinfo_s, *host_s, *port_s, *path_s, *query_s, *fragment_s;
    sii_bool valid_port;

    s = in_s;
    t = out_t;
    *out_len = 0;
    valid_port = sii_true;
    for (i = 0; i < FURIString_COMPONENT_TYPE_Enums; i++) {
        out_offlen[i].off = 0;
        out_offlen[i].len = 0;
    }
    /* scheme normalization : case normalization */
    out_offlen[FURIString_COMPONENT_TYPE_SCHEME].off = 0;
    len = URI_LEN_SCHEME(in_offlen);
    SII_ASSERT(len >= 1);
    while (len > 0) {
        c = *s;
        SII_ASSERT(c <= 0xff);
        *t = sii_uc_tolower_latin1(c);
        s++;
        len--;
        t++;
    }
    *t++ = ':';
    out_offlen[FURIString_COMPONENT_TYPE_SCHEME].len = t - (out_t + out_offlen[FURIString_COMPONENT_TYPE_SCHEME].off);
    /* authority normalization : userinfo, host and port normalization */
    out_offlen[FURIString_COMPONENT_TYPE_AUTHORITY].off = t - out_t;
    SII_ASSERT(in_offlen[FURIString_COMPONENT_TYPE_AUTHORITY].len == 0 || 2 <= in_offlen[FURIString_COMPONENT_TYPE_AUTHORITY].len);
    authority_s = in_s + URI_OFF_AUTHORITY(in_offlen);
    authority_len = URI_LEN_AUTHORITY(in_offlen);
    if (0 <= authority_len) {
        *t++ = '/';
        *t++ = '/';
        /* userinfo normalization */
        out_offlen[FURIString_COMPONENT_TYPE_USERINFO].off = t - out_t;
        userinfo_s = in_s + URI_OFF_USERINFO(in_offlen);
        userinfo_len = URI_LEN_USERINFO(in_offlen);
        if (0 <= userinfo_len) {
            out_status = sii_uri_normalize_userinfo(userinfo_s, userinfo_len, t, &len_written);
            if (out_status != SII_E_OK) {
                return out_status;
            }
            t += len_written;
            *t++ = '@';
        }
        out_offlen[FURIString_COMPONENT_TYPE_USERINFO].len = t - (out_t + out_offlen[FURIString_COMPONENT_TYPE_USERINFO].off);
        /* host normalization */
        out_offlen[FURIString_COMPONENT_TYPE_HOST].off = t - out_t;
        host_s = in_s + URI_OFF_HOST(in_offlen);
        host_len = URI_LEN_HOST(in_offlen);
        port_len = URI_LEN_PORT(in_offlen);
        if (0 < host_len) {
            if (!sii_uc_ss_istreq_ss(in_info->fDefaultHost, in_info->fDefaultHostLength, host_s, host_len)) {
                out_status = sii_uri_normalize_host(host_s, host_len, t, &len_written);
                if (out_status != SII_E_OK) {
                    return out_status;
                }
                t += len_written;
            } else {
                /* RFC3986 6.2.3. either the userinfo or port subcomponents are non-empty, then the host should be given explicitly even if it matches the default. */
                if (0 < userinfo_len || 0 < port_len) {
                    sii_uc_strncpy(in_info->fDefaultHost, t, in_info->fDefaultHostLength);
                    t += in_info->fDefaultHostLength;
                }
            }
        } else if (host_len == 0) {
            if (in_info->fDefaultHostLength == 0) {
                return SII_E_INVAL;
            } else if (0 < userinfo_len || 0 < port_len) {
                sii_uc_strncpy(in_info->fDefaultHost, t, in_info->fDefaultHostLength);
                t += in_info->fDefaultHostLength;
            }
        }
        out_offlen[FURIString_COMPONENT_TYPE_HOST].len = t - (out_t + out_offlen[FURIString_COMPONENT_TYPE_HOST].off);
        /* port normalization */
        out_offlen[FURIString_COMPONENT_TYPE_PORT].off = t - out_t;
        port_s = in_s + URI_OFF_PORT(in_offlen);
        if (0 < port_len && (port_num = sii_uri_get_port(port_s, port_len)) != in_info->fDefaultPort) {
            SII_ASSERT(0 <= port_num && port_num <= 65535);
            *t++ = ':';
            len = port_len;
            s = port_s;
            while (len-- > 0) {
                *t++ = *s++;
            }
        }
        out_offlen[FURIString_COMPONENT_TYPE_PORT].len = t - (out_t + out_offlen[FURIString_COMPONENT_TYPE_PORT].off);
    }
    out_offlen[FURIString_COMPONENT_TYPE_AUTHORITY].len = t - (out_t + out_offlen[FURIString_COMPONENT_TYPE_AUTHORITY].off);
    /* path normalization */
    out_offlen[FURIString_COMPONENT_TYPE_PATH].off = t - out_t;
    path_s = in_s + URI_OFF_PATH(in_offlen);
    path_len = URI_LEN_PATH(in_offlen);
    SII_ASSERT(path_len >= 0);
#ifdef SII_SII_CONFIG_FURISTRING_USE_PATH_CHARSET
    out_status = sii_uri_normalize_path(in_info, path_s, path_len, in_charset, t, &len_written);
#else
    out_status = sii_uri_normalize_path(in_info, path_s, path_len, FCodec_CHARSET_UTF8, t, &len_written);
#endif
    if (out_status != SII_E_OK) {
        return out_status;
    }
    t += len_written;
    out_offlen[FURIString_COMPONENT_TYPE_PATH].len = t - (out_t + out_offlen[FURIString_COMPONENT_TYPE_PATH].off);
    /* query normalization */
    out_offlen[FURIString_COMPONENT_TYPE_QUERY].off = t - out_t;
    query_s = in_s + URI_OFF_QUERY(in_offlen);
    query_len = URI_LEN_QUERY(in_offlen);
    if (0 <= query_len) {
        *t++ = '?';
#ifdef SII_SII_CONFIG_FURISTRING_USE_QUERY_CHARSET
        out_status = sii_uri_normalize_query(query_s, query_len, in_charset, t, &len_written);
#else
        out_status = sii_uri_normalize_query(query_s, query_len, FCodec_CHARSET_UTF8, t, &len_written);
#endif
        if (out_status != SII_E_OK) {
            return out_status;
        }
        t += len_written;
    }
    out_offlen[FURIString_COMPONENT_TYPE_QUERY].len = t - (out_t + out_offlen[FURIString_COMPONENT_TYPE_QUERY].off);
    /* fragment normalization */
    out_offlen[FURIString_COMPONENT_TYPE_FRAGMENT].off = t - out_t;
    fragment_s = in_s + URI_OFF_FRAGMENT(in_offlen);
    fragment_len = URI_LEN_FRAGMENT(in_offlen);
    if (0 <= fragment_len) {
        *t++ = '#';
        out_status = sii_uri_normalize_fragment(fragment_s, fragment_len, t, &len_written);
        if (out_status != SII_E_OK) {
            return out_status;
        }
        t += len_written;
    }
    out_offlen[FURIString_COMPONENT_TYPE_FRAGMENT].len = t - (out_t + out_offlen[FURIString_COMPONENT_TYPE_FRAGMENT].off);
    *out_len = t - out_t;
    return SII_E_OK;
}

FString *
FURIStringGENERIC__MakeReadable(FURIString *self, sii_int *out_err)
{
    sii_int len_uri, len_userinfo, len_before_userinfo, len_before_host;
    sii_wchar *buf;
    FString *fs;

    len_userinfo = self->fComponentOffLen[FURIString_COMPONENT_TYPE_USERINFO].len;

    if (len_userinfo == 0) {
        fs = FString_NewSS(FURIString_PeekBuffer(self), FURIString_Length(self));
        if (!fs) {
            *out_err = SII_E_NOMEM;
            return sii_nil;
        }
    } else {
        /* skip userinfo component. */
        len_uri = FURIString_Length(self);
        buf = sii_memory_alloc((len_uri - len_userinfo) * sii_sizeof(sii_wchar));
        if (!buf) {
            *out_err = SII_E_NOMEM;
            return sii_nil;
        }
        len_before_userinfo = self->fComponentOffLen[FURIString_COMPONENT_TYPE_USERINFO].off;
        sii_uc_strncpy(buf, FURIString_PeekBuffer(self), len_before_userinfo);
        len_before_host = self->fComponentOffLen[FURIString_COMPONENT_TYPE_HOST].off;
        sii_uc_strncpy(buf + len_before_userinfo, FURIString_PeekBuffer(self) + len_before_host, len_uri - len_before_host);
        fs = FString_NewSS(buf, len_uri - len_userinfo);
        sii_memory_free(buf);
        if (!fs) {
            *out_err = SII_E_NOMEM;
            return sii_nil;
        }
    }
    *out_err = SII_E_OK;
    return fs;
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
            *t++ = n0;
            s += 3;
        } else {
            *t++ = (sii_char)*s++;
        }
    }
    i = t - buf;
    if (inout_buf) {
        sii_memcpy(inout_buf, buf, i * sii_sizeof(sii_char));
    }
    sii_memory_free(buf);
    return i;
}
/*                */
/* Unknown scheme */
/*                */

#define FURIStringUNKNOWN__MakeNormalized FURIStringGENERIC__MakeNormalized
#define FURIStringUNKNOWN__MakeReadable FURIStringGENERIC__MakeReadable

SII_ROM SII_PRIVATE FURIStringSchemeInfo cFURIStringUnknownSchemeInfo = {
    sii_nil,        /* scheme literal */
    0,              /* scheme literal length */
    FURIStringSchemeInfo_SCHEME_ID_UNKNOWN,             /* scheme ID */
    sii_nil,        /* default literal */
    0,              /* default literal length */
    -1,             /* default port */
    0,              /* flag */
    FURIStringUNKNOWN__MakeNormalized,
    FURIStringUNKNOWN__MakeReadable
};

/*             */
/* http scheme */
/*             */

#define FURIStringHTTP__MakeNormalized FURIStringGENERIC__MakeNormalized
#define FURIStringHTTP__MakeReadable FURIStringGENERIC__MakeReadable

SII_ROM SII_PRIVATE FURIStringSchemeInfo cFURIStringHTTPSchemeInfo = {
    SII_VCNAM_SCHEME_INFO_HTTP,    /* scheme literal */
    SII_VCLEN_SCHEME_INFO_HTTP,              /* scheme literal length */
    FURIStringSchemeInfo_SCHEME_ID_HTTP, /* scheme ID */
    sii_nil,        /* default host literal */
    0,              /* default host literal length */
    80,             /* default port */
    FURIStringSchemeInfo_COMPLETE_EMPTY_PATH,              /* flag */
    FURIStringHTTP__MakeNormalized,
    FURIStringHTTP__MakeReadable
};

/*             */
/* https scheme */
/*             */

#define FURIStringHTTPS__MakeNormalized FURIStringGENERIC__MakeNormalized
#define FURIStringHTTPS__MakeReadable FURIStringGENERIC__MakeReadable

SII_ROM SII_PRIVATE FURIStringSchemeInfo cFURIStringHTTPSSchemeInfo = {
    SII_VCNAM_SCHEME_INFO_HTTPS,    /* scheme literal */
    SII_VCLEN_SCHEME_INFO_HTTPS,              /* scheme literal length */
    FURIStringSchemeInfo_SCHEME_ID_HTTPS, /* scheme ID */
    sii_nil,        /* default host literal */
    0,              /* default host literal length */
    443,             /* default port */
    FURIStringSchemeInfo_COMPLETE_EMPTY_PATH,              /* flag */
    FURIStringHTTPS__MakeNormalized,
    FURIStringHTTPS__MakeReadable
};

/*             */
/* file scheme */
/*             */
static sii_int
sii_uri_normalize_filescheme_query(sii_wchar *s, sii_int len_s, sii_int charset, sii_wchar *t, sii_int *len_t)
{
    sii_memcpy(t, s, (sizeof(sii_wchar) * len_s));
    *len_t = len_s;

    return SII_E_OK;
}

/* remove-dot-segments */
static sii_int
sii_uri_normalize_filescheme_path(FURIStringSchemeInfo *in_info, sii_wchar *in_s, sii_int in_len, sii_int in_charset, sii_wchar *out_t, sii_int *out_len)
{
    sii_int len_written, out_status;

    if (in_len == 0 && in_info->fDefaultFlag & FURIStringSchemeInfo_COMPLETE_EMPTY_PATH) {
        *out_t = '/';
        *out_len = 1;
        return SII_E_OK;
    }
    sii_uri_remove_dot_segments(in_s, in_len, out_t, &len_written);
    if (len_written < 0) {
        out_status = SII_E_GENERIC;
        goto error_exit0;
    }
    *out_len = len_written;
    return SII_E_OK;
error_exit0:
        *out_len = 0;
        return out_status;
}

sii_int
FURIStringFileSCheme__MakeNormalized(FURIStringSchemeInfo *in_info, sii_wchar *in_s, sii_offlen in_offlen[], sii_int in_charset, sii_wchar *out_t, sii_offlen out_offlen[], sii_int *out_len)
{
    sii_int i, len, authority_len, userinfo_len, host_len, port_len, path_len, query_len, fragment_len, port_num, len_written, c, out_status;
    sii_wchar *s, *t, *authority_s, *userinfo_s, *host_s, *port_s, *path_s, *query_s, *fragment_s;
    sii_bool valid_port;

    s = in_s;
    t = out_t;
    *out_len = 0;
    valid_port = sii_true;
    for (i = 0; i < FURIString_COMPONENT_TYPE_Enums; i++) {
        out_offlen[i].off = 0;
        out_offlen[i].len = 0;
    }
    /* scheme normalization : case normalization */
    out_offlen[FURIString_COMPONENT_TYPE_SCHEME].off = 0;
    len = URI_LEN_SCHEME(in_offlen);
    SII_ASSERT(len >= 1);
    while (len > 0) {
        c = *s;
        SII_ASSERT(c <= 0xff);
        *t = sii_uc_tolower_latin1(c);
        s++;
        len--;
        t++;
    }
    *t++ = ':';
    out_offlen[FURIString_COMPONENT_TYPE_SCHEME].len = t - (out_t + out_offlen[FURIString_COMPONENT_TYPE_SCHEME].off);
    /* authority normalization : userinfo, host and port normalization */
    out_offlen[FURIString_COMPONENT_TYPE_AUTHORITY].off = t - out_t;
    SII_ASSERT(in_offlen[FURIString_COMPONENT_TYPE_AUTHORITY].len == 0 || 2 <= in_offlen[FURIString_COMPONENT_TYPE_AUTHORITY].len);
    authority_s = in_s + URI_OFF_AUTHORITY(in_offlen);
    authority_len = URI_LEN_AUTHORITY(in_offlen);
    if (0 <= authority_len) {
        *t++ = '/';
        *t++ = '/';
        /* userinfo normalization */
        out_offlen[FURIString_COMPONENT_TYPE_USERINFO].off = t - out_t;
        userinfo_s = in_s + URI_OFF_USERINFO(in_offlen);
        userinfo_len = URI_LEN_USERINFO(in_offlen);
        if (0 <= userinfo_len) {
            out_status = sii_uri_normalize_userinfo(userinfo_s, userinfo_len, t, &len_written);
            if (out_status != SII_E_OK) {
                return out_status;
            }
            t += len_written;
            *t++ = '@';
        }
        out_offlen[FURIString_COMPONENT_TYPE_USERINFO].len = t - (out_t + out_offlen[FURIString_COMPONENT_TYPE_USERINFO].off);
        /* host normalization */
        out_offlen[FURIString_COMPONENT_TYPE_HOST].off = t - out_t;
        host_s = in_s + URI_OFF_HOST(in_offlen);
        host_len = URI_LEN_HOST(in_offlen);
        port_len = URI_LEN_PORT(in_offlen);
        if (0 < host_len) {
            if (!sii_uc_ss_istreq_ss(in_info->fDefaultHost, in_info->fDefaultHostLength, host_s, host_len)) {
                out_status = sii_uri_normalize_host(host_s, host_len, t, &len_written);
                if (out_status != SII_E_OK) {
                    return out_status;
                }
                t += len_written;
            } else {
                /* RFC3986 6.2.3. either the userinfo or port subcomponents are non-empty, then the host should be given explicitly even if it matches the default. */
                if (0 < userinfo_len || 0 < port_len) {
                    sii_uc_strncpy(in_info->fDefaultHost, t, in_info->fDefaultHostLength);
                    t += in_info->fDefaultHostLength;
                }
            }
        } else if (host_len == 0) {
            if (in_info->fDefaultHostLength == 0) {
                return SII_E_INVAL;
            } else if (0 < userinfo_len || 0 < port_len) {
                sii_uc_strncpy(in_info->fDefaultHost, t, in_info->fDefaultHostLength);
                t += in_info->fDefaultHostLength;
            }
        }
        out_offlen[FURIString_COMPONENT_TYPE_HOST].len = t - (out_t + out_offlen[FURIString_COMPONENT_TYPE_HOST].off);
        /* port normalization */
        out_offlen[FURIString_COMPONENT_TYPE_PORT].off = t - out_t;
        port_s = in_s + URI_OFF_PORT(in_offlen);
        if (0 < port_len && 0 <= (port_num = sii_uri_get_port(port_s, port_len)) && port_num != in_info->fDefaultPort) {
            *t++ = ':';
            len = port_len;
            s = port_s;
            while (len-- > 0) {
                *t++ = *s++;
            }
        }
        out_offlen[FURIString_COMPONENT_TYPE_PORT].len = t - (out_t + out_offlen[FURIString_COMPONENT_TYPE_PORT].off);
    }
    out_offlen[FURIString_COMPONENT_TYPE_AUTHORITY].len = t - (out_t + out_offlen[FURIString_COMPONENT_TYPE_AUTHORITY].off);
    /* path normalization */
    out_offlen[FURIString_COMPONENT_TYPE_PATH].off = t - out_t;
    path_s = in_s + URI_OFF_PATH(in_offlen);
    path_len = URI_LEN_PATH(in_offlen);
    SII_ASSERT(path_len >= 0);
/*#ifdef SII_SII_CONFIG_FURISTRING_USE_PATH_CHARSET
    out_status = sii_uri_normalize_path(in_info, path_s, path_len, in_charset, t, &len_written);
#else
    out_status = sii_uri_normalize_path(in_info, path_s, path_len, FCodec_CHARSET_UTF8, t, &len_written);
#endif
*/
    out_status = sii_uri_normalize_filescheme_path(in_info, path_s, path_len, in_charset, t, &len_written);
    if (out_status != SII_E_OK) {
        return out_status;
    }
    t += len_written;
    out_offlen[FURIString_COMPONENT_TYPE_PATH].len = t - (out_t + out_offlen[FURIString_COMPONENT_TYPE_PATH].off);
    /* query normalization */
    out_offlen[FURIString_COMPONENT_TYPE_QUERY].off = t - out_t;
    query_s = in_s + URI_OFF_QUERY(in_offlen);
    query_len = URI_LEN_QUERY(in_offlen);
    if (0 <= query_len) {
        *t++ = '?';
/*
#ifdef SII_SII_CONFIG_FURISTRING_USE_QUERY_CHARSET
        out_status = sii_uri_normalize_query(query_s, query_len, in_charset, t, &len_written);
#else
        out_status = sii_uri_normalize_query(query_s, query_len, FCodec_CHARSET_UTF8, t, &len_written);
#endif
*/
        out_status = sii_uri_normalize_filescheme_query(query_s, query_len, in_charset, t, &len_written);
        if (out_status != SII_E_OK) {
            return out_status;
        }
        t += len_written;
    }
    out_offlen[FURIString_COMPONENT_TYPE_QUERY].len = t - (out_t + out_offlen[FURIString_COMPONENT_TYPE_QUERY].off);
    /* fragment normalization */
    out_offlen[FURIString_COMPONENT_TYPE_FRAGMENT].off = t - out_t;
    fragment_s = in_s + URI_OFF_FRAGMENT(in_offlen);
    fragment_len = URI_LEN_FRAGMENT(in_offlen);
    if (0 <= fragment_len) {
        *t++ = '#';
        out_status = sii_uri_normalize_fragment(fragment_s, fragment_len, t, &len_written);
        if (out_status != SII_E_OK) {
            return out_status;
        }
        t += len_written;
    }
    out_offlen[FURIString_COMPONENT_TYPE_FRAGMENT].len = t - (out_t + out_offlen[FURIString_COMPONENT_TYPE_FRAGMENT].off);
    *out_len = t - out_t;
    return SII_E_OK;
}

#define FURIStringFILE__MakeNormalized FURIStringFileSCheme__MakeNormalized
#define FURIStringFILE__MakeReadable FURIStringGENERIC__MakeReadable

SII_PRIVATE SII_ROM sii_wchar host_file[] = {'l', 'o', 'c', 'a', 'l', 'h', 'o', 's', 't'};
SII_ROM SII_PRIVATE FURIStringSchemeInfo cFURIStringFILESchemeInfo = {
    SII_VCNAM_SCHEME_INFO_FILE,
    SII_VCLEN_SCHEME_INFO_FILE,
    FURIStringSchemeInfo_SCHEME_ID_FILE,
    sii_const_cast(sii_wchar *, host_file),
    9,
    -1,
    FURIStringSchemeInfo_COMPLETE_EMPTY_PATH,
    FURIStringFILE__MakeNormalized,
    FURIStringFILE__MakeReadable
};

/*                */
/* Data scheme    */
/*                */

/* @todo Make sure if this is correct. */
#define FURIStringDATA__MakeNormalized FURIStringGENERIC__MakeNormalized
#define FURIStringDATA__MakeReadable FURIStringGENERIC__MakeReadable

SII_ROM SII_PRIVATE FURIStringSchemeInfo cFURIStringDATASchemeInfo = {
    SII_VCNAM_SCHEME_INFO_DATA,    /* scheme literal */
    SII_VCLEN_SCHEME_INFO_DATA,              /* scheme literal length */
    FURIStringSchemeInfo_SCHEME_ID_DATA, /* scheme ID */
    sii_nil,        /* default host literal */
    0,              /* default host literal length */
    -1,             /* default port */
    FURIStringSchemeInfo_COMPLETE_EMPTY_PATH,              /* flag */
    FURIStringDATA__MakeNormalized,
    FURIStringDATA__MakeReadable
};

sii_int
FURIStringJavascriptScheme__MakeNormalized(FURIStringSchemeInfo *in_info, sii_wchar *in_s, sii_offlen in_offlen[], sii_int in_charset, sii_wchar *out_t, sii_offlen out_offlen[], sii_int *out_len) 
{
    sii_int len, i;
    /** @todo Implement : this code is temporal */

    SII_ASSERT(in_s != sii_nil);
    SII_ASSERT(out_t != sii_nil);
    SII_ASSERT(out_len != sii_nil);

    len = sii_uc_strlen(in_s);
    *out_len = len;

    for (i = 0; i < FURIString_COMPONENT_TYPE_Enums; i++) {
        out_offlen[i].off = 0;
        out_offlen[i].len = 0;
    }

    out_offlen[FURIString_COMPONENT_TYPE_SCHEME].off = 0;
    out_offlen[FURIString_COMPONENT_TYPE_SCHEME].len = in_info->fSchemeLength + 1;
    out_offlen[FURIString_COMPONENT_TYPE_OPAQUE].off = in_info->fSchemeLength + 1;
    out_offlen[FURIString_COMPONENT_TYPE_OPAQUE].len = len - in_info->fSchemeLength - 1;
    sii_uc_strncpy(out_t, in_s, len);
    return SII_E_OK;
}

FString *
FURIStringJavascriptScheme__MakeReadable(FURIString *self, sii_int *out_err) 
{
    sii_int len_userinfo;
    FString *fs;

    /** @todo Implement : this code is temporal */
    SII_ASSERT(out_err != sii_nil);
    len_userinfo = self->fComponentOffLen[FURIString_COMPONENT_TYPE_USERINFO].len;
    SII_ASSERT(len_userinfo == 0);

    fs = FString_NewSS(FURIString_PeekBuffer(self), FURIString_Length(self));
    if (!fs) {
        *out_err = SII_E_NOMEM;
        return sii_nil;
    }
    *out_err = SII_E_OK;
    return fs;
}

/* @todo Make sure if this is correct. */
#define FURIStringJAVASCRIPT__MakeNormalized FURIStringJavascriptScheme__MakeNormalized
#define FURIStringJAVASCRIPT__MakeReadable FURIStringJavascriptScheme__MakeReadable
SII_ROM SII_PRIVATE FURIStringSchemeInfo cFURIStringJAVASCRIPTSchemeInfo = {
    SII_VCNAM_SCHEME_INFO_JAVASCRIPT,    /* scheme literal */
    SII_VCLEN_SCHEME_INFO_JAVASCRIPT,              /* scheme literal length */
    FURIStringSchemeInfo_SCHEME_ID_JAVASCRIPT, /* scheme ID */
    sii_nil,        /* default host literal */
    0,              /* default host literal length */
    -1,             /* default port */
    FURIStringSchemeInfo_COMPLETE_EMPTY_PATH,              /* flag */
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

/* if returns -1, it means SII_E_GENERIC. */
static sii_int
sii_uri_max_len(FURIStringSchemeInfo *in_info, sii_int in_len, sii_offlen in_offlen[], sii_int in_charset)
{
    sii_int len;
    sii_bool ok;
    FCodec codec, codec_path, codec_query; /* codec : for USERINFO, HOST, FRAGMENT */

    ok = FCodec_Initialize(&codec, FCodec_CHARSET_UTF8);
    if (!ok) {
        goto error_exit0;
    }
#ifdef SII_SII_CONFIG_FURISTRING_USE_PATH_CHARSET
    ok = FCodec_Initialize(&codec_path, in_charset);
#else
    ok = FCodec_Initialize(&codec_path, FCodec_CHARSET_UTF8);
#endif
    if (!ok) {
        goto error_exit1;
    }
#ifdef SII_SII_CONFIG_FURISTRING_USE_QUERY_CHARSET
    ok = FCodec_Initialize(&codec_query, in_charset);
#else
    ok = FCodec_Initialize(&codec_query, FCodec_CHARSET_UTF8);
#endif
    if (!ok) {
        goto error_exit2;
    }
    /* SCHEME and PORT component are not charset-converted. */
    len = in_len
        + (in_offlen[FURIString_COMPONENT_TYPE_USERINFO].len + in_offlen[FURIString_COMPONENT_TYPE_FRAGMENT].len) * (FCodec_MaxBytesPerChar(&codec) - 1)
        + SII_MAX(in_offlen[FURIString_COMPONENT_TYPE_HOST].len, in_info->fDefaultHostLength) * (FCodec_MaxBytesPerChar(&codec) * URI_MAX_BYTES_PER_CHAR_PUNYCODE - 1)
        + in_offlen[FURIString_COMPONENT_TYPE_PATH].len * (FCodec_MaxBytesPerChar(&codec_path) - 1)
        + in_offlen[FURIString_COMPONENT_TYPE_QUERY].len * (FCodec_MaxBytesPerChar(&codec_query) - 1)
        + in_info->fDefaultPort
        + 1; /* empty PATH may be substituted to '/' */

    len *= 6; /* One character is expanded 6 characters at the maximum by percent-encode. */
    FCodec_Finalize(&codec);
    FCodec_Finalize(&codec_path);
    FCodec_Finalize(&codec_query);
    return len;

error_exit2:
    FCodec_Finalize(&codec_path);
error_exit1:
    FCodec_Finalize(&codec);
error_exit0:
    return -1;
}

/* Input substring includes ':'(i.e. "scheme-name:"). */
/* If input substring is empty or only includes ':', returns sii_false. */
static sii_bool
sii_uri_isvalid_scheme(sii_wchar *in_s, sii_int in_len)
{
    sii_int c;

    c = *in_s;
    if (in_len < 2 || *(in_s + in_len - 1) != SII_C(':') || !sii_ac_isalpha(c)) {
        return sii_false;
    }
    in_s++;
    in_len--;
    while (in_len > 1) {
        c = *in_s++;
        in_len--;
        if (!sii_uri_ac_isrfc3986_scheme(c))
            return sii_false;
    }
    return sii_true;
}

/* Input substring includes ':'(i.e. ":80"). */
/* If input substring is empty or only includes ':', returns sii_true. */
static sii_bool
sii_uri_isvalid_port(sii_wchar *in_s, sii_int in_len)
{
    sii_int c, n, port_num;

    SII_ASSERT(0 <= in_len);
    if (in_len == 0) {
        return sii_true;
    }
    /* in_len must be at most 6(including the length of ':') because of the range of the port-number (0 <= port-number <= 65535). */
    if (6 < in_len) {
        return sii_false;
    }
    SII_ASSERT(*in_s == SII_C(':'));
    port_num = 0;
    in_s++;
    in_len--;
    while (0 < in_len) {
        c = *in_s++;
        in_len--;
        if (c < 128 && (n = sii_uc_ctoi(c)) < 10) {
            port_num = port_num * 10 + n;
        } else {
            return sii_false;
        }
    }
    if ((port_num & ~0xFFFF) != 0) {
        return sii_false;
    }
    return sii_true;
}

/* RFC3986 Appendix B.  Parsing a URI Reference with a Regular Expression */
static void
sii_uri_split_reference(sii_wchar *in_s, sii_int in_len, sii_offlen out_offlen[])
{
    /*     |<---------AUTHORITY---------->|                               */
    /* foo://user:password@example.com:8042/over/there?name=ferret#nose   */
    /* |__|  |____________||_________||___||_________||__________||___|   */
    /*   |         |            |        |      |           |       |     */
    /* SCHEME   USERINFO       HOST     PORT   PATH       QUERY  FRAGMENT */
    /* len_userinfo includes the length of '@'. */
    /* len_port includes the length of ':'. */
    sii_int len, len_scheme, len_authority, len_userinfo, len_host, len_port, len_path, len_query, len_fragment, c;
    sii_wchar *s_base, *s;

    len = in_len;
    s_base = s = in_s;
    len_scheme = len_authority = len_userinfo = len_host = len_port = len_path = len_query = len_fragment = 0;
    /* parse scheme */
    out_offlen[FURIString_COMPONENT_TYPE_SCHEME].off = 0;
    if (len <= 0 || s == sii_nil)
        goto store_result;
    c = *s;
    switch(c) {
    case ':':
        s_base = in_s;
        goto parse_path;
    case '/':
        s_base = in_s;
        goto parse_authority;
    case '?':
        s_base = in_s;
        goto parse_query;
    case '#':
        s_base = in_s;
        goto parse_fragment;
    default:
        if (128 < c || !sii_uri_ac_isrfc3986_scheme(c)) { /* the previous string turns out to be PATH component and the following string may have PATH component. */
            s++;
            len--;
            s_base = in_s;
            goto parse_path;
        }
        break;
    }
    s++;
    len--;
    while (len > 0 && (c = *s) != 0) {
        switch (c) {
        case ':':
            len_scheme = s - s_base + 1; /* SCHEME ends with ':'. */
            s++;
            len--;
            s_base = s;
            goto parse_authority;
        case '/': /* the previous string turns out to be PATH component and the following string may have PATH component. */
            s++;
            len--;
            s_base = in_s;
            goto parse_path;
        case '?': /* the previous string turns out to be PATH component. */
            len_path = s - s_base;
            s_base = s;
            goto parse_query;
        case '#': /* the previous string turns out to be PATH component. */
            len_path = s - s_base;
            s_base = s;
            goto parse_fragment;
        default:
            if (128 < c || !sii_uri_ac_isrfc3986_scheme(c)) { /* the previous string turns out to be PATH component and the following string may have PATH component. */
                s++;
                len--;
                s_base = in_s;
                goto parse_path;
            }
            break;
        }
        s++;
        len--;
    }
    len_path = in_len; /* input substring consists entirely of PATH. */
    goto store_result;
 parse_authority:
    if ((len < 2) || (*s != SII_C('/')) || (*(s + 1) != SII_C('/'))) {
        s_base = s;
        goto parse_path;
    }
    s += 2;
    len -= 2;
    while (len > 0 && (c = *s) != 0) {
        switch (c) {
        case '/':
            len_authority = s - s_base;
            s_base = s;
            goto parse_path;
        case '?':
            len_authority = s - s_base;
            s_base = s;
            goto parse_query;
        case '#':
            len_authority = s - s_base;
            s_base = s;
            goto parse_fragment;
        default:
            break;
        }
        s++;
        len--;
    }
    len_authority = s - s_base;
    s_base = s = in_s + len_scheme + 2;
    goto parse_userinfo;
 parse_path:
    while (len > 0 && (c = *s) != 0) {
        switch (c) {
        case '?':
            len_path = s - s_base;
            s_base = s;
            goto parse_query;
        case '#':
            len_path = s - s_base;
            s_base = s;
            goto parse_fragment;
        default :
            break;
        }
        s++;
        len--;
    }
    len_path = s - s_base;
    if (len_authority <= 2) /* if AUTHORITY is not empty, it must start with "//". */
        goto store_result;
    s_base = s = in_s + len_scheme + 2;
    goto parse_userinfo;
 parse_query:
    while (len > 0 && (c = *s) != 0) {
        if (c == '#') {
            len_query = s - s_base;
            s_base = s;
            goto parse_fragment;
        }
        s++;
        len--;
    }
    len_query = s - s_base;
    if (len_authority <= 2) /* if AUTHORITY is not empty, it must start with "//". */
        goto store_result;
    s_base = s = in_s + len_scheme + 2;
    goto parse_userinfo;
 parse_fragment:
    while (len > 0 && (c = *s) != 0) {
        s++;
        len--;
    }
    len_fragment = s - s_base;
    if (len_authority <= 2) /* if AUTHORITY is not empty, it must start with "//". */
        goto store_result;
    s_base = s = in_s + len_scheme + 2;
 parse_userinfo: /* SCHEME, AUTHORITY, PATH, QUERY, FRAGMENT has been parsed. */
    len = len_authority - 2;
    while (len > 0) {
        c = *s;
        if (c == '@') {
            len_userinfo = s - s_base + 1;
            s_base = s = in_s + len_scheme + len_authority - 1;
            goto parse_port;
        }
        s++;
        len--;
    }
    s_base = s = in_s + len_scheme + len_authority - 1;
    len = len_authority - 2;
    goto parse_port;
 parse_port:
    while (len > 0) {
        c = *s;
        if (c == ':') {
            len_port = s_base - s + 1;
            goto parse_host;
        }
        s--;
        len--;
    }
    goto parse_host;
 parse_host:
    len_host = len_authority - len_userinfo - len_port - 2;
    goto store_result;
 store_result:
    out_offlen[FURIString_COMPONENT_TYPE_SCHEME].len = len_scheme;
    out_offlen[FURIString_COMPONENT_TYPE_AUTHORITY].len = len_authority; 
    out_offlen[FURIString_COMPONENT_TYPE_USERINFO].len = len_userinfo;
    out_offlen[FURIString_COMPONENT_TYPE_HOST].len = len_host;
    out_offlen[FURIString_COMPONENT_TYPE_PORT].len = len_port;
    out_offlen[FURIString_COMPONENT_TYPE_PATH].len = len_path;
    out_offlen[FURIString_COMPONENT_TYPE_QUERY].len = len_query;
    out_offlen[FURIString_COMPONENT_TYPE_FRAGMENT].len = len_fragment;
    out_offlen[FURIString_COMPONENT_TYPE_SCHEME].off = 0;
    out_offlen[FURIString_COMPONENT_TYPE_AUTHORITY].off = len_scheme;
    if (len_authority >= 2) {
        out_offlen[FURIString_COMPONENT_TYPE_USERINFO].off = out_offlen[FURIString_COMPONENT_TYPE_AUTHORITY].off + 2;
        out_offlen[FURIString_COMPONENT_TYPE_HOST].off = out_offlen[FURIString_COMPONENT_TYPE_USERINFO].off + len_userinfo;
        out_offlen[FURIString_COMPONENT_TYPE_PORT].off = out_offlen[FURIString_COMPONENT_TYPE_HOST].off + len_host;
    } else {
        out_offlen[FURIString_COMPONENT_TYPE_USERINFO].off = out_offlen[FURIString_COMPONENT_TYPE_AUTHORITY].off;
        out_offlen[FURIString_COMPONENT_TYPE_HOST].off = out_offlen[FURIString_COMPONENT_TYPE_AUTHORITY].off;
        out_offlen[FURIString_COMPONENT_TYPE_PORT].off = out_offlen[FURIString_COMPONENT_TYPE_AUTHORITY].off;
    }
    out_offlen[FURIString_COMPONENT_TYPE_PATH].off = out_offlen[FURIString_COMPONENT_TYPE_AUTHORITY].off + len_authority;
    out_offlen[FURIString_COMPONENT_TYPE_QUERY].off = out_offlen[FURIString_COMPONENT_TYPE_PATH].off + len_path;
    out_offlen[FURIString_COMPONENT_TYPE_FRAGMENT].off = out_offlen[FURIString_COMPONENT_TYPE_QUERY].off + len_query;
    return;
}

/* RFC3986 5.2.3.  Merge Paths */
static void
sii_uri_merge_path(sii_wchar *in_s_base, sii_offlen in_offlen_base[], sii_wchar *in_s_rel, sii_offlen in_offlen_rel[], sii_wchar *out_t, sii_int *out_len)
{
    sii_wchar *s, *t;
    sii_int c, len, len_base, len_base2, len_rel;

    t = out_t;
    len_base = URI_LEN_PATH(in_offlen_base);
    len_rel = URI_LEN_PATH(in_offlen_rel);
    if (2 <= in_offlen_base[FURIString_COMPONENT_TYPE_AUTHORITY].len && URI_LEN_PATH(in_offlen_base) == 0) {
        *t++ = '/';
        sii_uc_strncpy(t, in_s_rel, URI_LEN_PATH(in_offlen_rel));
        *out_len = 1 + URI_LEN_PATH(in_offlen_rel);
        return;
    } else {
        s = in_s_base + in_offlen_base[FURIString_COMPONENT_TYPE_PATH].off + len_base - 1; /* tail of base path. */
        len_base2 = len_base;
        while (0 < len_base2) {
            c = *s--;
            if (c == '/') {
                break;
            }
            len_base2--;
        }
        s = in_s_base + in_offlen_base[FURIString_COMPONENT_TYPE_PATH].off;
        len = len_base2;
        while (0 < len--) {
            *t++ = *s++;
        }
        s = in_s_rel;
        len = len_rel;
        while (0 < len--) {
            *t++ = *s++;
        }
        *out_len = t - out_t;
        return;
    }
}

/* RFC3986 5.2.2.  Transform References */
/* RFC3986 5.3.  Component Recomposition */
static int
sii_uri_recompose(sii_wchar *in_s_base, sii_offlen in_offlen_base[], sii_wchar *in_s_rel, sii_offlen in_offlen_rel[], sii_wchar *out_t, sii_offlen out_offlen[])
{
    sii_wchar *t, *buf;
    sii_int len_buf, len_written, len_scheme, len_authority, len_userinfo, len_host, len_port, len_path, len_query, len_fragment;

    len_scheme = len_authority = len_userinfo = len_host = len_port = len_path = len_query = len_fragment = 0;
    t = out_t;
    len_buf = URI_LEN_PATH(in_offlen_base) + URI_LEN_PATH(in_offlen_rel) + 1; /* if PATH of base URI is empty, the buffer for merge should have the length for '/'. */
    buf = sii_memory_alloc(len_buf * sii_sizeof(sii_wchar));
    if (!buf) {
       return SII_E_NOMEM;
    }
    if (2 <= in_offlen_rel[FURIString_COMPONENT_TYPE_SCHEME].len) {
        sii_uc_strncpy(t, in_s_rel, in_offlen_rel[FURIString_COMPONENT_TYPE_SCHEME].len);
        t += in_offlen_rel[FURIString_COMPONENT_TYPE_SCHEME].len;
        len_scheme = in_offlen_rel[FURIString_COMPONENT_TYPE_SCHEME].len;
        sii_uc_strncpy(t, in_s_rel + in_offlen_rel[FURIString_COMPONENT_TYPE_AUTHORITY].off, in_offlen_rel[FURIString_COMPONENT_TYPE_AUTHORITY].len);
        t += in_offlen_rel[FURIString_COMPONENT_TYPE_AUTHORITY].len;
        len_authority = in_offlen_rel[FURIString_COMPONENT_TYPE_AUTHORITY].len;
        len_userinfo = in_offlen_rel[FURIString_COMPONENT_TYPE_USERINFO].len;
        len_host = in_offlen_rel[FURIString_COMPONENT_TYPE_HOST].len;
        len_port = in_offlen_rel[FURIString_COMPONENT_TYPE_PORT].len;
        sii_uri_remove_dot_segments(in_s_rel + in_offlen_rel[FURIString_COMPONENT_TYPE_PATH].off, in_offlen_rel[FURIString_COMPONENT_TYPE_PATH].len, t, &len_written);
        t += len_written;
        len_path = len_written;
        sii_uc_strncpy(t, in_s_rel + in_offlen_rel[FURIString_COMPONENT_TYPE_QUERY].off, in_offlen_rel[FURIString_COMPONENT_TYPE_QUERY].len);
        t += in_offlen_rel[FURIString_COMPONENT_TYPE_QUERY].len;
        len_query = in_offlen_rel[FURIString_COMPONENT_TYPE_QUERY].len;
    } else {
        sii_uc_strncpy(t, in_s_base, in_offlen_base[FURIString_COMPONENT_TYPE_SCHEME].len);
        t += in_offlen_base[FURIString_COMPONENT_TYPE_SCHEME].len;
        len_scheme = in_offlen_base[FURIString_COMPONENT_TYPE_SCHEME].len;
        if (2 <= in_offlen_rel[FURIString_COMPONENT_TYPE_AUTHORITY].len) {
            sii_uc_strncpy(t, in_s_rel, in_offlen_rel[FURIString_COMPONENT_TYPE_AUTHORITY].len);
            t += in_offlen_rel[FURIString_COMPONENT_TYPE_AUTHORITY].len;
            len_authority = in_offlen_rel[FURIString_COMPONENT_TYPE_AUTHORITY].len;
            len_userinfo = in_offlen_rel[FURIString_COMPONENT_TYPE_USERINFO].len;
            len_host = in_offlen_rel[FURIString_COMPONENT_TYPE_HOST].len;
            len_port = in_offlen_rel[FURIString_COMPONENT_TYPE_PORT].len;
            sii_uri_remove_dot_segments(in_s_rel + in_offlen_rel[FURIString_COMPONENT_TYPE_PATH].off, in_offlen_rel[FURIString_COMPONENT_TYPE_PATH].len, t, &len_written);
            t += len_written;
            len_path = len_written;
            sii_uc_strncpy(t, in_s_rel + in_offlen_rel[FURIString_COMPONENT_TYPE_QUERY].off, in_offlen_rel[FURIString_COMPONENT_TYPE_QUERY].len);
            t += in_offlen_rel[FURIString_COMPONENT_TYPE_QUERY].len;
            len_query = in_offlen_rel[FURIString_COMPONENT_TYPE_QUERY].len;
        } else {
            sii_uc_strncpy(t, in_s_base + in_offlen_base[FURIString_COMPONENT_TYPE_AUTHORITY].off, in_offlen_base[FURIString_COMPONENT_TYPE_AUTHORITY].len);
            t += in_offlen_base[FURIString_COMPONENT_TYPE_AUTHORITY].len;
            len_authority = in_offlen_base[FURIString_COMPONENT_TYPE_AUTHORITY].len;
            len_userinfo = in_offlen_base[FURIString_COMPONENT_TYPE_USERINFO].len;
            len_host = in_offlen_base[FURIString_COMPONENT_TYPE_HOST].len;
            len_port = in_offlen_base[FURIString_COMPONENT_TYPE_PORT].len;
            if (in_offlen_rel[FURIString_COMPONENT_TYPE_PATH].len == 0) {
                sii_uc_strncpy(t, in_s_base + in_offlen_base[FURIString_COMPONENT_TYPE_PATH].off, in_offlen_base[FURIString_COMPONENT_TYPE_PATH].len);
                t += in_offlen_base[FURIString_COMPONENT_TYPE_PATH].len;
                len_path = in_offlen_base[FURIString_COMPONENT_TYPE_PATH].len;
                if (1 <= in_offlen_rel[FURIString_COMPONENT_TYPE_QUERY].len) {
                    sii_uc_strncpy(t, in_s_rel + in_offlen_rel[FURIString_COMPONENT_TYPE_QUERY].off, in_offlen_rel[FURIString_COMPONENT_TYPE_QUERY].len);
                    t += in_offlen_rel[FURIString_COMPONENT_TYPE_QUERY].len;
                    len_query = in_offlen_rel[FURIString_COMPONENT_TYPE_QUERY].len;
                } else {
                    sii_uc_strncpy(t, in_s_base + in_offlen_base[FURIString_COMPONENT_TYPE_QUERY].off, in_offlen_base[FURIString_COMPONENT_TYPE_QUERY].len);
                    t += in_offlen_base[FURIString_COMPONENT_TYPE_QUERY].len;
                    len_query = in_offlen_base[FURIString_COMPONENT_TYPE_QUERY].len;
                }
            } else {
                if (*(in_s_rel + in_offlen_rel[FURIString_COMPONENT_TYPE_PATH].off) == '/') {
                    sii_uri_remove_dot_segments(in_s_rel + in_offlen_rel[FURIString_COMPONENT_TYPE_PATH].off, in_offlen_rel[FURIString_COMPONENT_TYPE_PATH].len, t, &len_written);
                    t += len_written;
                    len_path = len_written;
                } else {
                    sii_uri_merge_path(in_s_base, in_offlen_base, in_s_rel, in_offlen_rel, buf, &len_written);
                    sii_uri_remove_dot_segments(buf, len_written, t, &len_written);
                    t += len_written;
                    len_path = len_written;
                }
                sii_uc_strncpy(t, in_s_rel + in_offlen_rel[FURIString_COMPONENT_TYPE_QUERY].off, in_offlen_rel[FURIString_COMPONENT_TYPE_QUERY].len);
                t += in_offlen_rel[FURIString_COMPONENT_TYPE_QUERY].len;
                len_query = in_offlen_rel[FURIString_COMPONENT_TYPE_QUERY].len;
            }
        }
    }
    sii_uc_strncpy(t, in_s_rel + in_offlen_rel[FURIString_COMPONENT_TYPE_FRAGMENT].off, in_offlen_rel[FURIString_COMPONENT_TYPE_FRAGMENT].len);
    t += in_offlen_rel[FURIString_COMPONENT_TYPE_FRAGMENT].len;
    len_fragment = in_offlen_rel[FURIString_COMPONENT_TYPE_FRAGMENT].len;
    sii_memory_free(buf);
    /* store result */
    out_offlen[FURIString_COMPONENT_TYPE_SCHEME].len = len_scheme;
    out_offlen[FURIString_COMPONENT_TYPE_AUTHORITY].len = len_authority; 
    out_offlen[FURIString_COMPONENT_TYPE_USERINFO].len = len_userinfo;
    out_offlen[FURIString_COMPONENT_TYPE_HOST].len = len_host;
    out_offlen[FURIString_COMPONENT_TYPE_PORT].len = len_port;
    out_offlen[FURIString_COMPONENT_TYPE_PATH].len = len_path;
    out_offlen[FURIString_COMPONENT_TYPE_QUERY].len = len_query;
    out_offlen[FURIString_COMPONENT_TYPE_FRAGMENT].len = len_fragment;
    out_offlen[FURIString_COMPONENT_TYPE_SCHEME].off = 0;
    out_offlen[FURIString_COMPONENT_TYPE_AUTHORITY].off = len_scheme;
    if (len_authority >= 2) {
        out_offlen[FURIString_COMPONENT_TYPE_USERINFO].off = out_offlen[FURIString_COMPONENT_TYPE_AUTHORITY].off + 2;
        out_offlen[FURIString_COMPONENT_TYPE_HOST].off = out_offlen[FURIString_COMPONENT_TYPE_USERINFO].off + len_userinfo;
        out_offlen[FURIString_COMPONENT_TYPE_PORT].off = out_offlen[FURIString_COMPONENT_TYPE_HOST].off + len_host;
    } else {
        out_offlen[FURIString_COMPONENT_TYPE_USERINFO].off = out_offlen[FURIString_COMPONENT_TYPE_AUTHORITY].off;
        out_offlen[FURIString_COMPONENT_TYPE_HOST].off = out_offlen[FURIString_COMPONENT_TYPE_AUTHORITY].off;
        out_offlen[FURIString_COMPONENT_TYPE_PORT].off = out_offlen[FURIString_COMPONENT_TYPE_AUTHORITY].off;
    }
    out_offlen[FURIString_COMPONENT_TYPE_PATH].off = out_offlen[FURIString_COMPONENT_TYPE_AUTHORITY].off + len_authority;
    out_offlen[FURIString_COMPONENT_TYPE_QUERY].off = out_offlen[FURIString_COMPONENT_TYPE_PATH].off + len_path;
    out_offlen[FURIString_COMPONENT_TYPE_FRAGMENT].off = out_offlen[FURIString_COMPONENT_TYPE_QUERY].off + len_query;
    return SII_E_OK;
}

/* out_status         */
/* SII_E_OK           */
/* SII_E_INVAL        */
/* SII_E_NOMEM        */
/* SII_E_GENERIC      */
/* FURIString->fBuffer is null-terminated just like FString. */
FURIString *
FURIString_MakeAbsSS(FURIString *in_uri_base, sii_wchar *in_s_rel, sii_int in_len_rel, sii_int in_charset, sii_int *out_status)
{
    FURIStringGlobal *us_g;
    FURIStringSchemeInfo **info;
    FURIString *uri;
    sii_int i, retval, len_scheme, len_target, len_normalize, len_written, size_uri, charset;
    sii_offlen offlen_rel[FURIString_COMPONENT_TYPE_Enums], offlen_target[FURIString_COMPONENT_TYPE_Enums], offlen_normalize[FURIString_COMPONENT_TYPE_Enums];
    sii_wchar *scheme, *s_target, *s_normalize;
    sii_bool local_alloc = sii_false;

    if (in_s_rel == sii_nil || in_len_rel <= 0) {
        *out_status = SII_E_GENERIC;
        return sii_nil;
    }
    us_g = sii_global_variable_get(SII_PACKAGE_GLOBAL_URI);
    s_target = sii_nil;
    /* make base URI */
    /* split uri into components */
    if (in_uri_base == sii_nil) {
        s_target = in_s_rel;
        len_target = in_len_rel;
        sii_uri_split_reference(s_target, len_target, offlen_target);
    } else {
        sii_uri_split_reference(in_s_rel, in_len_rel, offlen_rel);
        len_target = in_uri_base->fLength + in_len_rel + 1; /* add 1 because empty path may be sustituted to '/'. */
        s_target = sii_memory_alloc(len_target * sii_sizeof(sii_wchar));
        if (!s_target) {
            *out_status = SII_E_NOMEM;
            return sii_nil;
        }
        local_alloc = sii_true;
        retval = sii_uri_recompose(in_uri_base->fBuffer, in_uri_base->fComponentOffLen, in_s_rel, offlen_rel, s_target, offlen_target);
        if (retval != SII_E_OK) {
            *out_status = retval;
            sii_memory_free(s_target);
            return sii_nil;
        }
    }
    if (!sii_uri_isvalid_scheme(s_target, offlen_target[FURIString_COMPONENT_TYPE_SCHEME].len) ||
        !sii_uri_isvalid_port(s_target + offlen_target[FURIString_COMPONENT_TYPE_PORT].off, offlen_target[FURIString_COMPONENT_TYPE_PORT].len)) {
        retval = SII_E_INVAL;
        goto error_exit0;
    }
    /* find scheme info */
    info = FList_First(&us_g->fSchemeInfoList);
    while (info) {
        scheme = (*info)->fScheme;
        len_scheme = (*info)->fSchemeLength;
        if (sii_uc_ss_istreq_ss(scheme, len_scheme, s_target, offlen_target[FURIString_COMPONENT_TYPE_SCHEME].len - 1)) /* skip ':' */
            goto scheme_found;
        info = FList_Next(&us_g->fSchemeInfoList, info);
    }
    /* Scheme is regarded as UnknownScheme. Dirty.*/
    info = FList_Last(&us_g->fSchemeInfoList);
scheme_found:
    /* If in_charset == FCodec_CHARSET_UTFXXX, then in_s_rel is encoded to UTF8. This is the same action of FireFox3.0.8. */
    if (in_charset == FCodec_CHARSET_UTF16BE ||
        in_charset == FCodec_CHARSET_UTF16LE ||
        in_charset == FCodec_CHARSET_UTF32BE ||
        in_charset == FCodec_CHARSET_UTF32LE) {
            charset = FCodec_CHARSET_UTF8;
    } else {
        charset = in_charset;
    }
    /* normalize */
    len_normalize = sii_uri_max_len(*info, len_target, offlen_target, charset);
    if (len_normalize < 0) {
        retval = SII_E_GENERIC;
        goto error_exit0;
    }
    s_normalize = sii_memory_alloc((len_normalize + 1)* sii_sizeof(sii_wchar)); /* allocate memory for null-terminate. */
    if (!s_normalize) {
        retval = SII_E_NOMEM;
        goto error_exit0;
    }
    retval = (*(*info)->fMakeNormalizedProc)(*info, s_target, offlen_target, charset, s_normalize, offlen_normalize, &len_written);
    if (retval != SII_E_OK) {
        goto error_exit1;
    }
    *(s_normalize + len_written) = '\0';
    size_uri = SII_OFFSETOF(FURIString, fBuffer) + sii_sizeof(sii_wchar) * (len_written + 1);
    uri = FBag_NewItem(&us_g->fURIStringBag, size_uri);
    if (!uri) {
        retval = SII_E_NOMEM;
        goto error_exit1;
    }
    uri->fGlobal = us_g;
    uri->fSchemeInfo = *info;
    uri->fLength = len_written;
    for (i = 0; i < FURIString_COMPONENT_TYPE_Enums; i++) {
        uri->fComponentOffLen[i] = offlen_normalize[i];
    }
    uri->fCharset = in_charset;
    uri->fRefCount = 1;
    sii_memcpy(uri->fBuffer, s_normalize, sii_sizeof(sii_wchar) * (len_written + 1));
    sii_memory_free(s_normalize);
    *out_status = SII_E_OK;
    if (local_alloc) {
        sii_memory_free(s_target);
    }
    return uri;

 error_exit1:
    sii_memory_free(s_normalize);
 error_exit0:
    *out_status = retval;
    if (local_alloc) {
        sii_memory_free(s_target);
    }
    return sii_nil;
}

FURIString *
FURIString_MakeAbsSSA(FURIString *in_uri_base, sii_char *in_s_rel, sii_int in_len_rel, sii_int in_charset, sii_int *out_status)
{
    sii_int len;
    sii_wchar *s_rel, *s;
    FURIString *uri;
    
    if (in_s_rel == sii_nil || in_len_rel <= 0) {
        *out_status = SII_E_GENERIC;
        return sii_nil;
    }
    s_rel = sii_memory_alloc(in_len_rel * sii_sizeof(sii_wchar));
    if (!s_rel) {
        *out_status = SII_E_NOMEM;
        return sii_nil;
    }
    s = s_rel;
    len = in_len_rel;
    while (0 < len) {
        *s++ = *in_s_rel++;
        len--;
    }
    uri = FURIString_MakeAbsSS(in_uri_base, s_rel, in_len_rel, in_charset, out_status);
    sii_memory_free(s_rel);
    
    return uri;
}

FURIString *
FURIString_MakeFUS(FURIString *in_s)
{
    in_s->fRefCount++;
    return in_s;
}

/* Ugh!: should be macro */
void
FURIString_Delete(FURIString *self)
{
    SII_ASSERT(0 < self->fRefCount);
    if (self->fRefCount == 1) {
        FBag_DeleteItem(&self->fGlobal->fURIStringBag, self);
    } else {
        self->fRefCount--;
    }
}

sii_bool
FURIString_Equal(FURIString *self, FURIString *in_other)
{
    sii_int charset_path_self, charset_path_other, charset_query_self, charset_query_other;

#ifdef SII_SII_CONFIG_FURISTRING_USE_PATH_CHARSET
    charset_path_self = self->fCharset;
    charset_path_other = in_other->fCharset;
#else
    charset_path_self = charset_path_other = FCodec_CHARSET_UTF8;
#endif
#ifdef SII_SII_CONFIG_FURISTRING_USE_QUERY_CHARSET
    charset_query_self = self->fCharset;
    charset_query_other = in_other->fCharset;
#else
    charset_query_self = charset_query_other = FCodec_CHARSET_UTF8;
#endif
    if (charset_path_self == charset_path_other && charset_query_self == charset_query_other && self->fLength == in_other->fLength && sii_uc_ss_streq_ss((sii_wchar *)self->fBuffer, self->fLength, (sii_wchar *)in_other->fBuffer, in_other->fLength))
        return !sii_false;
    return sii_false;
}

/* Ugh!: should be macro */
sii_wchar *
FURIString_PeekBuffer(FURIString *self)
{
    return self->fBuffer;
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
        *s++ = (sii_char)self->fBuffer[i];
    }
    *s = '\0';
    return base_s;
}

/* Ugh!: should be macro */
sii_int
FURIString_Length(FURIString *self)
{
    return self->fLength;
}

sii_int
FURIString_GetPort(FURIString *self)
{
    sii_wchar *s;
    sii_int len;

    len = URI_LEN_PORT(self->fComponentOffLen);
    /* "len == 0" means that PORT component is empty(i.e. only ':' is defined)(ex."scheme:host:/path"). */
    /* Empty PORT component must have been deleted during normalize process in FURIString_New()(ex."scheme:host:/path" is normalized to "scheme:host/path"), resulting "len != 0". */
    SII_ASSERT(len != 0);
    if (len == -1) {
        /* "len == -1" means that PORT component is not defined(ex. "scheme:host/path"). */
        return self->fSchemeInfo->fDefaultPort;
    }
    s = FURIString_PeekBuffer(self) + URI_OFF_PORT(self->fComponentOffLen);
    return sii_uri_get_port(s, len);
}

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
