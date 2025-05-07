/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001, 2002.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description: Function prototypes for SNMP Agent internal APIs.
 *
 * Filename: trintapi.h
 * Author: Ed Remmell
 * Date Created: 1/17/02
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:01:20  $
 * Author:
 * Version:  $Revision:   1.0  $
 * Release:  $ProjectRevision: 3.0.1.22 $
 * Description:
 *
 */ 

#ifndef _TRINTAPI_H_
#define _TRINTAPI_H_

#ifdef __cplusplus
extern "C" {
#endif

/* global function prototypes */
#ifdef TM_SNMP_AGENT_V3
TM_PROTO_EXTERN unsigned char *tfParseV3ScopedPdu (
    unsigned char *, int *, struct tsSnmpV3Packet *);
TM_PROTO_EXTERN unsigned char *tfParseV3Header (
    unsigned char *, int *, struct tsSnmpV3Packet *, unsigned long *,
    unsigned long *);
TM_PROTO_EXTERN unsigned char *tfBuildScopedHdr (
    unsigned char *, int *,
    struct tsSnmpV3Packet *, int *);
TM_PROTO_EXTERN int tfAmendV3Hdr (
    unsigned char *, unsigned char *, int *, unsigned char,
    unsigned char *, int, unsigned char *, int);
TM_PROTO_EXTERN unsigned char *tfBuildV3Hdrs (
    unsigned char *, int *, struct tsSnmpPacketInfo *,
    struct tsSnmpV3Packet *, int *, int *, unsigned long *);

TM_PROTO_EXTERN void tfGenerateIV (unsigned char *, struct tsSnmpV3Packet *);
TM_PROTO_EXTERN int tfEncryptScopedPdu (
    unsigned char *, unsigned char *, unsigned char *, unsigned char *);
TM_PROTO_EXTERN unsigned char *tfParseV3Pdu (
    unsigned char *, int *, struct tsSnmpV3Packet *, unsigned long *,
    unsigned long *, unsigned char *, int, int *, int *);
TM_PROTO_EXTERN unsigned char *tfWrongIdProcessing (
    oid *, int *, unsigned char *, int *,
    int *, unsigned char *, int *, int);
TM_PROTO_EXTERN int tfInView (struct tsSnmpV3Packet *, int, oid *, int);
TM_PROTO_EXTERN void tfDesNcbcEncrypt (
    const unsigned char *in, unsigned char *out, long length,
    des_key_schedule schedule, des_cblock * ivec, int enc);
TM_PROTO_EXTERN int tfDesKeySched (
    const_des_cblock * key, des_key_schedule schedule);
TM_PROTO_EXTERN int tfInitializeV3 (void);
#endif /* TM_SNMP_AGENT_V3 */

TM_PROTO_EXTERN int tfCompare(
    const oid * name1, int len1, const oid * name2, int len2);

TM_PROTO_EXTERN unsigned char *tfGetStatPtr (
    oid *, int *, unsigned char *, int *,
    unsigned short *, unsigned char *, int,
    int (**write_method) (int, unsigned char *,
                          unsigned char, int,
                          oid *, int),
    int (**create_method) (oid *, int, oid),
    int (**delete_method) (oid *, int), int *);

TM_PROTO_EXTERN long *tfSysGroupInfoGet (unsigned char, int *);

TM_PROTO_EXTERN int tfMDsign (
    unsigned char *, unsigned int, unsigned char *, unsigned int,
    unsigned char *, unsigned int);

TM_PROTO_EXTERN void tfFreeBindings (struct tsSnmpTrapVarBind *);
TM_PROTO_EXTERN struct tsSnmpTrapVarBind *tfFillTrapVars (
    oid *, int, int, void *, int, int *);
TM_PROTO_EXTERN long tfGetMibUptime (void);

#ifdef TM_SNMP_AGENT_V3
TM_PROTO_EXTERN int tfBulkVarOpList (
    unsigned char *data, int length,
    unsigned char *out_data, int out_length,
    int non_repeaters, int max_repetitions, long *indx,
    struct tsSnmpPacketInfo *pi, int wrong_id,
    struct tsSnmpV3Packet *);
#else /* ! TM_SNMP_AGENT_V3 */
TM_PROTO_EXTERN int tfBulkVarOpList (
    unsigned char *data, int length,
    unsigned char *out_data, int out_length,
    int non_repeaters, int max_repetitions, long *indx,
    struct tsSnmpPacketInfo *pi, int wrong_id, unsigned long *);
#endif /* ! TM_SNMP_AGENT_V3 */

TM_PROTO_EXTERN struct tsSnmpPdu *tfSnmpPduCreate (int);
TM_PROTO_EXTERN struct tsSnmpVariableList *tfSnmpAddTypedVar (
    struct tsSnmpPdu *, oid *, int, unsigned char, ttSnmpValue *,
    unsigned int);
TM_PROTO_EXTERN void tfSnmpFreePdu (struct tsSnmpPdu *);
TM_PROTO_EXTERN int tfSnmpSend (struct tsSnmpTrapParms *, struct tsSnmpPdu *);

TM_PROTO_EXTERN int tfSendTrapsV1 (int, int, struct tsSnmpTrapVarBind *);
TM_PROTO_EXTERN int tfSendTrapV1 (
    struct tsSnmpTrapParms *, int, int, struct tsSnmpTrapVarBind *);

#ifdef TM_SNMP_AGENT_V2C
TM_PROTO_EXTERN int tfSendTrapsV2 (struct tsSnmpTrapVarBind *);
TM_PROTO_EXTERN int tfSendTrapV2 (
    struct tsSnmpTrapParms *, struct tsSnmpTrapVarBind *);
#endif /* TM_SNMP_AGENT_V2C */

#ifdef TM_SNMP_AGENT_V3
TM_PROTO_EXTERN int tfSendTrapsV3 (struct tsSnmpTrapVarBind *);
TM_PROTO_EXTERN int tfSendTrapV3 (
    struct tsSnmpTrapParms *, struct tsSnmpTrapVarBind *);
#endif /* TM_SNMP_AGENT_V3 */

TM_PROTO_EXTERN void tfFindDefvals (struct tsSnmpCollectConcept *);

TM_PROTO_EXTERN unsigned char *tfBuildPduHeader (
    unsigned char *, int *, struct tsSnmpPacketInfo *, int *, int *);

TM_PROTO_EXTERN ttVoidPtr tfSnmpAllocGlobals(void);
TM_PROTO_EXTERN void tfSnmpFreeGlobals(void);
TM_PROTO_EXTERN int tfAgentInitialize (int *);
TM_PROTO_EXTERN void tfSetAddrPort (
    struct sockaddr_in *, struct sockaddr_in *);
TM_PROTO_EXTERN void tfSetTrapAddrPort (
    struct sockaddr_in *, struct tsSnmpTrapParms *);

TM_PROTO_EXTERN int tfProcessObjid (
    unsigned char *, int *, unsigned char *, oid *, int *);
TM_PROTO_EXTERN int tfProcessString (
    unsigned char *, int *, unsigned char *, unsigned char *, int, int *, int);
TM_PROTO_EXTERN int tfProcessInt (
    unsigned char *, int *, unsigned char *, long *);
TM_PROTO_EXTERN int tfProcessIpAddr (
    unsigned char *, int *, unsigned char *, long *);
TM_PROTO_EXTERN int tfScalarHandler (
    struct tsSnmpVariable *, oid *, int *, int, int *);

/* stack-specific APIs */
TM_PROTO_EXTERN int tfGetNumberIfs (void);
TM_PROTO_EXTERN long *tfSysGroupInfoGet (unsigned char what, int *length);
TM_PROTO_EXTERN long *tfIfGroupInfoGet (int, unsigned char, int *);
TM_PROTO_EXTERN long *tfIpGroupInfoGet (unsigned char);
TM_PROTO_EXTERN long *tfIcmpGroupInfoGet (unsigned char);
TM_PROTO_EXTERN long *tfTcpGroupInfoGet (unsigned char);
TM_PROTO_EXTERN long *tfUdpGroupInfoGet (unsigned char);
TM_PROTO_EXTERN int tfN2mTableEntryGet (int, struct tsMib2IpNetToMediaEntry *);
TM_PROTO_EXTERN int tfUdpTableEntryGet (int, struct tsMib2UdpListener *);
TM_PROTO_EXTERN int tfTcpTableEntryGet (int, struct tsMib2TcpConnection *);
TM_PROTO_EXTERN int tfIpAddrTableEntryGet (int, struct tsMib2IpAddrEntry *);
TM_PROTO_EXTERN int tfIpRouteTableEntryGet (int, struct tsMib2IpRouteEntry *);
TM_PROTO_EXTERN int tfWriteIp (int, long);
TM_PROTO_EXTERN int tfWriteIpRouteEntry (long, int, long);
TM_PROTO_EXTERN int tfWriteAdminStat (int, long);
TM_PROTO_EXTERN int tfWriteN2mEntry (
    struct tsMib2IpNetToMediaEntry *, struct tsMib2IpNetToMediaEntry *);
TM_PROTO_EXTERN int tfWriteTcpState (struct tsMib2TcpConnection *);
#ifdef __cplusplus
}
#endif

#endif /* #ifndef _TRINTAPI_H_ */
