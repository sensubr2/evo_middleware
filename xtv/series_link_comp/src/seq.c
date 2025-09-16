/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV PSC
*  Task/Module Name    :
*  File Name           :  SEQ
*  Author              :
*  Originated          :  21/08/01  09:00:00
*
*  Description         : Control Manager
*					   :
*                      : 
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 30 $$Author: Isloutsk $$Date: 2/09/04 4:49p $
*
******************************************************************************/


/****************************************************************
*							VSS									*
*****************************************************************
*$Archive: /Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3.1/XTVSer/Series/src/seq.c $						
*$Author: Isloutsk $ 	mkrause											
*$Date: 2/09/04 4:49p $ 						
*$Modtime: 2/09/04 11:09a $ 	
*$Revision: 30 $ 	VSS version number							
*$Workfile: seq.c $ 	File name										
*$History: seq.c $ 	File history, VSS format						
 * 
 * *****************  Version 30  *****************
 * User: Isloutsk     Date: 2/09/04    Time: 4:49p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3.1/XTVSer/Series/src
 * 
 * *****************  Version 26  *****************
 * User: Isloutsk     Date: 1/25/04    Time: 7:15p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3.1/XTVSer/Series/src
 * 
 * *****************  Version 25  *****************
 * User: Mkraus       Date: 1/15/04    Time: 9:01p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3.1/XTVSer/Series/src
 * removed xpcl.c and main.c from makefile
 * set main file under ifdef demo
 * replaced XPROGRAMHANDLE with XPROGHANDLE
 * removed xpcl priority and getpropfunction
 * put include files in begining of xvod_p.h file
 * added xtvset_common.h
 * changed OTV_ENV to MW_OPENTV
 * replaced xsi_event_ref with MW_EVENT_REF and LOCATOR_EVENT upon need
 * checked return stat of PSCTYPE
 * replaced CATALOG with XCATALOG were needed and added values to add item
 * gave names to catalog views
 * changed names of priorites,messages,sorts and filters
 * seq only handle few notifications
 * removed calls to xpcl
 * in xvod.c put demo locators in ifdef
 * cast to char* sometimes
 * 
 * *****************  Version 23  *****************
 * User: Mkraus       Date: 6/19/03    Time: 5:45p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3/XTVSer/Series/src
 * use getdb client
 * 
 * *****************  Version 22  *****************
 * User: Mkraus       Date: 6/16/03    Time: 5:52p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3/XTVSer/Series/src
 * added cdbhandle to messgae handling functions
 * 
 * *****************  Version 21  *****************
 * User: Mkraus       Date: 3/27/03    Time: 3:29p
 * Updated in $/Tree/MODULES/XTVSer/Series_Phase3/src
 * pvr2 and new bdom merge
 * 
 * *****************  Version 21  *****************
 * User: Mkraus       Date: 3/18/03    Time: 2:48p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_NewbDOM/XTVSer/Series/src
 * merge with pvr2 and bug fixes
 * 
 * *****************  Version 22  *****************
 * User: Mkraus       Date: 3/12/03    Time: 5:23p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/ST5514_OpenTV_PACE_SeriesLink/xtvser/Series/src
 * changed task priority
 * 
 * *****************  Version 21  *****************
 * User: Mkraus       Date: 3/05/03    Time: 5:23p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/ST5514_OpenTV_PACE_SeriesLink/xtvser/Series/src
 * PVR2-changed task priority
 * 
 * *****************  Version 19  *****************
 * User: Mkraus       Date: 11/18/02   Time: 3:47p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE/XTVSer/Series/src
 * print fatal error
 * 
 * *****************  Version 18  *****************
 * User: Mkraus       Date: 11/03/02   Time: 2:28p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE/XTVSer/Series/src
 * increase task msg queue to 40
 * 
 * *****************  Version 17  *****************
 * User: Mkraus       Date: 10/23/02   Time: 12:36p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE/XTVSer/Series/src
 * changed debug
 * replaced CATALOG_Lock with SERPSC_Lock
 * 
 * *****************  Version 16  *****************
 * User: Mkraus       Date: 10/08/02   Time: 3:47p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE/XTVSer/Series/src
 * diffrences in non debug testing
 * 
 * *****************  Version 15  *****************
 * User: Mkraus       Date: 9/04/02    Time: 6:46p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE/XTVSer/Series/src
 * 1 catalog handle for series task, and one for epg task
 * improved preformance test
 * 
 * *****************  Version 14  *****************
 * User: Mkraus       Date: 9/02/02    Time: 10:34a
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE/XTVSer/Series/src
 * changed what debug and perfomance tests
 * 
 * *****************  Version 13  *****************
 * User: Mkraus       Date: 8/29/02    Time: 6:48p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/PC_OpenTV_SeriesLink/XTVSer/Series/src
 * 
 * *****************  Version 12  *****************
 * User: Mkraus       Date: 8/28/02    Time: 5:42p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/PC_OpenTV_SeriesLink/XTVSer/Series/src
 * changed preformance tests
 * 
 * *****************  Version 11  *****************
 * User: Mkraus       Date: 8/25/02    Time: 4:39p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/PC_OpenTV_SeriesLink/XTVSer/Series/src
 * SERIES_HandleDeleted changed, and called from PSC notification
 * 
 * *****************  Version 10  *****************
 * User: Mkraus       Date: 8/22/02    Time: 12:30p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_SeriesLink/XTVSer/Series/src
 * changed xinfo owner to client bits
 * alarm init is before bdom & xvod initilizations
 * EVBOOK handle non resolved events
 * in merge strategy - if no xtv, and strategy reminder, set reminder
 * debug of series id in locator parsing
 * debug in active bit
 * remove unneeded functions from serbook
 * removed get owner functions
 * changed big psc test
 * 
 * *****************  Version 9  *****************
 * User: Mkraus       Date: 8/13/02    Time: 5:19p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/PC_OpenTV_SeriesLink/XTVSer/Series/src
 * SERCRIDRES_IsMsg, SEQ_IsMsg
 * CRIDRES relate to all bdom messages
 * use XVOD_Return
 * 
 * *****************  Version 8  *****************
 * User: Mkraus       Date: 8/13/02    Time: 10:55a
 * Updated in $/Tree/ENVIRONMENTS/Sky+/PC_OpenTV_SeriesLink/XTVSer/Series/src
 * added CRID_TABLE_CAROUSEL
 * 
 * *****************  Version 7  *****************
 * User: Mkraus       Date: 8/11/02    Time: 1:52p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/PC_OpenTV_SeriesLink/XTVSer/Series/src
 * prepare for full PC TEST
 * 
 * *****************  Version 6  *****************
 * User: Mkraus       Date: 7/31/02    Time: 5:36p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/PC_OpenTV_SeriesLink/XTVSer/Series/src
 * new db :
 * no rec handle, a new client handle
 * write lock and read lock
 * series calls crid res
 * 
 * *****************  Version 5  *****************
 * User: Mkraus       Date: 7/25/02    Time: 11:33a
 * Updated in $/Tree/ENVIRONMENTS/Sky+/PC_OpenTV_SeriesLink/XTVSer/Series/src
 * removed crid monitor by timer
 * 
 * *****************  Version 4  *****************
 * User: Mkraus       Date: 7/18/02    Time: 5:47p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/PC_OpenTV_SeriesLink/XTVSer/Series/src
 * SEQ_Run call series init:NEED TO CHANGE????
 * 
 * *****************  Version 3  *****************
 * User: Mkraus       Date: 7/16/02    Time: 12:30p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/PC_OpenTV_SeriesLink/XTVSer/Series/src
 * SEQ:use Regular filter of psc
 * 
 * *****************  Version 2  *****************
 * User: Mkraus       Date: 7/09/02    Time: 7:03p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/PC_OpenTV_SeriesLink/XTVSer/Series/src
 * reduced number of psc notifications to handle
 * 
 * *****************  Version 8  *****************
 * User: Mkraus       Date: 7/01/02    Time: 6:46p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/xvod/src
 * changed SEQ_Filter
 * 
 * *****************  Version 7  *****************
 * User: Mkraus       Date: 6/26/02    Time: 5:16p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/xvod/src
 * SeriesBooker add and delete
 * EventBooker 
 * crid booker
 * no need to handle failed property change
 * removed properties: series id, episode number, num of episodes
 * default crid handeling
 * no crid db monitoring
 * 
 * *****************  Version 6  *****************
 * User: Mkraus       Date: 6/19/02    Time: 11:00a
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/xvod/src
 * use all pvr messages
 * don't use owner
 * 
 * *****************  Version 5  *****************
 * User: Mkraus       Date: 6/12/02    Time: 7:25p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/xvod/src
 * use new client api
 * 
 * *****************  Version 4  *****************
 * User: Mkraus       Date: 5/23/02    Time: 1:58p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/xvod/src
 * 21.1.1
 * run is done from task
 * 
 * *****************  Version 3  *****************
 * User: Mkraus       Date: 5/23/02    Time: 12:02p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/xvod/src
 * change in order of init and run
 * 
 * *****************  Version 2  *****************
 * User: Mkraus       Date: 5/20/02    Time: 7:24p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/xvod/src
 * enviroment setted
 * 
 * *****************  Version 1  *****************
 * User: Mkraus       Date: 5/19/02    Time: 1:18p
 * Created in $/XVOD/src
 * 
 * *****************  Version 1  *****************
 * User: Mkraus       Date: 5/19/02    Time: 1:16p
 * Created in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/XVOD/src
 * xvod-series engine
 * 
 * *****************  Version 66  *****************
 * User: Mkraus       Date: 5/15/02    Time: 3:30p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * set added as linked
 * 
 * *****************  Version 65  *****************
 * User: Mkraus       Date: 5/06/02    Time: 3:44p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * 
 * *****************  Version 64  *****************
 * User: Mkraus       Date: 4/28/02    Time: 3:45p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * crid and upid are just ulong
 * series id is ulong
 * check if in process in state machine
 * 
 * *****************  Version 63  *****************
 * User: Mkraus       Date: 4/28/02    Time: 9:57a
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * SEQ:notify function from cridres,reduced
 * series_engine,epsides_counter,
 * 
 * *****************  Version 62  *****************
 * User: Mkraus       Date: 4/18/02    Time: 3:34p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * event handeling in call back-not through message
 * find by ref before add item
 * 
 * *****************  Version 61  *****************
 * User: Mkraus       Date: 4/18/02    Time: 11:59a
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * listen to crid res db monitoring
 * 
 * *****************  Version 60  *****************
 * User: Mkraus       Date: 4/04/02    Time: 9:36a
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * 16.0.0
 * EVINFO use only requests, ask for logical service only
 * get evinfo basic not full event info
 * one svl handle to entire system
 * no internal evinfo messages
 * evinfo works on SEQ task
 * evinfo relate onl y to new version and avaialble messages of si
 * pconf contains find locator
 * add SERIES_ENGINE ifdef, and set many SEQ functions under this
 * flag.
 * special book item for series
 * changed EVINFO_Request
 * removed redundent types and functions
 * added in bdom flag of bdom_loaded
 * 
 * *****************  Version 59  *****************
 * User: Mkraus       Date: 3/26/02    Time: 2:24p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * test big psc
 * 
 * *****************  Version 58  *****************
 * User: Mkraus       Date: 3/19/02    Time: 6:36p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * added series time stamp
 * 
 * *****************  Version 57  *****************
 * User: Mkraus       Date: 3/14/02    Time: 10:24a
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * support series info from crid table
 * changes to event info state machine,
 * changes to series,
 * changes in traverse of crid resolver
 * changes to SEQ handlenode
 * 
 * *****************  Version 56  *****************
 * User: Mkraus       Date: 3/12/02    Time: 11:52a
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * new fs
 * more changes to support series
 * 
 * *****************  Version 55  *****************
 * User: Mkraus       Date: 3/07/02    Time: 11:59a
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * 14.3.0
 * xpid (xupid) isn't a string but a structure like crid.
 * string size of xpid (when converted) is 15+1
 * 
 * *****************  Version 54  *****************
 * User: Mkraus       Date: 2/28/02    Time: 5:49p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * 14.2.3
 * all chstat functions return is_del
 * chstat_init when adding a script handle failed programs according to
 * script
 * 
 * *****************  Version 53  *****************
 * User: Mkraus       Date: 2/28/02    Time: 10:36a
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * traverse check if expired
 * 
 * *****************  Version 52  *****************
 * User: Mkraus       Date: 2/19/02    Time: 4:21p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * changing event info request and import to be more generic-without
 * message
 * start changing crid from string to generic
 * 
 * *****************  Version 51  *****************
 * User: Mkraus       Date: 2/18/02    Time: 1:29p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * 14.0.0 event info use extended messages instead of storing address
 * 
 * *****************  Version 50  *****************
 * User: Mkraus       Date: 2/17/02    Time: 3:20p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * 13.1.1
 * new functions to parse numbers from a string (depends on base)
 * XSTRING_NumParser
 * upid and crid size becomes 8 char instead of 64
 * check updates even with real bdom
 * 
 * *****************  Version 49  *****************
 * User: Mkraus       Date: 2/14/02    Time: 1:54p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * more debug and handeling crid loaded
 * 
 * *****************  Version 47  *****************
 * User: Mkraus       Date: 1/30/02    Time: 7:15p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * print error if there aren't enough requests
 * 
 * *****************  Version 46  *****************
 * User: Mkraus       Date: 1/29/02    Time: 5:19p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * evinfo retrieve takes info from process 
 * and it send message to deactivate request and to re-handle it.
 * new concept of XEVINFO_BASIC and a client
 * 
 * *****************  Version 45  *****************
 * User: Mkraus       Date: 1/28/02    Time: 5:31p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * number of eveinfo in client is equal to number of requests
 * 
 * *****************  Version 44  *****************
 * User: Mkraus       Date: 1/28/02    Time: 5:15p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * 
 * *****************  Version 43  *****************
 * User: Mkraus       Date: 1/28/02    Time: 3:56p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * 12.5.0
 * evinfo use buffer of requests from client-changed api's of request and
 * retrieve
 * 
 * *****************  Version 42  *****************
 * User: Mkraus       Date: 1/27/02    Time: 4:24p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * version for test only-evinfo does nothing
 * 
 * *****************  Version 41  *****************
 * User: Mkraus       Date: 1/27/02    Time: 11:29a
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * chstat without lock
 * activate_item in SEQ does lock after conflict handeling
 * 
 * *****************  Version 40  *****************
 * User: Mkraus       Date: 1/27/02    Time: 10:17a
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * add script option
 * 
 * *****************  Version 39  *****************
 * User: Mkraus       Date: 1/24/02    Time: 7:19p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * 12.4.1BAD
 * test more thatn one client
 * without catalog writing to disk after each property
 * print activated crids
 * set num of series to 8 
 * test many events at once
 * set value for dvb service in event info
 * set more values incase not using otv handles in event info
 * Dom elemtn attirbute returns legth of element value
 * increased tag size
 * evinfo use catalog lock
 * 
 * *****************  Version 38  *****************
 * User: Mkraus       Date: 1/23/02    Time: 2:45p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * 12.4.0
 * SEQ_P handle all task functions
 * defined CRID_NOTIFY_CLASS,CRID_TABLE_LOADED,CRID_TABLE_UPDATED
 * evinfo has its own task
 * xmwinit call specifc mw notify and not general notify
 * mw notify send only needed messages from middleware and not all
 * messages
 * evinfo set timer at begining of request
 * SEQ_P handle all task functions
 * defined CRID_NOTIFY_CLASS,CRID_TABLE_LOADED,CRID_TABLE_UPDATED
 * evinfo has its own task
 * xmwinit call specifc mw notify and not general notify
 * mw notify send only needed messages from middleware and not all
 * messages
 * evinfo set timer at begining of request
 * 
 * 
 * *****************  Version 37  *****************
 * User: Mkraus       Date: 1/21/02    Time: 4:53p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * Event info use tags to recognize requests
 * SEQ message queue increased
 * change print stat to print only used requests
 * remove un-needed free handle from SEQ_book_item
 * 
 * *****************  Version 36  *****************
 * User: Mkraus       Date: 1/17/02    Time: 5:43p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * change order of cridres and xpcl, so xpcl will run when cridres is
 * already ready
 * added function:SEQ_GetCatalogHandleByOwner
 * 
 * *****************  Version 35  *****************
 * User: Mkraus       Date: 1/15/02    Time: 7:25p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * added another hardcoded script-series
 * 
 * *****************  Version 34  *****************
 * User: Mkraus       Date: 1/15/02    Time: 10:01a
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * split generic event info and non generic into 2 files
 * 
 * *****************  Version 33  *****************
 * User: Mkraus       Date: 1/10/02    Time: 6:11p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * fixes to debug
 * fixes to retrieve management and event status
 * store requst basic needs in info at activate
 * 
 * *****************  Version 32  *****************
 * User: Mkraus       Date: 1/10/02    Time: 2:07p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * 
 * *****************  Version 31  *****************
 * User: Mkraus       Date: 1/10/02    Time: 12:26p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * evinfo use queue of requests, and list of handles to try and book more
 * than one event at a time.evinfo alos handle errors.
 * 
 * *****************  Version 30  *****************
 * User: Mkraus       Date: 1/09/02    Time: 10:02a
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * event info few requests and handle errors
 * 
 * *****************  Version 29  *****************
 * User: Mkraus       Date: 1/08/02    Time: 2:04p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * Traverse calls TrvaerseLocators with ifdef LOCATORS_ONLY
 * 
 * *****************  Version 28  *****************
 * User: Mkraus       Date: 1/07/02    Time: 10:55a
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * 10.0.0-check crid expiration
 * write to disk every commit
 * change booker api
 * book few crids one after the other
 * added set_filter_sort to to XPCL_Open,DB_Open and CRID_Open
 * pfilter calls history and profiler
 * 
 * *****************  Version 27  *****************
 * User: Mkraus       Date: 1/02/02    Time: 6:51p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * handle updates notifications
 * 
 * *****************  Version 26  *****************
 * User: Mkraus       Date: 1/02/02    Time: 12:39p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * resolve process work by checking if item exist and has locators
 * 
 * *****************  Version 25  *****************
 * User: Mkraus       Date: 1/02/02    Time: 10:40a
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * change functions names:
 * EVINFO_Request and Retrieve
 * SERCRIDRES_FindLocators to TraverseLocators
 * Traverse work with node functions
 * fixed bug in HISTORY_addNewItem
 * 
 * *****************  Version 24  *****************
 * User: Mkraus       Date: 12/18/01   Time: 1:58p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * remove deleted msg
 * 
 * *****************  Version 23  *****************
 * User: Mkraus       Date: 12/05/01   Time: 3:25p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * added history monitoring
 * 
 * *****************  Version 22  *****************
 * User: Mkraus       Date: 12/05/01   Time: 10:26a
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * history (v 0.1)-store programs when deleted , if stored-avoid booking
 * them through xvod, use locators as upid
 * 
 * *****************  Version 21  *****************
 * User: Mkraus       Date: 12/02/01   Time: 3:01p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * 9.2.0-removed CRID_USE and some debug
 * 
 * *****************  Version 20  *****************
 * User: Mkraus       Date: 12/02/01   Time: 11:02a
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * 9.1.0-prints strings with size,removed XPCL_USE define
 * 
 * *****************  Version 19  *****************
 * User: Mkraus       Date: 11/22/01   Time: 5:33p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * 8.1.5-changed crid id to be a structure which contains a fixed size
 * string
 * fixed last sscanf issues
 * 
 * *****************  Version 18  *****************
 * User: Mkraus       Date: 11/21/01   Time: 9:42a
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * 8.1.3 - REMOVED use of SscanfExtended, as it seems to cause exception.
 * added fatal error to SEQ
 * removed un-needed functions
 * 
 * *****************  Version 17  *****************
 * User: Mkraus       Date: 10/14/01   Time: 6:04p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * crid size changed
 * 
 * *****************  Version 16  *****************
 * User: Mkraus       Date: 10/10/01   Time: 7:25p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * put new bdom code under bdom_full
 * 
 * *****************  Version 15  *****************
 * User: Mkraus       Date: 10/10/01   Time: 6:46p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * preparations to new bdom thinking
 * 
 * *****************  Version 14  *****************
 * User: Mkraus       Date: 9/30/01    Time: 6:49p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * findLocators return value
 * 
 * *****************  Version 13  *****************
 * User: Mkraus       Date: 9/30/01    Time: 3:48p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * crid string is in an appropriate size
 * 
 * *****************  Version 12  *****************
 * User: Mkraus       Date: 9/25/01    Time: 7:21p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * added what strings
 * 
 * *****************  Version 11  *****************
 * User: Mkraus       Date: 9/25/01    Time: 7:13p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * xpcl_xvod doesn't return error at first time
 * cridres_addnew return crid id
 * 
 * *****************  Version 10  *****************
 * User: Mkraus       Date: 9/25/01    Time: 5:02p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * prepare criddom
 * SEQ calls crid res
 * add crid res search func:find locators
 * 
 * *****************  Version 9  *****************
 * User: Mkraus       Date: 9/24/01    Time: 4:30p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * crid resolver calls db
 * prepare booking code
 * 
 * *****************  Version 8  *****************
 * User: Mkraus       Date: 9/16/01    Time: 6:32p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * SEQ opens catalog at init time
 * xvod is called in xpcl_run
 * 
 * *****************  Version 7  *****************
 * User: Mkraus       Date: 9/13/01    Time: 6:07p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * fixed xpcl,crid, and history properties
 * init of personalization is done after general init.
 * 
 * *****************  Version 6  *****************
 * User: Mkraus       Date: 9/12/01    Time: 6:06p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * xpcl calls clever refresh
 * xpcl bug fixes
 * 
 * *****************  Version 5  *****************
 * User: Mkraus       Date: 9/10/01    Time: 4:00p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * handle messages only if task handle is diffrent then 0
 * 
 * *****************  Version 4  *****************
 * User: Mkraus       Date: 9/10/01    Time: 2:15p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * changes for xpcl chaeking
 * 
 * *****************  Version 3  *****************
 * User: Mkraus       Date: 9/10/01    Time: 11:19a
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * wait to get task handle
 * 
 * *****************  Version 2  *****************
 * User: Mkraus       Date: 9/09/01    Time: 5:18p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * handle content priority
 * 
 * *****************  Version 1  *****************
 * User: Mkraus       Date: 9/09/01    Time: 11:06a
 * Created in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * 
 * *****************  Version 21  *****************
 * User: Mkraus       Date: 9/09/01    Time: 11:03a
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * moved task functions to SEQ_p
 * 
 * *****************  Version 20  *****************
 * User: Mkraus       Date: 9/06/01    Time: 7:28p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * fixed few bugs
 * 
 * *****************  Version 19  *****************
 * User: Mkraus       Date: 9/05/01    Time: 6:58p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * size conflict to be dealt before adding event
 * seperated adding item, from conflict cheking
 * 
 * *****************  Version 18  *****************
 * User: Mkraus       Date: 9/05/01    Time: 2:09p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * change is_lock to is_busy, and client to request
 * relate to avaialble messages
 * if is busy wait for 1/2 second
 * change owner to be of type owner
 * 
 * *****************  Version 17  *****************
 * User: Mkraus       Date: 9/05/01    Time: 9:51a
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * set show item with casting
 * relate to xpcl in chstat
 * added code pconf
 * 
 * *****************  Version 16  *****************
 * User: Mkraus       Date: 9/04/01    Time: 5:40p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * book item splited between general catalog handle and owner
 * add functions for conflict
 * 
 * *****************  Version 15  *****************
 * User: Mkraus       Date: 9/04/01    Time: 10:00a
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * fixed bugs for full env
 * 
 * *****************  Version 14  *****************
 * User: Mkraus       Date: 9/03/01    Time: 5:42p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * for task
 * 
 * *****************  Version 13  *****************
 * User: Mkraus       Date: 9/02/01    Time: 7:23p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * fixed infinite loop when record stopps
 * 
 * *****************  Version 12  *****************
 * User: Mkraus       Date: 9/02/01    Time: 4:48p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * evinfo use notify functions
 * relate to sky condition
 * fix few bugs
 * 
 * *****************  Version 11  *****************
 * User: Mkraus       Date: 9/02/01    Time: 10:36a
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * code added for a-synch info receiving
 * 
 * *****************  Version 10  *****************
 * User: Mkraus       Date: 8/29/01    Time: 7:23p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * prepare work without task
 * 
 * *****************  Version 9  *****************
 * User: Mkraus       Date: 8/29/01    Time: 2:47p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * fixed bugs in booking process
 * 
 * *****************  Version 7  *****************
 * User: Mkraus       Date: 8/27/01    Time: 2:53p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * private functions in lower case
 * handle service info
 * 
 * *****************  Version 6  *****************
 * User: Mkraus       Date: 8/26/01    Time: 3:27p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * more code to handle handles
 * 
 * *****************  Version 5  *****************
 * User: Mkraus       Date: 8/26/01    Time: 1:58p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * SEQ is a seperate task
 * preperation for work with testapp
 * 
 * *****************  Version 4  *****************
 * User: Mkraus       Date: 8/26/01    Time: 9:33a
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * made internal functions static
 * fixed bug in SEQ_Notify use handle_stat in find by id
 * 
 * *****************  Version 3  *****************
 * User: Mkraus       Date: 8/23/01    Time: 7:23p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * added files to complete enviroment
 * check when record stopped if failed
 * 
 * *****************  Version 2  *****************
 * User: Mkraus       Date: 8/22/01    Time: 7:28p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * code does minimum booking
 * 
 * *****************  Version 1  *****************
 * User: Mkraus       Date: 8/22/01    Time: 6:45p
 * Created in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 */


