/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/unicode.h>
#include <sii/jsutil.h>

struct jsutil_hash_cell_ {
    sii_wchar fKey;
    sii_short fNext;
};
typedef struct jsutil_hash_cell_ jsutil_hash_cell;


/* ECMA262 3rd Character Types */

/*
    ECMA262 5th 7.2 White Space
        <TAB>  : 0x0009
        <VT>   : 0x000B
        <FF>   : 0x000C
        <SP>   : 0x0020
        <NBSP> : 0x00A0
        <USP>  : 0x1680,0x180E,0x2000-0x200A,0x202F,0x205F,0x3000 (Unicode version 5.1)
        <ZWSP> : 0x200B
        <BOM>  : 0xFEFF, 0xFFFE

    ECMA262 3rd 7.3 Line Terminators
        <LF>   : 0x000A
        <CR>   : 0x000D
        <LS>   : 0x2028
        <PS>   : 0x2029

    ECMA262 5th 9.3.1 StrWhiteSpaceChar (White Space + Line Terminators)
        <TAB>  : 0x0009
        <LF>   : 0x000A
        <VT>   : 0x000B
        <FF>   : 0x000C
        <CR>   : 0x000D
        <SP>   : 0x0020
        <NBSP> : 0x00A0
        <LS>   : 0x2028
        <PS>   : 0x2029
        <USP>  : 0x1680,0x180E,0x2000-0x200A,0x202F,0x205F,0x3000  (Unicode version 5.1)
        <ZWSP> : 0x200B
        <BOM>  : 0xFEFF, 0xFFFE

    ECMA262 3rd 15.1.3.1 decodeURI : reservedURISet(uriReserved + '#')
        ';' , '/' , '?' , ':' , '@' , '&' , '=' , '+' , '$' , ',' , '#'

    ECMA262 3rd 15.1.3.2 decodeURIComponent : reservedURIComponentSet
        (empty)

    ECMA262 3rd 15.1.3.3 encodeURI : unescapedURISet(uriReserved + '#' + uriUnescaped)
        ';' , '/' , '?' , ':' , '@' , '&' , '=' , '+' , '$' , ',' , '#'
        'a' - 'z' , 'A' - 'Z' , '0' - '9'
        '-' , '_' , '.' , '!' , '~' , '*' , ''' , '(' , ')'

    ECMA262 3rd 15.1.3.4 encodeURIComponent : unescapedURIComponentSet(uriUnescaped)
        'a' - 'z' , 'A' - 'Z' , '0' - '9'
        '-' , '_' , '.' , '!' , '~' , '*' , ''' , '(' , ')'

    ECMA262 3rd B.2.1 escape : unescaped character
        'a' - 'z' , 'A' - 'Z' , '0' - '9'
        '@' , '*' , '_' , '+' , '-' , '.' , '/'

    ECMA262 3rd 7.6 Identifiers : IdentifierStart
        '$' , '_'
        Unicode categories  Uppercase letter (Lu) , Lowercase letter (Ll) , Titlecase letter (Lt) ,
                            Modifier letter (Lm)  , Other letter (Lo)     , Letter number (Nl)

    ECMA262 3rd 7.6 Identifiers : IdentifierPart
        IdentifierStart
        Unicode categories  Non-spacing mark (Mn) , Combining spacing mark (Mc) ,
                            Decimal number (Nd)   , Connector punctuation (Pc)

*/

