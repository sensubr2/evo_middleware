/*****************************************************************************
*  Copyright (c) 1997-99  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : CORE
*  Task/Module Name : dbman
*  File Name        :
*  Author           :
*  Originated       : 14/9/2012
*
*  Description      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.26  $$Author:     $$Date:     $
*
******************************************************************************/
#ifdef CORE_CONFIG_TABLE_ARRAY
/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"
#ifdef USE_OSAL_INTERFACE_API
#include "osal.h"
#endif
/* HDI includes */
#include "hditype.h"
#include "hdisectn.h"
#include "hdievent.h"
#include "device.h"
#include "hdifront.h"
#include "hdidemux.h"
#ifdef CDI
#include "hdishim_demux.h"
#endif

/* API includes */
#include "apitype.h"
#include "apidbm.h"
#include "apievent.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apixdbg.h"
#include "apisienq.h"
#include "apicdb.h"
#ifdef ENABLE_CONFIG_DOC_SUPPORT
#include "api_cmm.h"
#endif

#include "apirtc.h"

/* Intermodule includes */
#include "coretask.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "svmevent.h"
#include "dldevent.h"
#include "xt_t048.h"
#include "database.h"
#include "xconn.h"
#include "cmi_cmm.h"
#include "sienq.h"
#include "rtc.h"
#include "crcommon.h"
#include "crsmain.h"
#include "crsevent.h"
#include "core_cfg.h"
#include "eitscan.h"
#include "eitsc.h"
#include "coredbg.h"
#include "enqutils.h"
#include "dvb.h"
#include "eitscan.h"
#include "si_nq.h"
#include "private_data.h"

/* Intramodule includes */
#include "svmdiags.h"
#include "amsmgr.h"
#include "section.h"
#include "subtable.h"
#include "dbman.h"
#include "table.h"
#include "pmt_tb.h"
#include "ts_db.h"
#include "svc_db.h"
#include "ts_clnt_db.h"
#include "sdt_tb.h"
#include "sdta_tb.h"
#include "eitpf_tb.h"
#include "eitrf_tb.h"
#include "eitsc_tb.h"
#include "cdt_tb.h"
#include "bat_tb.h"
#include "pdt_tb.h"
#include "tdt_tb.h"
#include "tot_tb.h"
#include "nit_tb.h"
#include "nit_st.h"
#include "bat_st.h"
#include "schduler.h"
#include "filtctl.h"
#include "freelist.h"
#include "eitdata.h"
#include "dbm_svm.h"

#ifdef SKEVT_B_SCHEDULE
#include "skevtb_tb.h"
#endif

#ifdef ENABLE_EITPF_OTHERS_SUPPORT
#include "eitpfo_tb.h"
#endif /* ENABLE_EITPF_OTHERS_SUPPORT */

#ifdef DSMCC_USED
#include "apiofs.h"

#ifdef CORE_DSMCC_OPEN_FILTER
#include "dsmcc_tb_of.h"
#else
#include "dsmcc_tb.h"
#endif /* CORE_DSMCC_OPEN_FILTER */

#include "dsmevent.h"
#endif /*(DSMCC_USED)*/

#ifdef OCT_USED
#include "dbm_if.h"
#include "oct_tb.h"
#include "httpcevt.h"
#include "netutils.h"
#include "utilevent.h"
#endif

#ifdef AZ_MODULE
#include "lmt_tb.h"
#include "smt_tb.h"
#include "emt_tb.h"
#endif  /*AZ_MODULE*/

#ifdef PPV_MULTIOFFER_SUPPORT
#include "moe_tb.h"
#include "moo_tb.h"
#include "mox_tb.h"
#include "moc_tb.h"
#endif /* PPV_MULTIOFFER_SUPPORT */



#include "config_table.h"

extern BOOLEAN dbm_step_scan_running;
EITSC_FLASH_ACCESS EitScGetFlashState( void );