/*=========================================
Control manager -the Main modul of P-Engine
A dispatcher which activates all services
==========================================*/
#include "xdebug_ng.h"
#include "series_link_version.h"
#include "xporting.h"
#include "xvod_p.h"
#include "chstat.h"
#include "bgtask.h"

XDEBUG_DEFINE_VAR(SERS)
XDEBUG_DEFINE_FILE(__FILE__, SERS)

/* version string for WHAT.COM */
#ifdef XTVSER_CONFIG_SERIES_ON
    #ifdef TIMEOUT_8_MINUTES_PLUS_LED
        static const char *SERS_VersionString = XTVSER_VERSION_STRING("SL ENGINE", SERIES_LINK_VERSION "_8min_led"); 
    #else
        static const char *SERS_VersionString = XTVSER_VERSION_STRING("SL ENGINE", SERIES_LINK_VERSION); 
    #endif
#else
	static const char *SERS_VersionString = XTVSER_VERSION_STRING("SL ENGINE", "Disabled");
#endif /* XTVSER_CONFIG_SERIES_ON */


typedef struct _SEQ{
	XCLIENT_ID		client_ID;				/*psc client ID*/
	XCATHANDLE		cat_handle;				/*catalog main handle*/
	XSTATUS			fatal_error;			/*if fatal error occured*/
} SEQ;
static SEQ seq_this;