SII_ROM sii_byte cJsutil_ASCIICTypeTable[128] = {
    /* 0x00 (NULL) */ 0,
    /* 0x01 (SOH)  */ 0,
    /* 0x02 (STX)  */ 0,
    /* 0x03 (ETX)  */ 0,
    /* 0x04 (EOT)  */ 0,
    /* 0x05 (ENQ)  */ 0,
    /* 0x06 (ACK)  */ 0,
    /* 0x07 (BEL)  */ 0,
    /* 0x08 (BS)   */ 0,
    /* 0x09 (TAB)  */ jsutil_CTYPE_WHITE_SPACE,
    /* 0x0A (LF)   */ jsutil_CTYPE_LINE_TERMINATOR,
    /* 0x0B (VT)   */ jsutil_CTYPE_WHITE_SPACE,
    /* 0x0C (FF)   */ jsutil_CTYPE_WHITE_SPACE,
    /* 0x0D (CR)   */ jsutil_CTYPE_LINE_TERMINATOR,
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
    /* 0x20 (SP)   */ jsutil_CTYPE_WHITE_SPACE,
    /* 0x21 ('!')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET,
    /* 0x22 ('"')  */ 0,
    /* 0x23 ('#')  */ jsutil_CTYPE_RESERVED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_SET,
    /* 0x24 ('$')  */ jsutil_CTYPE_RESERVED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_IDENTIFIER_START | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x25 ('%')  */ 0,
    /* 0x26 ('&')  */ jsutil_CTYPE_RESERVED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_SET,
    /* 0x27 (''')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET,
    /* 0x28 ('(')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET,
    /* 0x29 (')')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET,
    /* 0x2A ('*')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR,
    /* 0x2B ('+')  */ jsutil_CTYPE_RESERVED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_CHAR,
    /* 0x2C (',')  */ jsutil_CTYPE_RESERVED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_SET,
    /* 0x2D ('-')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR,
    /* 0x2E ('.')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR,
    /* 0x2F ('/')  */ jsutil_CTYPE_RESERVED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_CHAR,
    /* 0x30 ('0')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x31 ('1')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x32 ('2')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x33 ('3')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x34 ('4')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x35 ('5')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x36 ('6')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x37 ('7')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x38 ('8')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x39 ('9')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x3A (':')  */ jsutil_CTYPE_RESERVED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_SET,
    /* 0x3B (';')  */ jsutil_CTYPE_RESERVED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_SET,
    /* 0x3C ('<')  */ 0,
    /* 0x3D ('=')  */ jsutil_CTYPE_RESERVED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_SET,
    /* 0x3E ('>')  */ 0,
    /* 0x3F ('?')  */ jsutil_CTYPE_RESERVED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_SET,
    /* 0x40 ('@')  */ jsutil_CTYPE_RESERVED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_CHAR,
    /* 0x41 ('A')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_START | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x42 ('B')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_START | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x43 ('C')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_START | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x44 ('D')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_START | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x45 ('E')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_START | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x46 ('F')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_START | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x47 ('G')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_START | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x48 ('H')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_START | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x49 ('I')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_START | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x4A ('J')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_START | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x4B ('K')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_START | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x4C ('L')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_START | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x4D ('M')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_START | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x4E ('N')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_START | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x4F ('O')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_START | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x50 ('P')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_START | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x51 ('Q')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_START | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x52 ('R')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_START | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x53 ('S')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_START | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x54 ('T')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_START | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x55 ('U')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_START | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x56 ('V')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_START | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x57 ('W')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_START | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x58 ('X')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_START | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x59 ('Y')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_START | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x5A ('Z')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_START | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x5B ('[')  */ 0,
    /* 0x5C ('\')  */ 0,
    /* 0x5D (']')  */ 0,
    /* 0x5E ('^')  */ 0,
    /* 0x5F ('_')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_START | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x60 ('`')  */ 0,
    /* 0x61 ('a')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_START | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x62 ('b')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_START | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x63 ('c')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_START | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x64 ('d')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_START | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x65 ('e')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_START | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x66 ('f')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_START | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x67 ('g')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_START | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x68 ('h')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_START | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x69 ('i')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_START | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x6A ('j')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_START | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x6B ('k')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_START | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x6C ('l')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_START | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x6D ('m')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_START | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x6E ('n')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_START | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x6F ('o')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_START | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x70 ('p')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_START | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x71 ('q')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_START | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x72 ('r')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_START | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x73 ('s')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_START | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x74 ('t')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_START | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x75 ('u')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_START | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x76 ('v')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_START | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x77 ('w')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_START | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x78 ('x')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_START | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x79 ('y')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_START | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x7A ('z')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET | jsutil_CTYPE_UNESCAPED_CHAR | jsutil_CTYPE_IDENTIFIER_START | jsutil_CTYPE_IDENTIFIER_PART,
    /* 0x7B ('{')  */ 0,
    /* 0x7C ('|')  */ 0,
    /* 0x7D ('}')  */ 0,
    /* 0x7E ('~')  */ jsutil_CTYPE_UNESCAPED_URI_SET | jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET,
    /* 0x7F (DEL)  */ 0
};

/* Keys=20, Rows=32, Cells=32, Shift=9, UsedRowRate=62.50%, MaxCellsPerCol=2, AverageCellsPerCol=1.11 */
#define jsutil_WHITE_SPACE_HASH_SHIFT 9
#define jsutil_WHITE_SPACE_HASH_MASK 0x001f
SII_PRIVATE SII_ROM jsutil_hash_cell cJsutil_NonASCIIWhiteSpaceHash[32] = {
    {0xfeff, 0x0003},{0xfffe,-0x0001},{0x180e,-0x0001},{0x00a0,-0x0001},
    {0x3000,-0x0001},{0x0000,-0x0002},{0x0000,-0x0002},{0x0000,-0x0002},
    {0x0000,-0x0002},{0x0000,-0x0002},{0x0000,-0x0002},{0x1680,-0x0001},
    {0x0000,-0x0002},{0x0000,-0x0002},{0x0000,-0x0002},{0x205f,-0x0001},
    {0x2000,-0x0001},{0x2001,-0x0001},{0x2002,-0x0001},{0x2003,-0x0001},
    {0x2004,-0x0001},{0x2005,-0x0001},{0x2006,-0x0001},{0x2007,-0x0001},
    {0x2008, 0x0004},{0x2009,-0x0001},{0x200a,-0x0001},{0x200b,-0x0001},
    {0x0000,-0x0002},{0x0000,-0x0002},{0x0000,-0x0002},{0x202f,-0x0001}
};