/* ProcessNewTransportStream for all the supported tables */
static void ProcessNewTransportStreamNIT(TRANSPORT_REF *tsref, XCONNECTION xconn);
static void ProcessNewTransportStreamBAT(TRANSPORT_REF *tsref, XCONNECTION xconn);
static void ProcessNewTransportStreamPAT(TRANSPORT_REF *tsref, XCONNECTION xconn);
static void ProcessNewTransportStreamPMT(TRANSPORT_REF *tsref, XCONNECTION xconn);
static void ProcessNewTransportStreamEITPF(TRANSPORT_REF *tsref, XCONNECTION xconn);
static void ProcessNewTransportStreamEITREF(TRANSPORT_REF *tsref, XCONNECTION xconn);
static void ProcessNewTransportStreamEITSC(TRANSPORT_REF *tsref, XCONNECTION xconn);
static void ProcessNewTransportStreamEITPFO(TRANSPORT_REF *tsref, XCONNECTION xconn);
static void ProcessNewTransportStreamOOB(TRANSPORT_REF *tsref, XCONNECTION xconn);
static void ProcessNewTransportStreamSDT(TRANSPORT_REF *tsref, XCONNECTION xconn);
static void ProcessNewTransportStreamSDTA(TRANSPORT_REF *tsref, XCONNECTION xconn);
static void ProcessNewTransportStreamTDT(TRANSPORT_REF *tsref, XCONNECTION xconn);
static void ProcessNewTransportStreamTOT(TRANSPORT_REF *tsref, XCONNECTION xconn);
static void ProcessNewTransportStreamAZ(TRANSPORT_REF *tsref, XCONNECTION xconn);
static void ProcessNewTransportStreamPPV(TRANSPORT_REF *tsref, XCONNECTION xconn);
static void ProcessNewTransportStreamPDT(TRANSPORT_REF *tsref, XCONNECTION xconn);
static void ProcessNewTransportStreamCDT(TRANSPORT_REF *tsref, XCONNECTION xconn);
static void ProcessNewTransportStreamDSMCC(TRANSPORT_REF *tsref, XCONNECTION xconn);
static void ProcessNewTransportStreamAIT(TRANSPORT_REF *tsref, XCONNECTION xconn);
static void ProcessNewTransportStreamDEA(TRANSPORT_REF *tsref, XCONNECTION xconn);
static void ProcessNewTransportStreamEIT(TRANSPORT_REF *tsref, XCONNECTION xconn);
static void ProcessNewTransportStreamCAT(TRANSPORT_REF *tsref, XCONNECTION xconn);
static void ProcessNewTransportStreamSKEVTBSC(TRANSPORT_REF *tsref, XCONNECTION xconn);


/* Deschedule tables */
static void DescheduleTable_NIT(XCONNECTION xconn);
static void DescheduleTable_BAT(XCONNECTION xconn);
static void DescheduleTable_Dummy(XCONNECTION xconn);
static void DescheduleTable_OOB(XCONNECTION xconn);
static void DescheduleTable_SDT(XCONNECTION xconn);
static void DescheduleTable_TDT(XCONNECTION xconn);
static void DescheduleTable_TOT(XCONNECTION xconn);
static void DescheduleTable_AZ(XCONNECTION xconn);
static void DescheduleTable_PPV(XCONNECTION xconn);
static void DescheduleTable_PDT(XCONNECTION xconn);
static void DescheduleTable_CDT(XCONNECTION xconn);
static void DescheduleTable_EIT(XCONNECTION xconn);
static void DescheduleTable_CAT(XCONNECTION xconn);
static void DescheduleTable_SKEVTB(XCONNECTION xconn);

/*Schedule tables */
static void ScheduleTable_NIT(XCONNECTION xconn);
static void ScheduleTable_BAT(XCONNECTION xconn);
static void ScheduleTable_Dummy(XCONNECTION xconn);
static void ScheduleTable_OOB(XCONNECTION xconn);
static void ScheduleTable_SDT(XCONNECTION xconn);
static void ScheduleTable_TDT(XCONNECTION xconn);
static void ScheduleTable_TOT(XCONNECTION xconn);
static void ScheduleTable_AZ(XCONNECTION xconn);
static void ScheduleTable_PPV(XCONNECTION xconn);
static void ScheduleTable_PDT(XCONNECTION xconn);
static void ScheduleTable_CDT(XCONNECTION xconn);
static void ScheduleTable_EIT(XCONNECTION xconn);
static void ScheduleTable_CAT(XCONNECTION xconn);
static void ScheduleTable_SKEVTB(XCONNECTION xconn);

#ifdef EITSC_FAST_LOAD
static void ScheduleTable_EITSCFASTLOAD(XCONNECTION xconn);
#endif


/* Add new callbacks in the end, order should be same as TABLES enum declared in dbmevent.h */
NewTransportStreamCB TransportStream[] = {
                                                  ProcessNewTransportStreamNIT,
                                                  ProcessNewTransportStreamBAT,
                                                  ProcessNewTransportStreamPAT,
                                                  ProcessNewTransportStreamPMT,
                                                  ProcessNewTransportStreamEITPF,
                                                  ProcessNewTransportStreamEITREF,
                                                  ProcessNewTransportStreamEITSC,
                                                  ProcessNewTransportStreamEITPFO,
                                                  ProcessNewTransportStreamOOB,
                                                  ProcessNewTransportStreamSDT,
                                                  ProcessNewTransportStreamSDTA,
                                                  ProcessNewTransportStreamTDT,
                                                  ProcessNewTransportStreamTOT,
                                                  ProcessNewTransportStreamAZ,
                                                  ProcessNewTransportStreamPPV,
                                                  ProcessNewTransportStreamPDT,
                                                  ProcessNewTransportStreamCDT,
                                                  ProcessNewTransportStreamDSMCC,
                                                  ProcessNewTransportStreamAIT,
                                                  ProcessNewTransportStreamDEA,
                                                  ProcessNewTransportStreamEIT,
                                                  ProcessNewTransportStreamCAT,
                                                  ProcessNewTransportStreamSKEVTBSC
                                             };