/* Series delete messages */
#define DELETE_MSG_PROGRAM_ID		info.l[0]
#define DELETE_MSG_STATUS			info.l[1]



/*------------------------------------
get this object
-----------------------------------*/
PKGFUNC SEQ * SEQ_getThis (void);
PKGFUNC XSTATUS SEQ_InitTask (SEQ *this _in_out_ );
PKGFUNC XULONG	SEQ_GetTaskHandle (void);
PKGFUNC XSTATUS SEQ_getFatalError (void);
/*-------------------------------
is seq message
--------------------------------*/
PRVFUNC XBOOL SEQ_IsMsg (XMSG *msg);
/*-------------------------------
get messages
---------------------------------*/
PKGFUNC XSTATUS SEQ_receiveMsg (XMSG *msg);
/*-------------------------------
task get notification function
---------------------------------*/
void SEQ_receiveNotify (void *data);
/*----------------------------------
pvr callback which translate callback params to message
---------------------------------------------------*/
PRVFUNC XSTATUS SEQ_PvrNotify (XCLIENT_ID clientID, XCLIENT_notifyParams *params);
/*------------------------------------
get pvr msg program id
-----------------------------------*/
PRVFUNC XSTATUS SEQ_GetPvrMsgProgramId (XMSG *msg _in_,
									 XPROGRAM_ID *prog_id _out_);