sii_bool
jsutil_is_nonascii_WhiteSpace(sii_int in_c)
{
    sii_int i;

    i = ((in_c >> jsutil_WHITE_SPACE_HASH_SHIFT) ^ in_c) & jsutil_WHITE_SPACE_HASH_MASK;
    do {
        if (in_c == cJsutil_NonASCIIWhiteSpaceHash[i].fKey) {
            return sii_true;
        }
        i = cJsutil_NonASCIIWhiteSpaceHash[i].fNext;
    } while (i >= 0);
    return sii_false;
}

/* This table is based on BMP (Basic Multilingual Plane) of Unicode 5.1. */
SII_PRIVATE SII_ROM sii_wchar cJsutil_NonASCIIIdentifierStartRange[][2] = {
    {0x00aa,0x00aa},{0x00b5,0x00b5},{0x00ba,0x00ba},{0x00c0,0x00d6},{0x00d8,0x00f6},{0x00f8,0x02c1},{0x02c6,0x02d1},{0x02e0,0x02e4},
    {0x02ec,0x02ec},{0x02ee,0x02ee},{0x0370,0x0374},{0x0376,0x0377},{0x037a,0x037d},{0x0386,0x0386},{0x0388,0x038a},{0x038c,0x038c},
    {0x038e,0x03a1},{0x03a3,0x03f5},{0x03f7,0x0481},{0x048a,0x0523},{0x0531,0x0556},{0x0559,0x0559},{0x0561,0x0587},{0x05d0,0x05ea},
    {0x05f0,0x05f2},{0x0621,0x064a},{0x066e,0x066f},{0x0671,0x06d3},{0x06d5,0x06d5},{0x06e5,0x06e6},{0x06ee,0x06ef},{0x06fa,0x06fc},
    {0x06ff,0x06ff},{0x0710,0x0710},{0x0712,0x072f},{0x074d,0x07a5},{0x07b1,0x07b1},{0x07ca,0x07ea},{0x07f4,0x07f5},{0x07fa,0x07fa},
    {0x0904,0x0939},{0x093d,0x093d},{0x0950,0x0950},{0x0958,0x0961},{0x0971,0x0972},{0x097b,0x097f},{0x0985,0x098c},{0x098f,0x0990},
    {0x0993,0x09a8},{0x09aa,0x09b0},{0x09b2,0x09b2},{0x09b6,0x09b9},{0x09bd,0x09bd},{0x09ce,0x09ce},{0x09dc,0x09dd},{0x09df,0x09e1},
    {0x09f0,0x09f1},{0x0a05,0x0a0a},{0x0a0f,0x0a10},{0x0a13,0x0a28},{0x0a2a,0x0a30},{0x0a32,0x0a33},{0x0a35,0x0a36},{0x0a38,0x0a39},
    {0x0a59,0x0a5c},{0x0a5e,0x0a5e},{0x0a72,0x0a74},{0x0a85,0x0a8d},{0x0a8f,0x0a91},{0x0a93,0x0aa8},{0x0aaa,0x0ab0},{0x0ab2,0x0ab3},
    {0x0ab5,0x0ab9},{0x0abd,0x0abd},{0x0ad0,0x0ad0},{0x0ae0,0x0ae1},{0x0b05,0x0b0c},{0x0b0f,0x0b10},{0x0b13,0x0b28},{0x0b2a,0x0b30},
    {0x0b32,0x0b33},{0x0b35,0x0b39},{0x0b3d,0x0b3d},{0x0b5c,0x0b5d},{0x0b5f,0x0b61},{0x0b71,0x0b71},{0x0b83,0x0b83},{0x0b85,0x0b8a},
    {0x0b8e,0x0b90},{0x0b92,0x0b95},{0x0b99,0x0b9a},{0x0b9c,0x0b9c},{0x0b9e,0x0b9f},{0x0ba3,0x0ba4},{0x0ba8,0x0baa},{0x0bae,0x0bb9},
    {0x0bd0,0x0bd0},{0x0c05,0x0c0c},{0x0c0e,0x0c10},{0x0c12,0x0c28},{0x0c2a,0x0c33},{0x0c35,0x0c39},{0x0c3d,0x0c3d},{0x0c58,0x0c59},
    {0x0c60,0x0c61},{0x0c85,0x0c8c},{0x0c8e,0x0c90},{0x0c92,0x0ca8},{0x0caa,0x0cb3},{0x0cb5,0x0cb9},{0x0cbd,0x0cbd},{0x0cde,0x0cde},
    {0x0ce0,0x0ce1},{0x0d05,0x0d0c},{0x0d0e,0x0d10},{0x0d12,0x0d28},{0x0d2a,0x0d39},{0x0d3d,0x0d3d},{0x0d60,0x0d61},{0x0d7a,0x0d7f},
    {0x0d85,0x0d96},{0x0d9a,0x0db1},{0x0db3,0x0dbb},{0x0dbd,0x0dbd},{0x0dc0,0x0dc6},{0x0e01,0x0e30},{0x0e32,0x0e33},{0x0e40,0x0e46},
    {0x0e81,0x0e82},{0x0e84,0x0e84},{0x0e87,0x0e88},{0x0e8a,0x0e8a},{0x0e8d,0x0e8d},{0x0e94,0x0e97},{0x0e99,0x0e9f},{0x0ea1,0x0ea3},
    {0x0ea5,0x0ea5},{0x0ea7,0x0ea7},{0x0eaa,0x0eab},{0x0ead,0x0eb0},{0x0eb2,0x0eb3},{0x0ebd,0x0ebd},{0x0ec0,0x0ec4},{0x0ec6,0x0ec6},
    {0x0edc,0x0edd},{0x0f00,0x0f00},{0x0f40,0x0f47},{0x0f49,0x0f6c},{0x0f88,0x0f8b},{0x1000,0x102a},{0x103f,0x103f},{0x1050,0x1055},
    {0x105a,0x105d},{0x1061,0x1061},{0x1065,0x1066},{0x106e,0x1070},{0x1075,0x1081},{0x108e,0x108e},{0x10a0,0x10c5},{0x10d0,0x10fa},
    {0x10fc,0x10fc},{0x1100,0x1159},{0x115f,0x11a2},{0x11a8,0x11f9},{0x1200,0x1248},{0x124a,0x124d},{0x1250,0x1256},{0x1258,0x1258},
    {0x125a,0x125d},{0x1260,0x1288},{0x128a,0x128d},{0x1290,0x12b0},{0x12b2,0x12b5},{0x12b8,0x12be},{0x12c0,0x12c0},{0x12c2,0x12c5},
    {0x12c8,0x12d6},{0x12d8,0x1310},{0x1312,0x1315},{0x1318,0x135a},{0x1380,0x138f},{0x13a0,0x13f4},{0x1401,0x166c},{0x166f,0x1676},
    {0x1681,0x169a},{0x16a0,0x16ea},{0x16ee,0x16f0},{0x1700,0x170c},{0x170e,0x1711},{0x1720,0x1731},{0x1740,0x1751},{0x1760,0x176c},
    {0x176e,0x1770},{0x1780,0x17b3},{0x17d7,0x17d7},{0x17dc,0x17dc},{0x1820,0x1877},{0x1880,0x18a8},{0x18aa,0x18aa},{0x1900,0x191c},
    {0x1950,0x196d},{0x1970,0x1974},{0x1980,0x19a9},{0x19c1,0x19c7},{0x1a00,0x1a16},{0x1b05,0x1b33},{0x1b45,0x1b4b},{0x1b83,0x1ba0},
    {0x1bae,0x1baf},{0x1c00,0x1c23},{0x1c4d,0x1c4f},{0x1c5a,0x1c7d},{0x1d00,0x1dbf},{0x1e00,0x1f15},{0x1f18,0x1f1d},{0x1f20,0x1f45},
    {0x1f48,0x1f4d},{0x1f50,0x1f57},{0x1f59,0x1f59},{0x1f5b,0x1f5b},{0x1f5d,0x1f5d},{0x1f5f,0x1f7d},{0x1f80,0x1fb4},{0x1fb6,0x1fbc},
    {0x1fbe,0x1fbe},{0x1fc2,0x1fc4},{0x1fc6,0x1fcc},{0x1fd0,0x1fd3},{0x1fd6,0x1fdb},{0x1fe0,0x1fec},{0x1ff2,0x1ff4},{0x1ff6,0x1ffc},
    {0x2071,0x2071},{0x207f,0x207f},{0x2090,0x2094},{0x2102,0x2102},{0x2107,0x2107},{0x210a,0x2113},{0x2115,0x2115},{0x2119,0x211d},
    {0x2124,0x2124},{0x2126,0x2126},{0x2128,0x2128},{0x212a,0x212d},{0x212f,0x2139},{0x213c,0x213f},{0x2145,0x2149},{0x214e,0x214e},
    {0x2160,0x2188},{0x2c00,0x2c2e},{0x2c30,0x2c5e},{0x2c60,0x2c6f},{0x2c71,0x2c7d},{0x2c80,0x2ce4},{0x2d00,0x2d25},{0x2d30,0x2d65},
    {0x2d6f,0x2d6f},{0x2d80,0x2d96},{0x2da0,0x2da6},{0x2da8,0x2dae},{0x2db0,0x2db6},{0x2db8,0x2dbe},{0x2dc0,0x2dc6},{0x2dc8,0x2dce},
    {0x2dd0,0x2dd6},{0x2dd8,0x2dde},{0x2e2f,0x2e2f},{0x3005,0x3007},{0x3021,0x3029},{0x3031,0x3035},{0x3038,0x303c},{0x3041,0x3096},
    {0x309d,0x309f},{0x30a1,0x30fa},{0x30fc,0x30ff},{0x3105,0x312d},{0x3131,0x318e},{0x31a0,0x31b7},{0x31f0,0x31ff},{0x3400,0x4db5},
    {0x4e00,0x9fc3},{0xa000,0xa48c},{0xa500,0xa60c},{0xa610,0xa61f},{0xa62a,0xa62b},{0xa640,0xa65f},{0xa662,0xa66e},{0xa67f,0xa697},
    {0xa717,0xa71f},{0xa722,0xa788},{0xa78b,0xa78c},{0xa7fb,0xa801},{0xa803,0xa805},{0xa807,0xa80a},{0xa80c,0xa822},{0xa840,0xa873},
    {0xa882,0xa8b3},{0xa90a,0xa925},{0xa930,0xa946},{0xaa00,0xaa28},{0xaa40,0xaa42},{0xaa44,0xaa4b},{0xac00,0xd7a3},{0xf900,0xfa2d},
    {0xfa30,0xfa6a},{0xfa70,0xfad9},{0xfb00,0xfb06},{0xfb13,0xfb17},{0xfb1d,0xfb1d},{0xfb1f,0xfb28},{0xfb2a,0xfb36},{0xfb38,0xfb3c},
    {0xfb3e,0xfb3e},{0xfb40,0xfb41},{0xfb43,0xfb44},{0xfb46,0xfbb1},{0xfbd3,0xfd3d},{0xfd50,0xfd8f},{0xfd92,0xfdc7},{0xfdf0,0xfdfb},
    {0xfe70,0xfe74},{0xfe76,0xfefc},{0xff21,0xff3a},{0xff41,0xff5a},{0xff66,0xffbe},{0xffc2,0xffc7},{0xffca,0xffcf},{0xffd2,0xffd7},
    {0xffda,0xffdc}
};