/* Add new callbacks in the end, order should be same as TABLES enum declared in dbmevent.h */
ScheduleDescheduleTableCB DescheduleTableFromConfigTable[] = {
                                                DescheduleTable_NIT,
                                                DescheduleTable_BAT,
                                                DescheduleTable_Dummy,
                                                DescheduleTable_Dummy,
                                                DescheduleTable_Dummy,
                                                DescheduleTable_Dummy,
                                                DescheduleTable_Dummy,
                                                DescheduleTable_Dummy,
                                                DescheduleTable_OOB,
                                                DescheduleTable_SDT,
                                                DescheduleTable_Dummy,
                                                DescheduleTable_TDT,
                                                DescheduleTable_TOT,
                                                DescheduleTable_AZ,
                                                DescheduleTable_PPV,
                                                DescheduleTable_PDT,
                                                DescheduleTable_CDT,
                                                DescheduleTable_Dummy,
                                                DescheduleTable_Dummy,
                                                DescheduleTable_Dummy,
                                                DescheduleTable_EIT,
                                                DescheduleTable_CAT,
                                                DescheduleTable_SKEVTB
                                                };


/* Add new callbacks in the end, order should be same as TABLES enum declared in dbmevent.h */
ScheduleDescheduleTableCB ScheduleTableFromConfigTable[] = {
                                                 ScheduleTable_NIT,
                                                 ScheduleTable_BAT,
                                                 ScheduleTable_Dummy,
                                                 ScheduleTable_Dummy,
                                                 ScheduleTable_Dummy,
                                                 ScheduleTable_Dummy,
                                                 ScheduleTable_Dummy,
                                                 ScheduleTable_Dummy,
                                                 ScheduleTable_OOB,
                                                 ScheduleTable_SDT,
                                                 ScheduleTable_Dummy,
                                                 ScheduleTable_TDT,
                                                 ScheduleTable_TOT,
                                                 ScheduleTable_AZ,
                                                 ScheduleTable_PPV,
                                                 ScheduleTable_PDT,
                                                 ScheduleTable_CDT,
                                                 ScheduleTable_Dummy,
                                                 ScheduleTable_Dummy,
                                                 ScheduleTable_Dummy,
                                                 ScheduleTable_EIT,
                                                 ScheduleTable_CAT,
                                                 ScheduleTable_SKEVTB
                                               };

/* Add new callbacks in the end, order should be same as TABLES enum declared in dbmevent.h */
ScheduleDescheduleTableCB DescheduleTableForThirdParty[] = {
                                                DescheduleTable_Dummy,
                                                DescheduleTable_Dummy,
                                                DescheduleTable_Dummy,
                                                DescheduleTable_Dummy,
                                                DescheduleTable_Dummy,
                                                DescheduleTable_Dummy,
                                                DescheduleTable_Dummy,
                                                DescheduleTable_Dummy,
                                                DescheduleTable_Dummy,
                                                DescheduleTable_Dummy,
                                                DescheduleTable_Dummy,
                                                DescheduleTable_TDT,
                                                DescheduleTable_TOT,
                                                DescheduleTable_Dummy,
                                                DescheduleTable_Dummy,
                                                DescheduleTable_Dummy,
                                                DescheduleTable_Dummy,
                                                DescheduleTable_Dummy,
                                                DescheduleTable_Dummy,
                                                DescheduleTable_Dummy,
                                                DescheduleTable_Dummy,
                                                DescheduleTable_Dummy,
                                                DescheduleTable_Dummy
                                                };

ScheduleDescheduleTableCB ScheduleTableForThirdParty[] = {
                                                 ScheduleTable_Dummy,
                                                 ScheduleTable_Dummy,
                                                 ScheduleTable_Dummy,
                                                 ScheduleTable_Dummy,
                                                 ScheduleTable_Dummy,
                                                 ScheduleTable_Dummy,
                                                 ScheduleTable_Dummy,
                                                 ScheduleTable_Dummy,
                                                 ScheduleTable_Dummy,
                                                 ScheduleTable_Dummy,
                                                 ScheduleTable_Dummy,
                                                 ScheduleTable_TDT,
                                                 ScheduleTable_TOT,
                                                 ScheduleTable_Dummy,
                                                 ScheduleTable_Dummy,
                                                 ScheduleTable_Dummy,
                                                 ScheduleTable_Dummy,
                                                 ScheduleTable_Dummy,
                                                 ScheduleTable_Dummy,
                                                 ScheduleTable_Dummy,
                                                 ScheduleTable_Dummy,
                                                 ScheduleTable_Dummy,
                                                 ScheduleTable_Dummy
                                               };

/*******************************************************************************
*
*  Function Name : ProcessNewTransportStreamNIT
*  Description   :
*
*  Parameters    : tsref, xconn
*  Changes       :
*  Returns       : None
*
******************************************************************************/
static void ProcessNewTransportStreamNIT(TRANSPORT_REF *tsref, XCONNECTION xconn)
{
    (*table_nit.class->NewTransportStream)((TABLE *)(void *)&table_nit, tsref, xconn);
}


/*******************************************************************************
*
*  Function Name : ProcessNewTransportStreamBAT
*  Description   :
*
*  Parameters    : tsref, xconn
*  Changes       :
*  Returns       : None
*
******************************************************************************/
static void ProcessNewTransportStreamBAT(TRANSPORT_REF *tsref, XCONNECTION xconn)
{
    (*table_bat.class->NewTransportStream)((TABLE *)(void *)&table_bat, tsref, xconn);
}