/*------------------------------------
handle pvr message
-----------------------------------*/
PRVFUNC XSTATUS SEQ_handlePvrMsg (XMSG *msg _in_,
							  CDBHANDLE *cdb_handle _in_ ,
							  XCATHANDLE cat_handle _in_,
							  XPROGHANDLE prog_handle _in_);

/*-----------------------------------
handle pvr to app notifications
------------------------------------*/
PRVFUNC XSTATUS SEQ_pvrMsg (XMSG *msg _in_);


/*-----------------------------------
init SEQ
------------------------------------*/
XSTATUS SEQ_Init (void){
	XDEBUG_DEFINE_FUNC(SEQ_Init)
	XSTATUS stat;
	
	stat = XDEBUG_REGISTER(SERS, XTRUE, NORMAL_DEBUG, SERS_VersionString, XDEBUG_UNIT_TEST_NONE);
	if (stat != XSTATUS_OK)
	{
		XDEBUG_WARNING_1(0u, "SEQ_Init: XDEBUG_REGISTER failed (status = %d)", stat);
		stat = XSTATUS_OK;
	}

	XDEBUG_APIENTER_0(0u, "(void)");

	seq_this.fatal_error=XSTATUS_OK;
	seq_this.cat_handle=0;


	if (stat==XSTATUS_OK){
		stat=SERCRIDRES_Init ();
	}
	XDEBUG_LOW_REPORT_1(0u, "INIT  1 0x%X\n",stat);

	if (stat==XSTATUS_OK){
		stat=SERIES_Init ();
	}
	if ((stat !=XSTATUS_OK) &&(stat !=E_SER_NOT_READY_YET)){
		seq_this.fatal_error=stat;
	}

	XDEBUG_LOW_REPORT_1(0u, "INIT 2 0x%X\n",seq_this.fatal_error);
	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);
	return stat;
}

