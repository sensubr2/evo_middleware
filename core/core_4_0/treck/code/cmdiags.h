/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core 3.1
*  Task/Module Name    :  cable modem diagnostics 
*  File Name           :  cmdiags.h
*  Author              :  Jeremy Samways
*
*  Description         :  Prototypes for cable modem diagnostics functions
*                      :  
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.4  $$Author:   SAMWAYJ  $$Date:   Aug 18 2003 16:17:18  $
*
******************************************************************************/
#ifndef CMDIAGS_H 
#define CMDIAGS_H


extern DIAG_HANDLER_STATUS IPDiagnosticsHandler(DIAGNOSTIC_TYPE diagnostic_type,
                                         DIAGNOSTIC_PARAMETER* diagnostic_parameter);
extern DIAG_HANDLER_STATUS LocalInfoDiagHandler(DIAGNOSTIC_TYPE diagnostic_type,
                                         DIAGNOSTIC_PARAMETER* diagnostic_parameter);
extern DIAG_HANDLER_STATUS NetworkInfoDiagHandler(DIAGNOSTIC_TYPE diagnostic_type,
                                         DIAGNOSTIC_PARAMETER* diagnostic_parameter);
extern DIAG_HANDLER_STATUS DocsisInfoDiagHandler(DIAGNOSTIC_TYPE diagnostic_type,
                                         DIAGNOSTIC_PARAMETER* diagnostic_parameter);



/* Cable modem SNMP query functions */
/* Send a GET PDU */
extern STATUS	GetCMSNMPIf(ULONG *query, int querylen, UBYTE **result, USHORT *length);
/* Send a GET-NEXT PDU */
extern STATUS	GetNextCMSNMPIf(ULONG *query, int querylen, UBYTE **result, USHORT *length);

extern long		getSNMPLong(UBYTE *data, USHORT size);
extern long    *tfIfGroupInfoGet (int, unsigned char, int *);

extern void		SetIpAddress(ULONG ipAddress);
extern void		SetDNSAddress(ULONG ipAddress);
extern void		SetDHCPAddress(ULONG ipAddress);
extern void		SetDefaultGW(ULONG ipAddress);
extern void		SetNetMask(ULONG ipAddress);
extern void		SetMacAddress(UBYTE *macAddress);
extern void		SetCmStatus(CABLE_MODEM_STATUS status);
extern void		SetCMacAddress(UBYTE *macAddress);
extern void		SetExtMacAddress(UBYTE *macAddress);
extern void		initCMSNMPIf(void);
extern void		killCMDSNMPIf(void);

extern void		GetIpAddress(DIAGNOSTIC_PARAMETER *diag);
extern void		GetMacAddress(DIAGNOSTIC_PARAMETER *diag);
extern void		GetCMStatus(DIAGNOSTIC_PARAMETER *diag);
extern void		GetLastReportBackTime(DIAGNOSTIC_PARAMETER *diag);
extern void		GetCMacAddress(DIAGNOSTIC_PARAMETER *diag);
extern void		GetExtMacAddress(DIAGNOSTIC_PARAMETER *diag);
extern void		GetDNSAddress(DIAGNOSTIC_PARAMETER *diag);
extern void		GetDHCPAddress(DIAGNOSTIC_PARAMETER *diag);
extern void		GetDefaultGW(DIAGNOSTIC_PARAMETER *diag);
extern void		GetNetMask(DIAGNOSTIC_PARAMETER *diag);


/* Define this if you use the early conexant modems , but the default is the Broadcom modem */
#ifdef CONEXANT_DOCSIS_MODEM
#define SNMP_CPE_ADDRESS	"192.168.200.2"
#define SNMP_CPE_NETMASK	"255.255.0.0"
#define SNMP_QUERY_ADDRESS  "192.168.200.1"
#else
#define SNMP_CPE_ADDRESS	"192.168.100.10"
#define SNMP_CPE_NETMASK	"255.255.255.0"
#define SNMP_QUERY_ADDRESS  "192.168.100.1"
/* CONEXANT_DOCSIS_MODEM */
#endif

/* ULive01709515, to check CM LAN port connection status */
#define XNET_IFNAME_LAN	"bcm1"

extern void RetrieveVendorClassIDInfo(void);
extern UBYTE *GetCmtsMAC(void);
extern ULONG GetCmtsUCID(void);
extern ttUserInterface GetIfHandle(void);

typedef struct oid_and_size 
{
   USHORT size;
   oid    obj[20];
 
} OID_AND_SIZE;



/* CM_DIAGS_H */
#endif