/*******************************************************************************
*
*  Function Name : ProcessNewTransportStreamPAT
*  Description   :
*
*  Parameters    : tsref, xconn
*  Changes       :
*  Returns       : None
*
******************************************************************************/
static void ProcessNewTransportStreamPAT(TRANSPORT_REF *tsref, XCONNECTION xconn)
{
    (*table_pat.class->NewTransportStream)((TABLE *)(void *)&table_pat, tsref, xconn);
}

/*******************************************************************************
*
*  Function Name : ProcessNewTransportStreamPMT
*  Description   :
*
*  Parameters    : tsref, xconn
*  Changes       :
*  Returns       : None
*
******************************************************************************/
static void ProcessNewTransportStreamPMT(TRANSPORT_REF *tsref, XCONNECTION xconn)
{
    (*table_pmt.class->NewTransportStream)((TABLE *)(void *)&table_pmt, tsref, xconn);
}

/*******************************************************************************
*
*  Function Name : ProcessNewTransportStreamEITPF
*  Description   :
*
*  Parameters    : tsref, xconn
*  Changes       :
*  Returns       : None
*
******************************************************************************/
static void ProcessNewTransportStreamEITPF(TRANSPORT_REF *tsref, XCONNECTION xconn)
{
    (*table_eit_pf.class->NewTransportStream)((TABLE *)(void *)&table_eit_pf, tsref, xconn);
}

/*******************************************************************************
*
*  Function Name : ProcessNewTransportStreamEITREF
*  Description   :
*
*  Parameters    : tsref, xconn
*  Changes       :
*  Returns       : None
*
******************************************************************************/
static void ProcessNewTransportStreamEITREF(TRANSPORT_REF *tsref, XCONNECTION xconn)
{
    (*table_eit_ref.class->NewTransportStream)((TABLE *)(void *)&table_eit_ref, tsref, xconn);
}

/*******************************************************************************
*
*  Function Name : ProcessNewTransportStreamEITSC
*  Description   :
*
*  Parameters    : tsref, xconn
*  Changes       :
*  Returns       : None
*
******************************************************************************/
static void ProcessNewTransportStreamEITSC(TRANSPORT_REF *tsref, XCONNECTION xconn)
{
#ifndef CORE_DISABLE_DVBSI
    (*table_eit_sc.class->NewTransportStream)((TABLE *)(void *)&table_eit_sc, tsref, xconn);
#endif /* !CORE_DISABLE_DVBSI */
}

/*******************************************************************************
*
*  Function Name : ProcessNewTransportStreamSKEVTBSC
*  Description   :
*
*  Parameters    : tsref, xconn
*  Changes       :
*  Returns       : None
*
******************************************************************************/
static void ProcessNewTransportStreamSKEVTBSC(TRANSPORT_REF *tsref, XCONNECTION xconn)
{
#ifdef SKEVT_B_SCHEDULE
    (*table_skevtb_sc.class->NewTransportStream)((TABLE *)(void *)&table_skevtb_sc, tsref, xconn);
#endif /*SKEVT_B_SCHEDULE */
}
/*******************************************************************************
*
*  Function Name : ProcessNewTransportStreamEITPFO
*  Description   :
*
*  Parameters    : tsref, xconn
*  Changes       :
*  Returns       : None
*
******************************************************************************/
static void ProcessNewTransportStreamEITPFO(TRANSPORT_REF *tsref, XCONNECTION xconn)
{
#ifdef ENABLE_EITPF_OTHERS_SUPPORT
    (*table_eit_pfo.class->NewTransportStream)((TABLE *)(void *)&table_eit_pfo, tsref, xconn);
#endif
}

/*******************************************************************************
*
*  Function Name : ProcessNewTransportStreamOOB
*  Description   :
*
*  Parameters    : tsref, xconn
*  Changes       :
*  Returns       : None
*
******************************************************************************/
static void ProcessNewTransportStreamOOB(TRANSPORT_REF *tsref, XCONNECTION xconn)
{
#ifdef OCT_USED
    (*oob_configuration_table.class->NewTransportStream)((TABLE *)(void *)&oob_configuration_table, tsref, xconn);
#endif
}

/*******************************************************************************
*
*  Function Name : ProcessNewTransportStreamSDT
*  Description   :
*
*  Parameters    : tsref, xconn
*  Changes       :
*  Returns       : None
*
******************************************************************************/
static void ProcessNewTransportStreamSDT(TRANSPORT_REF *tsref, XCONNECTION xconn)
{
    (*table_sdt.class->NewTransportStream)((TABLE *)(void *)&table_sdt, tsref, xconn);

}

/*******************************************************************************
*
*  Function Name : ProcessNewTransportStreamSDTA
*  Description   :
*
*  Parameters    : tsref, xconn
*  Changes       :
*  Returns       : None
*
******************************************************************************/
static void ProcessNewTransportStreamSDTA(TRANSPORT_REF *tsref, XCONNECTION xconn)
{
    (*table_sdta.class->NewTransportStream)((TABLE *)(void *)&table_sdta, tsref, xconn);
}