/* This table is based on BMP (Basic Multilingual Plane) of Unicode 5.1. */
SII_PRIVATE SII_ROM sii_wchar cJsutil_NonASCIIIdentifierPartRange[][2] = {
    {0x00aa,0x00aa},{0x00b5,0x00b5},{0x00ba,0x00ba},{0x00c0,0x00d6},{0x00d8,0x00f6},{0x00f8,0x02c1},{0x02c6,0x02d1},{0x02e0,0x02e4},
    {0x02ec,0x02ec},{0x02ee,0x02ee},{0x0300,0x0374},{0x0376,0x0377},{0x037a,0x037d},{0x0386,0x0386},{0x0388,0x038a},{0x038c,0x038c},
    {0x038e,0x03a1},{0x03a3,0x03f5},{0x03f7,0x0481},{0x0483,0x0487},{0x048a,0x0523},{0x0531,0x0556},{0x0559,0x0559},{0x0561,0x0587},
    {0x0591,0x05bd},{0x05bf,0x05bf},{0x05c1,0x05c2},{0x05c4,0x05c5},{0x05c7,0x05c7},{0x05d0,0x05ea},{0x05f0,0x05f2},{0x0610,0x061a},
    {0x0621,0x065e},{0x0660,0x0669},{0x066e,0x06d3},{0x06d5,0x06dc},{0x06df,0x06e8},{0x06ea,0x06fc},{0x06ff,0x06ff},{0x0710,0x074a},
    {0x074d,0x07b1},{0x07c0,0x07f5},{0x07fa,0x07fa},{0x0901,0x0939},{0x093c,0x094d},{0x0950,0x0954},{0x0958,0x0963},{0x0966,0x096f},
    {0x0971,0x0972},{0x097b,0x097f},{0x0981,0x0983},{0x0985,0x098c},{0x098f,0x0990},{0x0993,0x09a8},{0x09aa,0x09b0},{0x09b2,0x09b2},
    {0x09b6,0x09b9},{0x09bc,0x09c4},{0x09c7,0x09c8},{0x09cb,0x09ce},{0x09d7,0x09d7},{0x09dc,0x09dd},{0x09df,0x09e3},{0x09e6,0x09f1},
    {0x0a01,0x0a03},{0x0a05,0x0a0a},{0x0a0f,0x0a10},{0x0a13,0x0a28},{0x0a2a,0x0a30},{0x0a32,0x0a33},{0x0a35,0x0a36},{0x0a38,0x0a39},
    {0x0a3c,0x0a3c},{0x0a3e,0x0a42},{0x0a47,0x0a48},{0x0a4b,0x0a4d},{0x0a51,0x0a51},{0x0a59,0x0a5c},{0x0a5e,0x0a5e},{0x0a66,0x0a75},
    {0x0a81,0x0a83},{0x0a85,0x0a8d},{0x0a8f,0x0a91},{0x0a93,0x0aa8},{0x0aaa,0x0ab0},{0x0ab2,0x0ab3},{0x0ab5,0x0ab9},{0x0abc,0x0ac5},
    {0x0ac7,0x0ac9},{0x0acb,0x0acd},{0x0ad0,0x0ad0},{0x0ae0,0x0ae3},{0x0ae6,0x0aef},{0x0b01,0x0b03},{0x0b05,0x0b0c},{0x0b0f,0x0b10},
    {0x0b13,0x0b28},{0x0b2a,0x0b30},{0x0b32,0x0b33},{0x0b35,0x0b39},{0x0b3c,0x0b44},{0x0b47,0x0b48},{0x0b4b,0x0b4d},{0x0b56,0x0b57},
    {0x0b5c,0x0b5d},{0x0b5f,0x0b63},{0x0b66,0x0b6f},{0x0b71,0x0b71},{0x0b82,0x0b83},{0x0b85,0x0b8a},{0x0b8e,0x0b90},{0x0b92,0x0b95},
    {0x0b99,0x0b9a},{0x0b9c,0x0b9c},{0x0b9e,0x0b9f},{0x0ba3,0x0ba4},{0x0ba8,0x0baa},{0x0bae,0x0bb9},{0x0bbe,0x0bc2},{0x0bc6,0x0bc8},
    {0x0bca,0x0bcd},{0x0bd0,0x0bd0},{0x0bd7,0x0bd7},{0x0be6,0x0bef},{0x0c01,0x0c03},{0x0c05,0x0c0c},{0x0c0e,0x0c10},{0x0c12,0x0c28},
    {0x0c2a,0x0c33},{0x0c35,0x0c39},{0x0c3d,0x0c44},{0x0c46,0x0c48},{0x0c4a,0x0c4d},{0x0c55,0x0c56},{0x0c58,0x0c59},{0x0c60,0x0c63},
    {0x0c66,0x0c6f},{0x0c82,0x0c83},{0x0c85,0x0c8c},{0x0c8e,0x0c90},{0x0c92,0x0ca8},{0x0caa,0x0cb3},{0x0cb5,0x0cb9},{0x0cbc,0x0cc4},
    {0x0cc6,0x0cc8},{0x0cca,0x0ccd},{0x0cd5,0x0cd6},{0x0cde,0x0cde},{0x0ce0,0x0ce3},{0x0ce6,0x0cef},{0x0d02,0x0d03},{0x0d05,0x0d0c},
    {0x0d0e,0x0d10},{0x0d12,0x0d28},{0x0d2a,0x0d39},{0x0d3d,0x0d44},{0x0d46,0x0d48},{0x0d4a,0x0d4d},{0x0d57,0x0d57},{0x0d60,0x0d63},
    {0x0d66,0x0d6f},{0x0d7a,0x0d7f},{0x0d82,0x0d83},{0x0d85,0x0d96},{0x0d9a,0x0db1},{0x0db3,0x0dbb},{0x0dbd,0x0dbd},{0x0dc0,0x0dc6},
    {0x0dca,0x0dca},{0x0dcf,0x0dd4},{0x0dd6,0x0dd6},{0x0dd8,0x0ddf},{0x0df2,0x0df3},{0x0e01,0x0e3a},{0x0e40,0x0e4e},{0x0e50,0x0e59},
    {0x0e81,0x0e82},{0x0e84,0x0e84},{0x0e87,0x0e88},{0x0e8a,0x0e8a},{0x0e8d,0x0e8d},{0x0e94,0x0e97},{0x0e99,0x0e9f},{0x0ea1,0x0ea3},
    {0x0ea5,0x0ea5},{0x0ea7,0x0ea7},{0x0eaa,0x0eab},{0x0ead,0x0eb9},{0x0ebb,0x0ebd},{0x0ec0,0x0ec4},{0x0ec6,0x0ec6},{0x0ec8,0x0ecd},
    {0x0ed0,0x0ed9},{0x0edc,0x0edd},{0x0f00,0x0f00},{0x0f18,0x0f19},{0x0f20,0x0f29},{0x0f35,0x0f35},{0x0f37,0x0f37},{0x0f39,0x0f39},
    {0x0f3e,0x0f47},{0x0f49,0x0f6c},{0x0f71,0x0f84},{0x0f86,0x0f8b},{0x0f90,0x0f97},{0x0f99,0x0fbc},{0x0fc6,0x0fc6},{0x1000,0x1049},
    {0x1050,0x1099},{0x10a0,0x10c5},{0x10d0,0x10fa},{0x10fc,0x10fc},{0x1100,0x1159},{0x115f,0x11a2},{0x11a8,0x11f9},{0x1200,0x1248},
    {0x124a,0x124d},{0x1250,0x1256},{0x1258,0x1258},{0x125a,0x125d},{0x1260,0x1288},{0x128a,0x128d},{0x1290,0x12b0},{0x12b2,0x12b5},
    {0x12b8,0x12be},{0x12c0,0x12c0},{0x12c2,0x12c5},{0x12c8,0x12d6},{0x12d8,0x1310},{0x1312,0x1315},{0x1318,0x135a},{0x135f,0x135f},
    {0x1380,0x138f},{0x13a0,0x13f4},{0x1401,0x166c},{0x166f,0x1676},{0x1681,0x169a},{0x16a0,0x16ea},{0x16ee,0x16f0},{0x1700,0x170c},
    {0x170e,0x1714},{0x1720,0x1734},{0x1740,0x1753},{0x1760,0x176c},{0x176e,0x1770},{0x1772,0x1773},{0x1780,0x17b3},{0x17b6,0x17d3},
    {0x17d7,0x17d7},{0x17dc,0x17dd},{0x17e0,0x17e9},{0x180b,0x180d},{0x1810,0x1819},{0x1820,0x1877},{0x1880,0x18aa},{0x1900,0x191c},
    {0x1920,0x192b},{0x1930,0x193b},{0x1946,0x196d},{0x1970,0x1974},{0x1980,0x19a9},{0x19b0,0x19c9},{0x19d0,0x19d9},{0x1a00,0x1a1b},
    {0x1b00,0x1b4b},{0x1b50,0x1b59},{0x1b6b,0x1b73},{0x1b80,0x1baa},{0x1bae,0x1bb9},{0x1c00,0x1c37},{0x1c40,0x1c49},{0x1c4d,0x1c7d},
    {0x1d00,0x1de6},{0x1dfe,0x1f15},{0x1f18,0x1f1d},{0x1f20,0x1f45},{0x1f48,0x1f4d},{0x1f50,0x1f57},{0x1f59,0x1f59},{0x1f5b,0x1f5b},
    {0x1f5d,0x1f5d},{0x1f5f,0x1f7d},{0x1f80,0x1fb4},{0x1fb6,0x1fbc},{0x1fbe,0x1fbe},{0x1fc2,0x1fc4},{0x1fc6,0x1fcc},{0x1fd0,0x1fd3},
    {0x1fd6,0x1fdb},{0x1fe0,0x1fec},{0x1ff2,0x1ff4},{0x1ff6,0x1ffc},{0x203f,0x2040},{0x2054,0x2054},{0x2071,0x2071},{0x207f,0x207f},
    {0x2090,0x2094},{0x20d0,0x20dc},{0x20e1,0x20e1},{0x20e5,0x20f0},{0x2102,0x2102},{0x2107,0x2107},{0x210a,0x2113},{0x2115,0x2115},
    {0x2119,0x211d},{0x2124,0x2124},{0x2126,0x2126},{0x2128,0x2128},{0x212a,0x212d},{0x212f,0x2139},{0x213c,0x213f},{0x2145,0x2149},
    {0x214e,0x214e},{0x2160,0x2188},{0x2c00,0x2c2e},{0x2c30,0x2c5e},{0x2c60,0x2c6f},{0x2c71,0x2c7d},{0x2c80,0x2ce4},{0x2d00,0x2d25},
    {0x2d30,0x2d65},{0x2d6f,0x2d6f},{0x2d80,0x2d96},{0x2da0,0x2da6},{0x2da8,0x2dae},{0x2db0,0x2db6},{0x2db8,0x2dbe},{0x2dc0,0x2dc6},
    {0x2dc8,0x2dce},{0x2dd0,0x2dd6},{0x2dd8,0x2dde},{0x2de0,0x2dff},{0x2e2f,0x2e2f},{0x3005,0x3007},{0x3021,0x302f},{0x3031,0x3035},
    {0x3038,0x303c},{0x3041,0x3096},{0x3099,0x309a},{0x309d,0x309f},{0x30a1,0x30fa},{0x30fc,0x30ff},{0x3105,0x312d},{0x3131,0x318e},
    {0x31a0,0x31b7},{0x31f0,0x31ff},{0x3400,0x4db5},{0x4e00,0x9fc3},{0xa000,0xa48c},{0xa500,0xa60c},{0xa610,0xa62b},{0xa640,0xa65f},
    {0xa662,0xa66f},{0xa67c,0xa67d},{0xa67f,0xa697},{0xa717,0xa71f},{0xa722,0xa788},{0xa78b,0xa78c},{0xa7fb,0xa827},{0xa840,0xa873},
    {0xa880,0xa8c4},{0xa8d0,0xa8d9},{0xa900,0xa92d},{0xa930,0xa953},{0xaa00,0xaa36},{0xaa40,0xaa4d},{0xaa50,0xaa59},{0xac00,0xd7a3},
    {0xf900,0xfa2d},{0xfa30,0xfa6a},{0xfa70,0xfad9},{0xfb00,0xfb06},{0xfb13,0xfb17},{0xfb1d,0xfb28},{0xfb2a,0xfb36},{0xfb38,0xfb3c},
    {0xfb3e,0xfb3e},{0xfb40,0xfb41},{0xfb43,0xfb44},{0xfb46,0xfbb1},{0xfbd3,0xfd3d},{0xfd50,0xfd8f},{0xfd92,0xfdc7},{0xfdf0,0xfdfb},
    {0xfe00,0xfe0f},{0xfe20,0xfe26},{0xfe33,0xfe34},{0xfe4d,0xfe4f},{0xfe70,0xfe74},{0xfe76,0xfefc},{0xff10,0xff19},{0xff21,0xff3a},
    {0xff3f,0xff3f},{0xff41,0xff5a},{0xff66,0xffbe},{0xffc2,0xffc7},{0xffca,0xffcf},{0xffd2,0xffd7},{0xffda,0xffdc}
};

