/*****************************************************************************
*  Copyright (c) 2004  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Core
*  Task/Module Name    :    DVBSI
*  File Name           :    clt_nq.c
*  Author              :    Chris Power
*  Creation Date       :    21/06/04
*
*  Description         :    This file contains the Cable Localisation Table
*                      :    (CLT) enquiry and parsing functions.
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.1  $$Author:   natarajanb  $$Date:   May 29 2007 16:18:14  $
*
******************************************************************************/
#ifndef __DBM_IF_H__
#define __DBM_IF_H__

#define DEFAULT_CFG_PORT            (1314)

/* Localisation 'Set' Operations */
void    DBMAN_SetOobCfgAddrPort(ULONG oob_cfg_addr, USHORT oob_cfg_port);
void    DBMAN_StartOobSi(void);
void    DBMAN_EnableOctRegion(USHORT region_id);
STATUS  DBMAN_SetVodNodeGroupId(UBYTE *p_node_group_id);
STATUS  DBMAN_TOT_SetCountryRegionId(UBYTE country_region_id);
STATUS  DBMAN_TOT_SetCountryCode(COUNTRY_CODE country_code);
void    DBMAN_SetLep(USHORT lep);
STATUS  DBMAN_GetLep(USHORT *lep);

/* CLT control */
void    DBMAN_EnableClt(void);

/* Localisation 'Get' Operations. */
STATUS  DBMAN_GetOobSiConfig(UBYTE group_instance, UBYTE table_instance, ULONG *p_group, USHORT *p_port, UBYTE *p_table_type, USHORT *p_pid);
STATUS  DBMAN_OCT_GetLocalRegionId(USHORT *region_id);
STATUS  DBMAN_OCT_GetEmmGroup(UBYTE instance, ULONG *group, USHORT *port);

/* To get the country and region Id */ 
STATUS GetCountryAndRegionId(UBYTE *region, UBYTE* country);
USHORT GetBouquetID(void);
/* Localisation Phases as defined in ER.TN.USCABLE.AV001 Self Localisation */
#ifdef DSG_USED
#define LOCALISATION_PHASE_3
#elif defined(ADVANCED_CABLE)
#error "Localisation Phase 2 was never suposed to be implemented!"
#define LOCALISATION_PHASE_2
#elif defined(NORTH_AMERICAN_CABLE)
#define LOCALISATION_PHASE_1
#endif /* LOCALISAITON_PHASE 1/2/3 */

#endif /* __DBM_IF_H__ */