/*******************************************************************************
*
*  Function Name : ProcessNewTransportStreamTDT
*  Description   :
*
*  Parameters    : tsref, xconn
*  Changes       :
*  Returns       : None
*
******************************************************************************/
static void ProcessNewTransportStreamTDT(TRANSPORT_REF *tsref, XCONNECTION xconn)
{
    (*table_tdt.class->NewTransportStream)((TABLE *)(void *)&table_tdt, tsref, xconn);
}

/*******************************************************************************
*
*  Function Name : ProcessNewTransportStreamTOT
*  Description   :
*
*  Parameters    : tsref, xconn
*  Changes       :
*  Returns       : None
*
******************************************************************************/
static void ProcessNewTransportStreamTOT(TRANSPORT_REF *tsref, XCONNECTION xconn)
{
    (*table_tot.class->NewTransportStream)((TABLE *)(void *)&table_tot, tsref, xconn);
}

/*******************************************************************************
*
*  Function Name : ProcessNewTransportStreamAZ
*  Description   :
*
*  Parameters    : tsref, xconn
*  Changes       :
*  Returns       : None
*
******************************************************************************/
static void ProcessNewTransportStreamAZ(TRANSPORT_REF *tsref, XCONNECTION xconn)
{
#ifdef AZ_MODULE
    (*language_module_table.class->NewTransportStream)((TABLE *)(void *)&language_module_table, tsref, xconn);
    (*service_module_table.class->NewTransportStream)((TABLE *)(void *)&service_module_table, tsref, xconn);
    (*event_module_table.class->NewTransportStream)((TABLE *)(void *)&event_module_table, tsref, xconn);
#endif
}

/*******************************************************************************
*
*  Function Name : ProcessNewTransportStreamPPV
*  Description   :
*
*  Parameters    : tsref, xconn
*  Changes       :
*  Returns       : None
*
******************************************************************************/
static void ProcessNewTransportStreamPPV(TRANSPORT_REF *tsref, XCONNECTION xconn)
{
#ifdef PPV_MULTIOFFER_SUPPORT
    (*table_moe.class->NewTransportStream)((TABLE *)(void *)&table_moe, tsref, xconn);
    (*table_moo.class->NewTransportStream)((TABLE *)(void *)&table_moo, tsref, xconn);
    (*table_moc.class->NewTransportStream)((TABLE *)(void *)&table_moc, tsref, xconn);
#endif
}


/*******************************************************************************
*
*  Function Name : ProcessNewTransportStreamPDT
*  Description   :
*
*  Parameters    : tsref, xconn
*  Changes       :
*  Returns       : None
*
******************************************************************************/
static void ProcessNewTransportStreamPDT(TRANSPORT_REF *tsref, XCONNECTION xconn)
{
    (*table_pdt.class->NewTransportStream)((TABLE *)(void *)&table_pdt, tsref, xconn);

}

/*******************************************************************************
*
*  Function Name : ProcessNewTransportStreamCDT
*  Description   :
*
*  Parameters    : tsref, xconn
*  Changes       :
*  Returns       : None
*
******************************************************************************/
static void ProcessNewTransportStreamCDT(TRANSPORT_REF *tsref, XCONNECTION xconn)
{
    (*table_cdt.class->NewTransportStream)((TABLE *)(void *)&table_cdt, tsref, xconn);

}

/*******************************************************************************
*
*  Function Name : ProcessNewTransportStreamDSMCC
*  Description   :
*
*  Parameters    : tsref, xconn
*  Changes       :
*  Returns       : None
*
******************************************************************************/
static void ProcessNewTransportStreamDSMCC(TRANSPORT_REF *tsref, XCONNECTION xconn)
{
#ifdef DSMCC_USED
    (*table_dsmcc.class->NewTransportStream)((TABLE *)(void *)&table_dsmcc, tsref, xconn);
#endif
}

/*******************************************************************************
*
*  Function Name : ProcessNewTransportStreamAIT
*  Description   :
*
*  Parameters    : tsref, xconn
*  Changes       :
*  Returns       : None
*
******************************************************************************/
static void ProcessNewTransportStreamAIT(TRANSPORT_REF *tsref, XCONNECTION xconn)
{
#ifdef NORTH_AMERICAN_CABLE
    (*table_ait.class->NewTransportStream)((TABLE *)(void *)&table_ait, tsref, xconn);
#endif
}

/*******************************************************************************
*
*  Function Name : ProcessNewTransportStreamDEA
*  Description   :
*
*  Parameters    : tsref, xconn
*  Changes       :
*  Returns       : None
*
******************************************************************************/
static void ProcessNewTransportStreamDEA(TRANSPORT_REF *tsref, XCONNECTION xconn)
{
#ifdef NORTH_AMERICAN_CABLE
    (*table_dea.class->NewTransportStream)((TABLE *)(void *)&table_dea, tsref, xconn);
#endif
}

