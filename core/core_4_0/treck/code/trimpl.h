/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001, 2002.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description:  Agent implementation specific definitions and structs
 * Filename:     trimpl.h
 * Author:       Leonard
 * Date Created: 12/04/01
 *
 * Modification History
 * Date:     $Date:   Sep 19 2002 16:01:18  $
 * Version:  $Revision:   1.0  $
 * Release:  $ProjectRevision: 3.0.1.22 $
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

#ifndef _TRIMPL_H_
#define _TRIMPL_H_

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Error codes:
 * These must not clash with SNMP error codes (all positive).
 */
#define TM_SNMP_PARSE_ERROR             -1
#define TM_SNMP_BUILD_ERROR             -2

#define TM_SNMP_COMMUNITY_MAX_LEN       64
#define TM_SNMP_MAX_NAME_LEN            128 /* number subid's in objid */
#define TM_SNMP_MAX_PACKET_LEN          4500

#ifndef NULL
#define NULL    0
#endif /* NULL */

#ifndef TRUE
#define TRUE    1
#endif /* TRUE */

#ifndef FALSE
#define FALSE   0
#endif /* FALSE */


typedef struct tsSnmpVariableList
{
    struct tsSnmpVariableList *next_variable;   /* NULL for last variable */
    oid *svlName;               /* Object identifier of variable */
    union
    {                           /* value of variable */
        long *svlInteger;
        unsigned char *svlString;
        oid *svlObjid;
    } svlVal;
    int svlValLen;
    int svlNameLen;             /* number of subid's in name */
    unsigned char svlType;      /* ASN type of variable */
    char svlPad[3];             /* pad to 32-bit address boundary */
} ttSnmpVariableList;

typedef struct tsSnmpPdu
{
    struct tsSnmpVariableList *spduVariables;
    unsigned char *spduCommunity;   /* community for outgoing requests. */
    oid *spduEnterprise;            /* trap System OID */
    unsigned long spduReqId;        /* Request id */
    unsigned long spduErrStat;      /* Error status */
    unsigned long spduErrIndex;     /* Error index */
    unsigned long spduAgentAddr;    /* address of object generating trap */
    unsigned long spduTime;         /* Uptime */
    int spduCommand;                /* Type of this PDU */
    int spduCommunityLen;           /* Length of community name. */
    int spduEnterpriseLen;          /* length of trap System OID */
    int spduTrapType;               /* trap type */
    int spduSpecificType;           /* specific type */
} ttSnmpPdu;

typedef struct tsSnmpPacketInfo
{
    unsigned char *spiPacketEnd;
    long spiVersion;
    int spiCommunityLen;
    int spiCommunityId;

    /* community based authentication */
    unsigned char spiCommunity[
        (((TM_SNMP_COMMUNITY_MAX_LEN + 1) + 3) / 4) * 4];
    unsigned char spiPduType;
    char spiPad[3];
} ttSnmpPacketInfo;

#define TM_SNMP_READ        1
#define TM_SNMP_WRITE       0

#define TM_SNMP_RESERVE1    0
#define TM_SNMP_RESERVE2    1
#define TM_SNMP_COMMIT      2
#define TM_SNMP_ACTION      3
#define TM_SNMP_FREE        4

#ifdef ML_DEBUG
#define TM_SNMP_RONLY       0xAAAA  /* read access for everyone */
#define TM_SNMP_RWRITE      0xAABB  /* add write access for community private */
#define TM_SNMP_NOACCESS    0x0000  /* no access for anybody */
#endif /* ML_DEBUG */

#define TM_SNMP_RONLY       1
#define TM_SNMP_RWRITE      2
#define TM_SNMP_NOACCESS    3
#define TM_SNMP_RCREATE     4

#define TM_SNMP_INTEGER     ASN_INTEGER
#define TM_SNMP_STRING      ASN_OCTET_STR
#define TM_SNMP_OBJID       ASN_OBJECT_ID
#define TM_SNMP_NULLOBJ     ASN_NULL
#define TM_SNMP_BITSTRING   ASN_BIT_STR

#define TM_SNMP_MIN(a,b)   ((a)<(b)?(a):(b))

/* defined types (from the SMI, RFC 1157) */
#define TM_SNMP_IPADDRESS   (ASN_APPLICATION | 0)
#define TM_SNMP_COUNTER     (ASN_APPLICATION | 1)
#define TM_SNMP_GAUGE       (ASN_APPLICATION | 2)
#define TM_SNMP_TIMETICKS   (ASN_APPLICATION | 3)
#define TM_SNMP_OPAQUE      (ASN_APPLICATION | 4)

/* defined types (from the SMI) */
#define TM_SNMP_NSAP        (ASN_APPLICATION | 5)
#define TM_SNMP_COUNTER64   (ASN_APPLICATION | 6)
#define TM_SNMP_UINTEGER    (ASN_APPLICATION | 7)

/* from snmp?.c*/
/* extern unsigned char sid[];      size SID_MAX_LEN */

unsigned char *snmp_parse_var_op (
    unsigned char *data, oid * var_name, int *var_name_len,
    unsigned char *var_val_type, int *var_val_len,
    unsigned char **var_val, int *listlength);

unsigned char *snmp_build_var_op (
    unsigned char *data, oid * var_name, int *var_name_len,
    unsigned char var_val_type, int var_val_len, unsigned char *var_val,
    int *listlength);

/*
 * For calling secauth_build, FIRST_PASS is an indication that a new nonce
 * and lastTimeStamp should be recorded.  LAST_PASS is an indication that
 * the packet should be checksummed and encrypted if applicable, in
 * preparation for transmission.
 * 0 means do neither, FIRST_PASS | LAST_PASS means do both.
 * For secauth_parse, FIRST_PASS means decrypt the packet, otherwise leave it
 * alone.  LAST_PASS is ignored.
 */
#define TM_SNMP_FIRST_PASS      1
#define TM_SNMP_LAST_PASS       2

extern unsigned char *snmp_auth_parse (
    unsigned char *data, int *length, unsigned char *sid, int *slen,
    long *version);

extern unsigned char *snmp_auth_build (
    unsigned char *data, int *length, unsigned char *sid, int *slen,
    long *version, int messagelen);

extern int tfSnmpAgentParse (
    unsigned char *data, int length, unsigned char *out_data, int *out_length);

/* extern int create_toobig (unsigned char *snmp_out, int snmp_length,
   long reqid, struct tsSnmpPacketInfo *pi);
 */

#define TM_SNMP_MAX_NUM_COMMUNITIES     2
/* #define COMMUNITY_LENGTH    24 */
#define TM_SNMP_READ_COMMUNITY_INDEX    0
#define TM_SNMP_WRITE_COMMUNITY_INDEX   1

#define TM_SNMP_MAXDATA                 2048

#ifdef __cplusplus
}
#endif

#endif /* #ifndef _TRIMPL_H_ */