sii_bool
jsutil_is_nonascii_IdentifierStart(sii_int in_c)
{
    sii_int top, middle, bottom;

    top = 0; bottom = SII_ARRAYSIZE(cJsutil_NonASCIIIdentifierStartRange) - 1;
    while (top <= bottom) {
        middle = (top + bottom) / 2;
        if (in_c < cJsutil_NonASCIIIdentifierStartRange[middle][0]) {
            bottom = middle - 1;
        } else if (in_c > cJsutil_NonASCIIIdentifierStartRange[middle][1]) {
            top = middle + 1;
        } else {
            return sii_true;
        }
    }
    return sii_false;
}

sii_bool
jsutil_is_nonascii_IdentifierPart(sii_int in_c)
{
    sii_int top, middle, bottom;

    top = 0; bottom = SII_ARRAYSIZE(cJsutil_NonASCIIIdentifierPartRange) - 1;
    while (top <= bottom) {
        middle = (top + bottom) / 2;
        if (in_c < cJsutil_NonASCIIIdentifierPartRange[middle][0]) {
            bottom = middle - 1;
        } else if (in_c > cJsutil_NonASCIIIdentifierPartRange[middle][1]) {
            top = middle + 1;
        } else {
            return sii_true;
        }
    }
    return sii_false;
}