/*-----------------------------------
init SEQ task
------------------------------------*/
PUBFUNC XSTATUS SEQ_Start (void){

     XDEBUG_DEFINE_FUNC(SEQ_Start)
	
	SEQ *this;
	XSTATUS stat=XSTATUS_OK;

#ifdef BIG_PSC_TEST
	XULONG i=0;
	int len=300;
	MW_EVENT_REF mw_ev;
	XTIME time;
	XTIME time2;
	XULONG ser_id=0;
	XBOOKING_STRATEGY strategy;
	
	XCATHANDLE cat_handle;
	XPROGHANDLE prog_handle;
	CDBHANDLE *cdb_handle;

	memset (&mw_ev,0,sizeof (MW_EVENT_REF));

#endif

	stat=SEQ_getFatalError ();
	this=SEQ_getThis ();

    XDEBUG_HIGH_REPORT_1(0u, "XVOD@NDS:RUN 1 0x%x\n",stat);
	if (stat==XSTATUS_OK)
	{
		stat=XCLIENT_Add((XUCHAR *)XVOD_PSC_CLIENT_NAME, &(this->client_ID));
	}
    XDEBUG_HIGH_REPORT_1(0u, "XVOD@NDS:RUN 2 0x%x\n",stat);
	if (stat==XSTATUS_OK)
	{
		stat=XCLIENT_Open(this->client_ID, E_XCLIENT_NOTIFY_TYPE_FUNCTION, SEQ_PvrNotify);
	}
    XDEBUG_HIGH_REPORT_1(0u, "XVOD@NDS:RUN 3 0x%x\n",stat);
	if (stat==XSTATUS_OK){
		stat=XCATALOG_Open (&(this->cat_handle),(XUCHAR *)"SEQ");
	}
    XDEBUG_HIGH_REPORT_1(0u, "XVOD@NDS:RUN 4 0x%x\n",stat);

	if (stat==XSTATUS_OK){
		stat=XCATALOG_FilterSortType (this->cat_handle,E_XFILTER_SCHEDULE_EVENTS,E_XSORT_TIME);
	}
    XDEBUG_HIGH_REPORT_1(0u, "XVOD@NDS:RUN 5 0x%x\n",stat);
	if (stat==XSTATUS_OK){
		stat=XCATALOG_SetClient (this->cat_handle,this->client_ID);
	}
    XDEBUG_HIGH_REPORT_1(0u, "XVOD@NDS:RUN 6 0x%x\n",stat);
	/* need to think - do I need to wait to my bookings only, or to all?
	for the mean while listen only to client bookings,
	but for these bookings, to all messages*/
	if (stat==XSTATUS_OK)
	{

		stat = XCLIENT_SetPropNumber(this->client_ID, E_XCLIENT_PROP_EVENT_MASK_PRIVATE_ITEMS, 
			F_XCLIENT_MSG_GROUP_ALL);
	}
    XDEBUG_HIGH_REPORT_1(0u, "XVOD@NDS:RUN 7 0x%x\n",stat);
	/*!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
	mika bug 11/06/02 
	should be using client priorities
	according to type
	!!!!!!!!!!!!!!!!!!!!!!!!!!!!!*/
    if (stat == XSTATUS_OK)
	{
        stat = XCLIENT_SetPropNumber(this->client_ID,
			E_XCLIENT_PROP_MIN_PRIORITY, E_XPRIORITY_LOW);
	}
    if (stat == XSTATUS_OK)
	{
        stat = XCLIENT_SetPropNumber(this->client_ID,
			E_XCLIENT_PROP_MAX_PRIORITY, E_XPRIORITY_HIGH); 
	}
    if (stat == XSTATUS_OK)
	{
        stat = XCLIENT_SetPropNumber(this->client_ID,
			E_XCLIENT_PROP_BOOKING_PRIORITY, E_XPRIORITY_MID); 
	}
    XDEBUG_HIGH_REPORT_1(0u, "XVOD@NDS:RUN 8 0x%x\n",stat);
	
	if (stat==XSTATUS_OK){
		stat=SERCRIDRES_Run ();
	}
    XDEBUG_HIGH_REPORT_1(0u, "XVOD@NDS:RUN 9 0x%x\n",stat);
	
	
    XDEBUG_HIGH_REPORT_1(0u, "XVOD@NDS:RUN 10 0x%x\n",stat);
	
	
	if (stat !=XSTATUS_OK){
		seq_this.fatal_error=stat;
	}
    XDEBUG_HIGH_REPORT_1(0u, "XVOD@NDS:RUN 11 0x%x\n",stat);
	
    XDEBUG_HIGH_REPORT_1(0u, "XVOD@NDS:RUN 12 0x%x\n",stat);
/*!!!!!un clear where this should be called
	-maybe before but need psc and crid db to be open*/
	if (stat==XSTATUS_OK){
		stat=SERIES_Run (this->client_ID,this->cat_handle);
	}

    XDEBUG_LOW_REPORT_1(0u, "0x%x\n",stat);
	/*--------------------------*/
#ifdef BIG_PSC_TEST

    XDEBUG_HIGH_REPORT_1(0u, "XVOD@NDS:RUN 14 CHECKING many crids !!!! 0x%x\n",stat);

			TDATE_GetCurrent (&time);

	stat=SERCRIDRES_GetDBClient (&cdb_handle);

    XDEBUG_HIGH_REPORT_1(0u, "XVOD@NDS:RUN 15 CHECKING many programs !!!! 0x%x\n",stat);

	TDATE_GetCurrent (&time);

    SERIES_TimeStamp ("SEQ_INPUT",XTRUE);

	for (i=1;i<len;i++){

		mw_ev.event_id=(XUSHORT) i;
		mw_ev.service_ref.channel_key=88 ;/*2510;*/
		mw_ev.service_ref.svl_id= ASTRA_SVL_ID;
		time2=TDATE_Add (time,i*MILI_PER_MIN);
		
		SEQ_GetCatalogHandle (&cat_handle);
		strategy=0;
		STRATEGY_SET_XTV (strategy);

		ser_id=i+500;

		XCATALOG_GetItem (cat_handle,&prog_handle,i);
		XCATALOG_FreeProgramHandle (cat_handle,prog_handle);
		XCATALOG_FreeProgramHandle (cat_handle,prog_handle);
	
		
		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()/5);

		//SERIES_Add (ser_id,15);
		//SERIES_SetBit (cdb_handle,E_SER_BIT_ACTIVE,XTRUE,XTRUE);
		SERIES_Delete (ser_id,i);
		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()/5);
		
	}
	SERIES_TimeStamp ("SEQ_INPUT",XFALSE);