/*******************************************************************************
*
*  Function Name : ProcessNewTransportStreamNIT
*  Description   :
*
*  Parameters    : tsref, xconn
*  Changes       :
*  Returns       : None
*
******************************************************************************/
static void ProcessNewTransportStreamEIT(TRANSPORT_REF *tsref, XCONNECTION xconn)
{
    /* dummy function */
}
/*******************************************************************************
*
*  Function Name : ProcessNewTransportStreamCAT
*  Description      :
*
*  Parameters    : tsref, xconn
*  Changes         :
*  Returns       : None
*
******************************************************************************/
static void ProcessNewTransportStreamCAT(TRANSPORT_REF *tsref, XCONNECTION xconn)
{
#ifdef VG_SESSION_SUPPORT
    (*table_cat.class->NewTransportStream)((TABLE *)(void *)&table_cat, tsref, xconn);
#endif

}

/*******************************************************************************
*
*  Function Name : DescheduleTable_NIT
*  Description   :
*
*  Parameters    : xconn
*  Changes       :
*  Returns       : None
*
******************************************************************************/
static void DescheduleTable_NIT(XCONNECTION xconn)
{
    (*table_nit.class->DescheduleTable)((TABLE *)&table_nit, xconn);
    return;
}

/*******************************************************************************
*
*  Function Name : DescheduleTable_BAT
*  Description   :
*
*  Parameters    : xconn
*  Changes       :
*  Returns       : None
*
******************************************************************************/
static void DescheduleTable_BAT(XCONNECTION xconn)
{
    (*table_bat.class->DescheduleTable)((TABLE *)&table_bat, xconn);

}

/*******************************************************************************
*
*  Function Name : DescheduleTable_Dummy
*  Description   :
*
*  Parameters    : xconn
*  Changes       :
*  Returns       : None
*
******************************************************************************/
static void DescheduleTable_Dummy(XCONNECTION xconn)
{
    /*Dummy function*/
}

/*******************************************************************************
*
*  Function Name : DescheduleTable_OOB
*  Description   :
*
*  Parameters    : xconn
*  Changes       :
*  Returns       : None
*
******************************************************************************/
static void DescheduleTable_OOB(XCONNECTION xconn)
{
#ifdef OCT_USED
    (*oob_configuration_table.class->DescheduleTable)((TABLE*)(void *)&oob_configuration_table, xconn);
#endif
}

/*******************************************************************************
*
*  Function Name : DescheduleTable_SDT
*  Description   :
*
*  Parameters    : xconn
*  Changes       :
*  Returns       : None
*
******************************************************************************/
static void DescheduleTable_SDT(XCONNECTION xconn)
{
    (*table_sdt.class->DescheduleTable)((TABLE *)(void *)&table_sdt, xconn);
}

/*******************************************************************************
*
*  Function Name : DescheduleTable_TDT
*  Description   :
*
*  Parameters    : xconn
*  Changes       :
*  Returns       : None
*
******************************************************************************/
static void DescheduleTable_TDT(XCONNECTION xconn)
{
    (*table_tdt.class->DescheduleTable)(&table_tdt, xconn);
}

/*******************************************************************************
*
*  Function Name : DescheduleTable_TOT
*  Description   :
*
*  Parameters    : xconn
*  Changes       :
*  Returns       : None
*
******************************************************************************/
static void DescheduleTable_TOT(XCONNECTION xconn)
{
    (*table_tot.class->DescheduleTable)((TABLE *)(void *)&table_tot, xconn);
}

/*******************************************************************************
*
*  Function Name : DescheduleTable_AZ
*  Description   :
*
*  Parameters    : xconn
*  Changes       :
*  Returns       : None
*
******************************************************************************/
static void DescheduleTable_AZ(XCONNECTION xconn)
{
#ifdef AZ_MODULE
    (*language_module_table.class->DescheduleTable)((TABLE *)(void *)&language_module_table, xconn);
    (*service_module_table.class->DescheduleTable)((TABLE *)(void *)&service_module_table, xconn);
    (*event_module_table.class->DescheduleTable)((TABLE *)(void *)&event_module_table, xconn);
#endif
}

/*******************************************************************************
*
*  Function Name : DescheduleTable_PPV
*  Description   :
*
*  Parameters    : xconn
*  Changes       :
*  Returns       : None
*
******************************************************************************/
static void DescheduleTable_PPV(XCONNECTION xconn)
{
#ifdef PPV_MULTIOFFER_SUPPORT
    (*table_moe.class->DescheduleTable)((TABLE *)(void *)&table_moe, xconn);
    (*table_moo.class->DescheduleTable)((TABLE *)(void *)&table_moo, xconn);
    (*table_moc.class->DescheduleTable)((TABLE *)(void *)&table_moc, xconn);
#endif
}

/*******************************************************************************
*
*  Function Name : DescheduleTable_PDT
*  Description   :
*
*  Parameters    : xconn
*  Changes       :
*  Returns       : None
*
******************************************************************************/
static void DescheduleTable_PDT(XCONNECTION xconn)
{
    (*table_pdt.class->DescheduleTable)((TABLE *)(void *)&table_pdt, xconn);
}