/* ECMA262 3rd Substring Operations */

void
jsutil_trim_left_WhiteSpace(sii_wchar **inout_s, sii_int *inout_chars)
{
    sii_wchar *s;
    sii_int chars;

    s = *inout_s; chars = *inout_chars;
    while (chars > 0) {
        if (!jsutil_is_WhiteSpace(*s)) {
            break;
        }
        SII_UC_SS_INC(s, chars);
    }
    *inout_s = s; *inout_chars = chars;
}

void
jsutil_trim_right_WhiteSpace(sii_wchar **inout_s, sii_int *inout_chars)
{
    sii_wchar *s, *t;
    sii_int chars;

    s = *inout_s; chars = *inout_chars;
    if (chars > 0) {
        t = s + chars;
        while (chars > 0) {
            t--;
            if (!jsutil_is_WhiteSpace(*t)) {
                break;
            }
            chars--;
        }
    }
    *inout_s = s; *inout_chars = chars;
}

void
jsutil_trim_WhiteSpace(sii_wchar **inout_s, sii_int *inout_chars)
{
    jsutil_trim_left_WhiteSpace(inout_s, inout_chars);
    jsutil_trim_right_WhiteSpace(inout_s, inout_chars);
}

void
jsutil_trim_left_LineTerminator(sii_wchar **inout_s, sii_int *inout_chars)
{
    sii_wchar *s;
    sii_int chars;

    s = *inout_s; chars = *inout_chars;
    while (chars > 0) {
        if (!jsutil_is_LineTerminator(*s)) {
            break;
        }
        SII_UC_SS_INC(s, chars);
    }
    *inout_s = s; *inout_chars = chars;
}