#endif
	return stat;
}

/*-----------------------------------
Term SEQ
------------------------------------*/
/* [YS@NDS, 11/08/05] ShutDown Mechanism fix */
XSTATUS SEQ_Term (void){
	XDEBUG_DEFINE_FUNC(SEQ_Term)
	SEQ *this;
	XSTATUS stat=XSTATUS_OK;

	XDEBUG_APIENTER_0(0u, "(void)");

	this = SEQ_getThis ();
	stat=SEQ_getFatalError ();
        
        /* We do not check the return status in the following calles as we shall 
         * perform each one whatsoever 
         */	

	/* Set the Series Engine to NOT_AVAILABLE, as from now on we stop processing messages */
	this->fatal_error = XSTATUS_NOT_AVAILABLE;

	XDEBUG_LOW_REPORT_1(0u, "0x%x\n",stat);
	stat = SERIES_Term();
	
	stat = SERCRIDRES_Term();
	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);
	return stat;
}
/*-----------------------------------
get SEQ object
------------------------------------*/
PKGFUNC SEQ * SEQ_getThis (void){
	//XDEBUG_DEFINE_FUNC_INFO_N("SEQ_getThis");

	return (&seq_this);
}
/*-------------------------------
Get Task Handle
---------------------------------*/
XSTATUS SEQ_GetCatalogHandle (XCATHANDLE *cat_handle)
{
	XDEBUG_DEFINE_FUNC(SEQ_GetCatalogHandle)
	SEQ *this; 
	XSTATUS stat=XSTATUS_OK;

	XDEBUG_APIENTER_0(0u, "(void)");

	this=SEQ_getThis ();
	stat=SEQ_getFatalError ();
	if (stat==XSTATUS_OK){
		*cat_handle=this->cat_handle;
	}
	XDEBUG_APIEXIT_2(0u, "(XSTATUS:%d) _out_:(XCATHANDLE*:%d)", stat, *cat_handle);
	return stat;
}
/*-------------------------------------
get crid resolver object
----------------------------------------*/
PKGFUNC XSTATUS SEQ_getFatalError (void){
	XDEBUG_DEFINE_FUNC(SEQ_GetFatalError)

	if (seq_this.fatal_error !=XSTATUS_OK){
		XDEBUG_ERROR_1(0u, "0x%x\n",seq_this.fatal_error);
	}
	return (seq_this.fatal_error);
}
/*-------------------------------------------------
receive notification
-------------------------------------------------*/
XSTATUS SEQ_receiveMsg (XMSG *msg){
	XDEBUG_DEFINE_FUNC(SEQ_receiveMsg)

	XSTATUS stat=XSTATUS_OK;

	/* [YS@NDS, 11/08/05] ShutDown Mechanism fix */
	stat=SEQ_getFatalError();

	/*parse messages*/
	if (stat==XSTATUS_OK){
		if (SERCRIDRES_IsMsg (msg)==XTRUE){
			stat=SERCRIDRES_ReceiveMsg (msg);
		}
		/*pvr messages*/
		else if (SEQ_IsMsg (msg)==XTRUE){
			if (stat==XSTATUS_OK)
                stat=SEQ_pvrMsg (msg);
		}
	}
	
	if (stat == XSTATUS_NOT_AVAILABLE)
	{
		XDEBUG_LOW_REPORT_0(0u, "The series Engine module is not available");
	}
	return stat;

}
/*---------------------------------
is seq msg
--------------------------------*/
PRVFUNC XBOOL SEQ_IsMsg (XMSG *msg){
	XDEBUG_DEFINE_FUNC(SEQ_IsMsg)

	XBOOL is_msg=XFALSE;

    if ((msg->XCLASS == BGTASK_MSG_CLASS_SERIES)&&
			(msg->XTYPE>E_XNOTIFY_TYPE_EXTERNAL_FIRST)&&
			(msg->XTYPE<E_XNOTIFY_TYPE_EXTERNAL_LAST)){
		is_msg=XTRUE;

		XDEBUG_HIGH_REPORT_1(0u, "[%15s]\n",XVOD_GetDebugStr(msg->type));
	}
	return is_msg;
}
/*--------------------------------
get pvr notifications, and convert them to 
messages, to be sent to task
note:maybe need to convert this upon exact reason
-----------------------------------*/
PRVFUNC XSTATUS SEQ_PvrNotify (XCLIENT_ID client_id, 
							   XCLIENT_notifyParams *params)
{
	XDEBUG_DEFINE_FUNC(SEQ_PvrNotify)


	XBOOL is_used=XTRUE;			/*is used-is message used*/
	XMSG msg;						/*msg to be sent to taks*/
	XSTATUS stat=XSTATUS_OK;				/*status of function*/

    msg.XCLASS = BGTASK_MSG_CLASS_SERIES;
	msg.XTYPE= (XUSHORT) params->reason;
	/*msg.info.l[1]=(XLONG) params->result;
	union NOTIFY_RESULT
    {
        XUSHORT unsigned_short_val[2];
        XLONG  signed_val;
        XULONG unsigned_val;
    } result;
	*/

	stat=SEQ_getFatalError ();

	if (stat==XSTATUS_OK){
		switch (params->reason){
		case E_XCATALOG_NOTIFY_PROGRAM_RECORD_START:
			msg.PVR_MSG_PROGRAM_ID=params->identifier;
			is_used=XTRUE;
		break;
		case E_XCATALOG_NOTIFY_PROGRAM_RECORD_STOP:
			msg.PVR_MSG_PROGRAM_ID=params->identifier;
			is_used=XTRUE;
		break;
		case E_XCATALOG_NOTIFY_PROGRAM_RECORD_FAIL:
			msg.PVR_MSG_PROGRAM_ID=params->identifier;
			is_used=XTRUE;
		break;
		case E_XCATALOG_NOTIFY_PROGRAM_DELETED:
			msg.DELETE_MSG_PROGRAM_ID=params->identifier;
			msg.DELETE_MSG_STATUS=params->result.unsigned_val;
			if (params->result.unsigned_val==XFALSE){
				stat=SERIES_HandleDeleted (params);
			}
			is_used=XFALSE;
		break;
		default:
			is_used=XFALSE;
			break;
	}
	}
	if ((stat==XSTATUS_OK)&&(is_used==XTRUE)){
		XDEBUG_LOW_REPORT_2(0u, "%d,%d\n",
								params->identifier,
								params->result.unsigned_val);
        BGTASK_SendMessage (&msg);
	}
	return stat;
}
/*---------------------------------------
Handle PVR (PSC) notifications
----------------------------------------*/
PRVFUNC XSTATUS SEQ_pvrMsg (XMSG *msg){

	XDEBUG_DEFINE_FUNC(SEQ_pvrMsg)

	CDBHANDLE *cdb_handle;
	XCATHANDLE cat_handle;
	XPROGHANDLE prog_handle;
	XPROGRAM_ID prog_id=XPROGRAM_ID_ILLEGAL;
	XSTATUS stat=XSTATUS_OK;
	XSTATUS handle_stat=X_ERROR;
	XSTATUS cat_lock_stat=X_ERROR;
	XSTATUS crid_lock_stat=X_ERROR;

   
	if (stat==XSTATUS_OK){
        stat=SEQ_GetPvrMsgProgramId (msg,&prog_id);
	}
	if (stat==XSTATUS_OK){
		stat=SEQ_GetCatalogHandle (&cat_handle);
	}
	if (stat==XSTATUS_OK){
		if (stat==XSTATUS_OK){
			stat=SERCRIDRES_GetDBClient (&cdb_handle);
		}
		XDEBUG_LOW_REPORT_3(0u, "type:%d,id:%d,0x%x\n",msg->type,prog_id,stat);
		/*lock crid db*/
		if (stat==XSTATUS_OK)
			crid_lock_stat=CRIDDB_WriteLock (cdb_handle);
		if ((crid_lock_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
			stat=crid_lock_stat;
				
		XDEBUG_LOW_REPORT_1(0u, "lock:criddb-locked 0x%x\n",stat);

		if (stat==XSTATUS_OK)
			cat_lock_stat=XCATALOG_Lock (cat_handle);
		if ((cat_lock_stat !=XSTATUS_OK)&&(stat==XSTATUS_OK))
			stat=cat_lock_stat;

		XDEBUG_LOW_REPORT_1(0u, "lock:catalog-locked 0x%x\n",stat);

		if (stat==XSTATUS_OK)
			handle_stat=XCATALOG_FindById (cat_handle,&prog_handle,prog_id);
		if ((handle_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
			stat=handle_stat;
		if (stat==XSTATUS_OK)
            stat=SEQ_handlePvrMsg (msg,cdb_handle,cat_handle,prog_handle);
		if (handle_stat==XSTATUS_OK)
			handle_stat=XCATALOG_FreeProgramHandle (cat_handle,prog_handle);
		if ((handle_stat !=XSTATUS_OK)&&(stat==XSTATUS_OK))
			stat=handle_stat;



		if (cat_lock_stat==XSTATUS_OK)
			cat_lock_stat=XCATALOG_Unlock (cat_handle);
		if ((cat_lock_stat !=XSTATUS_OK)&&(stat==XSTATUS_OK))
			stat=cat_lock_stat;

		XDEBUG_LOW_REPORT_1(0u, "lock:catalog-unlocked 0x%x\n",stat);

		
		/*lock crid db*/
		if (crid_lock_stat==XSTATUS_OK)
			crid_lock_stat=CRIDDB_WriteUnlock (cdb_handle);
		if ((crid_lock_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
			stat=crid_lock_stat;
		
		
		XDEBUG_LOW_REPORT_1(0u, "lock:criddb-unlocked",stat);

		/*program wasn't found- not real error, 
		as it may relate to non personalization programs*/ 
		if (stat== XCATALOG_WARN_DIDNT_FIND_BY_ID){
			XDEBUG_HIGH_REPORT_1(0u, "prog %d wasn't found\n",prog_id);
			stat=XSTATUS_OK;
		}
	}
	return stat;
}
/*--------------------------------
get id of program  from notification
--------------------------------*/
PRVFUNC XSTATUS SEQ_GetPvrMsgProgramId (XMSG *msg,
									 XPROGRAM_ID *prog_id){
	//XDEBUG_DEFINE_FUNC_INFO_N("SEQ_GetPvrMsgProgramId");

	XSTATUS stat=XSTATUS_OK;
	
	*prog_id=0;
	switch (msg->XTYPE){
		
		case E_XCATALOG_NOTIFY_PROGRAM_RECORD_START:
				*prog_id=msg->PVR_MSG_PROGRAM_ID;
			break;
		case E_XCATALOG_NOTIFY_PROGRAM_RECORD_STOP:
				*prog_id=msg->PVR_MSG_PROGRAM_ID;
			break;
		case E_XCATALOG_NOTIFY_PROGRAM_RECORD_FAIL :
				*prog_id=msg->PVR_MSG_PROGRAM_ID;
			break;
		case E_XCATALOG_NOTIFY_PROGRAM_DELETED:
			*prog_id=msg->DELETE_MSG_PROGRAM_ID;
		break;
		case E_XCATALOG_NOTIFY_PROGRAM_ADDED:
			*prog_id=msg->DELETE_MSG_PROGRAM_ID;
		break;
		case E_XCATALOG_NOTIFY_PROGRAM_UPDATED:
			*prog_id=msg->DELETE_MSG_PROGRAM_ID;
		break;
		default:
			break;
	}
	return stat;
}
/*------------------------
handle notification
-------------------------*/
PRVFUNC XSTATUS SEQ_handlePvrMsg (XMSG *msg _in_ ,
							  CDBHANDLE *cdb_handle _in_ ,/*crid db handle*/
							  XCATHANDLE cat_handle _in_ ,
							  XPROGHANDLE prog_handle _in_ ){

	//XDEBUG_DEFINE_FUNC_INFO_N ("SEQ_handlePvrMsg");

	XCATALOG_PROP prop_type;		/*property type*/
	XBOOL is_del=XFALSE;		/*was program deleted*/
	XSTATUS stat=XSTATUS_OK;			/*FUNCTION STATUS*/
	switch (msg->XTYPE){
		case E_XCATALOG_NOTIFY_PROGRAM_RECORD_START:
			stat=CHSTAT_HandleStartRecord (cdb_handle,cat_handle,prog_handle,&is_del);
			break;
		case E_XCATALOG_NOTIFY_PROGRAM_RECORD_STOP:
				stat=CHSTAT_HandleStopRecord (cdb_handle,cat_handle,prog_handle,&is_del);
			break;
		case E_XCATALOG_NOTIFY_PROGRAM_RECORD_FAIL:
				stat=CHSTAT_HandleFailed (cdb_handle,cat_handle,prog_handle,&is_del);
			break;
		case E_XCATALOG_NOTIFY_PROGRAM_DELETED:
			break;
		case E_XCATALOG_NOTIFY_PROGRAM_ADDED:
			break;
		case E_XCATALOG_NOTIFY_PROGRAM_UPDATED:
			prop_type=(XCATALOG_PROP) msg->DELETE_MSG_STATUS;
			stat=CHSTAT_HandleProp (cdb_handle,cat_handle,prog_handle,prop_type,&is_del);
			break;
		default:
			break;
	}
	return stat;
}
/*===========================================================================*/
/*								EOF:seq									 */
/*===========================================================================*/