/*******************************************************************************
*
*  Function Name : DescheduleTable_CDT
*  Description   :
*
*  Parameters    : xconn
*  Changes       :
*  Returns       : None
*
******************************************************************************/
static void DescheduleTable_CDT(XCONNECTION xconn)
{
    (*table_cdt.class->DescheduleTable)((TABLE *)(void *)&table_cdt, xconn);
}

/*******************************************************************************
*
*  Function Name : DescheduleTable_EIT
*  Description   :
*
*  Parameters    : xconn
*  Changes       :
*  Returns       : None
*
******************************************************************************/
static void DescheduleTable_EIT(XCONNECTION xconn)
{
#ifndef CORE_DISABLE_DVBSI
    (*table_eit_sc.class->DescheduleTable)((TABLE *)(void *)&table_eit_sc, xconn);
#endif /* !CORE_DISABLE_DVBSI */
    (*table_eit_ref.class->DescheduleTable)((TABLE *)(void *)&table_eit_ref, xconn);
#ifdef ENABLE_EITPF_OTHERS_SUPPORT
    (*table_eit_pfo.class->DescheduleTable)((TABLE *)(void *)&table_eit_pfo, xconn);
#endif /* ENABLE_EITPF_OTHERS_SUPPORT */
}

/*******************************************************************************
*
*  Function Name : DescheduleTable_SKEVTB
*  Description   :
*
*  Parameters    : xconn
*  Changes       :
*  Returns       : None
*
******************************************************************************/
static void DescheduleTable_SKEVTB(XCONNECTION xconn)
{
#ifdef SKEVT_B_SCHEDULE
    (*table_skevtb_sc.class->DescheduleTable)((TABLE *)(void *)&table_skevtb_sc, xconn);
#endif /*SKEVT_B_SCHEDULE */
}
/*******************************************************************************
*
*  Function Name : DescheduleTable_CAT
*  Description   :
*
*  Parameters    : xconn
*  Changes       :
*  Returns       : None
*
******************************************************************************/
static void DescheduleTable_CAT(XCONNECTION xconn)
{
#ifdef VG_SESSION_SUPPORT
    (*table_cat.class->DescheduleTable)((TABLE *)&table_cat, xconn);
#endif /* VG_SESSION_SUPPORT */
}

/*******************************************************************************
*
*  Function Name : ScheduleTable_NIT
*  Description   :
*
*  Parameters    : xconn
*  Changes       :
*  Returns       : None
*
******************************************************************************/
static void ScheduleTable_NIT(XCONNECTION xconn)
{
    (*table_nit.class->ScheduleTable)((TABLE *)&table_nit, xconn);
}

/*******************************************************************************
*
*  Function Name : ScheduleTable_BAT
*  Description   :
*
*  Parameters    : xconn
*  Changes       :
*  Returns       : None
*
******************************************************************************/
static void ScheduleTable_BAT(XCONNECTION xconn)
{
    (*table_bat.class->ScheduleTable)((TABLE *)&table_bat, xconn);

}

/*******************************************************************************
*
*  Function Name : ScheduleTable_Dummy
*  Description   :
*
*  Parameters    : xconn
*  Changes       :
*  Returns       : None
*
******************************************************************************/
static void ScheduleTable_Dummy(XCONNECTION xconn)
{
    /*Dummy function*/
}

/*******************************************************************************
*
*  Function Name : ScheduleTable_OOB
*  Description   :
*
*  Parameters    : xconn
*  Changes       :
*  Returns       : None
*
******************************************************************************/
static void ScheduleTable_OOB(XCONNECTION xconn)
{
#ifdef OCT_USED
    (*oob_configuration_table.class->ScheduleTable)((TABLE*)(void *)&oob_configuration_table, xconn);
#endif
}

/*******************************************************************************
*
*  Function Name : ScheduleTable_SDT
*  Description   :
*
*  Parameters    : xconn
*  Changes       :
*  Returns       : None
*
******************************************************************************/
static void ScheduleTable_SDT(XCONNECTION xconn)
{
    (*table_sdt.class->ScheduleTable)((TABLE *)(void *)&table_sdt, xconn);
}

/*******************************************************************************
*
*  Function Name : ScheduleTable_TDT
*  Description   :
*
*  Parameters    : xconn
*  Changes       :
*  Returns       : None
*
******************************************************************************/
static void ScheduleTable_TDT(XCONNECTION xconn)
{
    (*table_tdt.class->ScheduleTable)(&table_tdt, xconn);
}

/*******************************************************************************
*
*  Function Name : ScheduleTable_TOT
*  Description   :
*
*  Parameters    : xconn
*  Changes       :
*  Returns       : None
*
******************************************************************************/
static void ScheduleTable_TOT(XCONNECTION xconn)
{
    (*table_tot.class->ScheduleTable)((TABLE *)(void *)&table_tot, xconn);
}

/*******************************************************************************
*
*  Function Name : ScheduleTable_AZ
*  Description   :
*
*  Parameters    : xconn
*  Changes       :
*  Returns       : None
*
******************************************************************************/
static void ScheduleTable_AZ(XCONNECTION xconn)
{
#ifdef AZ_MODULE
    (*language_module_table.class->ScheduleTable)((TABLE *)(void *)&language_module_table, xconn);
    (*service_module_table.class->ScheduleTable)((TABLE *)(void *)&service_module_table, xconn);
    (*event_module_table.class->ScheduleTable)((TABLE *)(void *)&event_module_table, xconn);
#endif
}