void
jsutil_trim_right_LineTerminator(sii_wchar **inout_s, sii_int *inout_chars)
{
    sii_wchar *s, *t;
    sii_int chars;

    s = *inout_s; chars = *inout_chars;
    if (chars > 0) {
        t = s + chars;
        while (chars > 0) {
            t--;
            if (!jsutil_is_LineTerminator(*t)) {
                break;
            }
            chars--;
        }
    }
    *inout_s = s; *inout_chars = chars;
}

void
jsutil_trim_LineTerminator(sii_wchar **inout_s, sii_int *inout_chars)
{
    jsutil_trim_left_LineTerminator(inout_s, inout_chars);
    jsutil_trim_right_LineTerminator(inout_s, inout_chars);
}

void
jsutil_trim_left_StrWhiteSpaceChar(sii_wchar **inout_s, sii_int *inout_chars)
{
    sii_wchar *s;
    sii_int chars;

    s = *inout_s; chars = *inout_chars;
    while (chars > 0) {
        if (!jsutil_is_StrWhiteSpaceChar(*s)) {
            break;
        }
        SII_UC_SS_INC(s, chars);
    }
    *inout_s = s; *inout_chars = chars;
}

void
jsutil_trim_right_StrWhiteSpaceChar(sii_wchar **inout_s, sii_int *inout_chars)
{
    sii_wchar *s, *t;
    sii_int chars;

    s = *inout_s; chars = *inout_chars;
    if (chars > 0) {
        t = s + chars;
        while (chars > 0) {
            t--;
            if (!jsutil_is_StrWhiteSpaceChar(*t)) {
                break;
            }
            chars--;
        }
    }
    *inout_s = s; *inout_chars = chars;
}

void
jsutil_trim_StrWhiteSpaceChar(sii_wchar **inout_s, sii_int *inout_chars)
{
    jsutil_trim_left_StrWhiteSpaceChar(inout_s, inout_chars);
    jsutil_trim_right_StrWhiteSpaceChar(inout_s, inout_chars);
}
