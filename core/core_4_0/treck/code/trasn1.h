/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001, 2002.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description:  ASN.1  structures and definitions
 * Filename:     trasn1.h
 * Author:       Leonard
 * Date Created: 12/04/01
 *
 * Modification History
 * Date:     $Date:   Sep 19 2002 16:01:16  $
 * Version:  $Revision:   1.0  $
 * Release:  $ProjectRevision: 3.0.1.22 $
 *
 */ 
/*
 * Definitions for Abstract Syntax Notation One, ASN.1
 * As defined in ISO/IS 8824 and ISO/IS 8825
 *
 */
/***********************************************************
	Copyright 1988, 1989 by Carnegie Mellon University

                      All Rights Reserved

Permission to use, copy, modify, and distribute this software and its 
documentation for any purpose and without fee is hereby granted, 
provided that the above copyright notice appear in all copies and that
both that copyright notice and this permission notice appear in 
supporting documentation, and that the name of CMU not be
used in advertising or publicity pertaining to distribution of the
software without specific, written prior permission.  

CMU DISCLAIMS ALL WARRANTIES WITH REGARD TO THIS SOFTWARE, INCLUDING
ALL IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS, IN NO EVENT SHALL
CMU BE LIABLE FOR ANY SPECIAL, INDIRECT OR CONSEQUENTIAL DAMAGES OR
ANY DAMAGES WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS,
WHETHER IN AN ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION,
ARISING OUT OF OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS
SOFTWARE.
******************************************************************/

#ifndef _TRASN1_H_
#define _TRASN1_H_

#ifdef __cplusplus
extern "C" {
#endif

#ifndef OID_DEFINED
#define OID_DEFINED

#ifdef EIGHTBIT_SUBIDS
typedef unsigned char oid;
#define MAX_SUBID       0xFF
#else /* EIGHTBIT_SUBIDS */
typedef unsigned long oid;
#define MAX_SUBID       (unsigned long)0xFFFFFFFFL
#endif /* EIGHTBIT_SUBIDS */
#endif /* OID_DEFINED */

#define MAX_OID_LEN	    64  /* max subid's in an oid */

#ifndef MAX_STRING_LEN
#define MAX_STRING_LEN  256
#endif /* MAX_STRING_LEN */



#define ASN_BOOLEAN     (0x01)
#define ASN_INTEGER     (0x02)
#define ASN_BIT_STR     (0x03)
#define ASN_OCTET_STR   (0x04)
#define ASN_NULL        (0x05)
#define ASN_OBJECT_ID   (0x06)
#define ASN_SEQUENCE    (0x10)
#define ASN_SET         (0x11)

#define ASN_UNIVERSAL   (0x00)
#define ASN_APPLICATION (0x40)
#define ASN_CONTEXT     (0x80)
#define ASN_PRIVATE     (0xC0)

#define ASN_PRIMITIVE   (0x00)
#define ASN_CONSTRUCTOR	(0x20)

#define ASN_LONG_LEN    (0x80)
#define ASN_EXTENSION_ID        (0x1F)
#define ASN_BIT8        (0x80)

#define IS_CONSTRUCTOR(byte)    ((byte) & ASN_CONSTRUCTOR)
#define IS_EXTENSION_ID(byte) \
    (((byte) & ASN_EXTENSION_ID) == ASN_EXTENSION_ID)

struct counter64
{
    unsigned long high;
    unsigned long low;
};

extern unsigned char *asn_build_header (
    unsigned char *data, int *datalength, unsigned char type, int length);
extern unsigned char *asn_build_int (
    unsigned char *data, int *datalength, unsigned char type, long *intp,
    int intsize);
extern unsigned char *asn_build_int_short (
    unsigned char *data, int *datalength, unsigned char type, int *intp,
    int intsize);
extern unsigned char *asn_build_length (
    unsigned char *data, int *datalength, int length);
extern unsigned char *asn_build_null (
    unsigned char *data, int *datalength, unsigned char type);
extern unsigned char *asn_build_objid (
    unsigned char *data, int *datalength, unsigned char type, oid * objid,
    int objidlength);
extern unsigned char *asn_build_sequence (
    unsigned char *data, int *datalength, unsigned char type, int length);
extern unsigned char *asn_build_string (
    unsigned char *data, int *datalength, unsigned char type,
    unsigned char *string, int strlength);
extern unsigned char *asn_build_unsigned_int (
    unsigned char *data, int *datalength, unsigned char type,
    unsigned long *intp, int intsize);
extern unsigned char *asn_build_unsigned_int64 (
    unsigned char *data, int *datalength, unsigned char type,
    struct counter64 *cp, int countersize);
extern unsigned char *asn_parse_header (
    unsigned char *data, int *datalength, unsigned char *type);
extern unsigned char *asn_parse_int (
    unsigned char *data, int *datalength, unsigned char *type, long *intp,
    int intsize);
extern unsigned char *asn_parse_int_short (
    unsigned char *data, int *datalength, unsigned char *type, int *intp,
    int intsize);
extern unsigned char *asn_parse_length (
    unsigned char *data, unsigned long *length);
extern unsigned char *asn_parse_null (
    unsigned char *data, int *datalength, unsigned char *type);
extern unsigned char *asn_parse_objid (
    unsigned char *data, int *datalength, unsigned char *type, oid * objid,
    int *objidlength);
extern unsigned char *asn_parse_string (
    unsigned char *data, int *datalength, unsigned char *type,
    unsigned char *string, int *strlength);
extern unsigned char *asn_parse_unsigned_int (
    unsigned char *data, int *datalength, unsigned char *type,
    unsigned long *intp, int intsize);
extern unsigned char *asn_parse_unsigned_int64 (
    unsigned char *data, int *datalength, unsigned char *type,
    struct counter64 *cp, int countersize);

#ifdef __cplusplus
}
#endif

#endif /* #ifndef _TRASN1_H_ */
