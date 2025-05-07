/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001, 2002.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description:  SNMP protocol definitions
 * Filename:     trsnmp.h
 * Author:       Leonard
 * Date Created: 12/04/01
 *
 * Modification History
 * Date:     $Date:   Sep 19 2002 16:01:24  $
 * Version:  $Revision:   1.0  $
 * Release:  $ProjectRevision: 3.0.1.22 $
 *
 */ 
/************************************************************************
*
*  File Description:  
*       Definitions for the Simple Network Management Protocol (RFC 1067).
**************************************************************************/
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

#ifndef _TRSNMP_H_
#define _TRSNMP_H_

#ifdef __cplusplus
extern "C" {
#endif

/***
#define SNMP_PORT         161
#define SNMP_TRAP_PORT	  162
***/

#define TM_SNMP_MAX_LEN      1500

#define TM_SNMP_VERSION_1	    0
#define TM_SNMP_VERSION_2c     1
#define TM_SNMP_VERSION_2	    2
#define TM_SNMP_VERSION_3	    3

#define TM_SNMP_GET_REQ_MSG	    (ASN_CONTEXT | ASN_CONSTRUCTOR | 0x0)
#define TM_SNMP_GETNEXT_REQ_MSG	(ASN_CONTEXT | ASN_CONSTRUCTOR | 0x1)
#define TM_SNMP_GET_RSP_MSG	    (ASN_CONTEXT | ASN_CONSTRUCTOR | 0x2)
#define TM_SNMP_SET_REQ_MSG	    (ASN_CONTEXT | ASN_CONSTRUCTOR | 0x3)
#define TM_SNMP_TRP_REQ_MSG	    (ASN_CONTEXT | ASN_CONSTRUCTOR | 0x4)
#define TM_SNMP_BULK_REQ_MSG    (ASN_CONTEXT | ASN_CONSTRUCTOR | 0x5)
#define TM_SNMP_INFORM_REQ_MSG	(ASN_CONTEXT | ASN_CONSTRUCTOR | 0x6)
#define TM_SNMP_TRP2_REQ_MSG    (ASN_CONTEXT | ASN_CONSTRUCTOR | 0x7)
#define TM_SNMP_REPORT_REQ_MSG	(ASN_CONTEXT | ASN_CONSTRUCTOR | 0x8)

#define TM_SNMP_NOSUCHOBJECT    (ASN_CONTEXT | ASN_PRIMITIVE | 0x0)
#define TM_SNMP_NOSUCHINSTANCE  (ASN_CONTEXT | ASN_PRIMITIVE | 0x1)
#define TM_SNMP_ENDOFMIBVIEW    (ASN_CONTEXT | ASN_PRIMITIVE | 0x2)

#define TM_SNMP_ERR_NOERROR     0
#define TM_SNMP_ERR_TOOBIG	    1
#define TM_SNMP_ERR_NOSUCHNAME  2
#define TM_SNMP_ERR_BADVALUE    3
#define TM_SNMP_ERR_READONLY    4
#define TM_SNMP_ERR_GENERR	    5

#define TM_SNMP_ERR_NOACCESS	    6
#define TM_SNMP_ERR_WRONGTYPE	    7
#define TM_SNMP_ERR_WRONGLENGTH	    8
#define TM_SNMP_ERR_WRONGENCODING	9
#define TM_SNMP_ERR_WRONGVALUE	    10

#define TM_SNMP_ERR_NOCREATION	        11
#define TM_SNMP_ERR_INCONSISTENTVALUE   12
#define TM_SNMP_ERR_RESOURCEUNAVAILABLE 13
#define TM_SNMP_ERR_COMMITFAILED	   	14
#define TM_SNMP_ERR_UNDOFAILED		    15
#define TM_SNMP_ERR_AUTHORIZATIONERROR	16
#define TM_SNMP_ERR_NOTWRITABLE		    17
#define TM_SNMP_ERR_INCONSISTENTNAME	18

#define TM_SNMP_TRAP_COLDSTART	        0
#define TM_SNMP_TRAP_WARMSTART		    1
#define TM_SNMP_TRAP_LINKDOWN		    2
#define TM_SNMP_TRAP_LINKUP		        3
#define TM_SNMP_TRAP_AUTHFAIL		    4
#define TM_SNMP_TRAP_EGPNEIGHBORLOSS	5
#define TM_SNMP_TRAP_ENTERPRISESPECIFIC 6

/* void do_snmp_task (void *); */

#ifdef __cplusplus
}
#endif

#endif /* #ifndef _TRSNMP_H_ */