/*******************************************************************************
*
*  Function Name : ScheduleTable_PPV
*  Description   :
*
*  Parameters    : xconn
*  Changes       :
*  Returns       : None
*
******************************************************************************/
static void ScheduleTable_PPV(XCONNECTION xconn)
{
#ifdef PPV_MULTIOFFER_SUPPORT
    (*table_moe.class->ScheduleTable)((TABLE *)(void *)&table_moe, xconn);
    (*table_moo.class->ScheduleTable)((TABLE *)(void *)&table_moo, xconn);
    (*table_moc.class->ScheduleTable)((TABLE *)(void *)&table_moc, xconn);
#endif
}

/*******************************************************************************
*
*  Function Name : ScheduleTable_PDT
*  Description   :
*
*  Parameters    : xconn
*  Changes       :
*  Returns       : None
*
******************************************************************************/
static void ScheduleTable_PDT(XCONNECTION xconn)
{
    (*table_pdt.class->ScheduleTable)((TABLE *)(void *)&table_pdt, xconn);
}

/*******************************************************************************
*
*  Function Name : ScheduleTable_CDT
*  Description   :
*
*  Parameters    : xconn
*  Changes       :
*  Returns       : None
*
******************************************************************************/
static void ScheduleTable_CDT(XCONNECTION xconn)
{
    (*table_cdt.class->ScheduleTable)((TABLE *)(void *)&table_cdt, xconn);
}

/*******************************************************************************
*
*  Function Name : ScheduleTable_EITSCFASTLOAD
*  Description   :
*
*  Parameters    : xconn
*  Changes       :
*  Returns       : None
*
******************************************************************************/
#ifdef EITSC_FAST_LOAD
static void ScheduleTable_EITSCFASTLOAD(XCONNECTION xconn)
{
    if (EITSC_TABLE_STATE_ACQUISITION == table_eit_sc.acquisition_state)
    {
        if (dbm_step_scan_running != TRUE)
        {
            /* CQ 881507 */
            /* Clear the EIT timer and set it */
            SetEITFastLoadTimer();
        }
        EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,  "ScheduleTable_EITSCFASTLOAD", "Schedule PF and start the timer to schedule EIT_SC"));
        (*table_eit_ref.class->ScheduleTable)((TABLE *)(void *)&table_eit_ref, xconn);
    }
    else
    {
        (*table_eit_sc.class->ScheduleTable)((TABLE *)(void *)&table_eit_sc, xconn);
        (*table_eit_ref.class->ScheduleTable)((TABLE *)(void *)&table_eit_ref, xconn);
    }
}
#else
/*******************************************************************************
*
*  Function Name : ScheduleTable_EITSCNOFASTLOAD
*  Description   :
*
*  Parameters    : xconn
*  Changes       :
*  Returns       : None
*
******************************************************************************/
static void ScheduleTable_EITSCNOFASTLOAD(XCONNECTION xconn)
{
#ifndef CORE_DISABLE_DVBSI
    /* No need to check dbm tsref->valid here, as schedule request will be validated in ScheduleTable() */
    if(EitScGetFlashState()!= FLASH_ACCESSING)
    {
        (*table_eit_sc.class->ScheduleTable)((TABLE *)(void *)&table_eit_sc, xconn);
    }
#endif /* !CORE_DISABLE_DVBSI */
    (*table_eit_ref.class->ScheduleTable)((TABLE *)(void *)&table_eit_ref, xconn);
#ifdef ENABLE_EITPF_OTHERS_SUPPORT
    (*table_eit_pfo.class->ScheduleTable)((TABLE *)(void *)&table_eit_pfo, xconn);
#endif /* ENABLE_EITPF_OTHER */
}

#endif
/*******************************************************************************
*
*  Function Name : ScheduleTable_EIT
*  Description   :
*
*  Parameters    : xconn
*  Changes       :
*  Returns       : None
*
******************************************************************************/
static void ScheduleTable_EIT(XCONNECTION xconn)
{
#ifdef EITSC_FAST_LOAD
    ScheduleTable_EITSCFASTLOAD(xconn);
#else
    ScheduleTable_EITSCNOFASTLOAD(xconn);
#endif
}

static void ScheduleTable_SKEVTB(XCONNECTION xconn)
{
#ifdef SKEVT_B_SCHEDULE
    (*table_skevtb_sc.class->ScheduleTable)((TABLE *)(void *)&table_skevtb_sc, xconn);
#endif /*SKEVT_B_SCHEDULE*/
}
/*******************************************************************************
*
*  Function Name : ScheduleTable_CAT
*  Description   :
*
*  Parameters    : xconn
*  Changes       :
*  Returns       : None
*
******************************************************************************/
static void ScheduleTable_CAT(XCONNECTION xconn)
{
#ifdef VG_SESSION_SUPPORT
    (*table_cat.class->ScheduleTable)((TABLE *)&table_cat, xconn);
#endif /* VG_SESSION_SUPPORT */
}

#endif
