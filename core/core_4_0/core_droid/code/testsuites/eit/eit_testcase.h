/****************************Copyright (c) 2010  : NDS********************
*
* P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*************************************************************************
*
*  Project Name        : Core-DROID
*  Task/Module Name    : EIT testcases
*  File Name           : eit_testcase.h
*  Author              : Manjunath B
*  Originated          : 11/10/2011
*
*  Description         : function prototype and macros defined
*
*
**************************************************************************/
#ifndef _EIT_TESTCASE_H_
#define _EIT_TESTCASE_H_


/* Testcase-ID range for EIT-Acquisition Testcases from 21601-21700 */
#define EIT_TESTCASE_001      (EIT_TESTCASE_ID_BASE + 1)   /* Testcase-ID 21601 */
#define EIT_TESTCASE_002      (EIT_TESTCASE_ID_BASE + 2)   /* Testcase-ID 21602 */
#define EIT_TESTCASE_003      (EIT_TESTCASE_ID_BASE + 3)   /* Testcase-ID 21603 */
#define EIT_TESTCASE_004      (EIT_TESTCASE_ID_BASE + 4)   /* Testcase-ID 21604 */
#define EIT_TESTCASE_005      (EIT_TESTCASE_ID_BASE + 5)   /* Testcase-ID 21605 */
#define EIT_TESTCASE_006      (EIT_TESTCASE_ID_BASE + 6)   /* Testcase-ID 21606 */
#define EIT_TESTCASE_007      (EIT_TESTCASE_ID_BASE + 7)   /* Testcase-ID 21607 */
#define EIT_TESTCASE_008      (EIT_TESTCASE_ID_BASE + 8)   /* Testcase-ID 21608 */
#define EIT_TESTCASE_009      (EIT_TESTCASE_ID_BASE + 9)   /* Testcase-ID 21609 */
#define EIT_TESTCASE_010      (EIT_TESTCASE_ID_BASE + 10)  /* Testcase-ID 21610 */
#define EIT_TESTCASE_011      (EIT_TESTCASE_ID_BASE + 11)  /* Testcase-ID 21611 */
#define EIT_TESTCASE_012      (EIT_TESTCASE_ID_BASE + 12)  /* Testcase-ID 21612 */
#define EIT_TESTCASE_013      (EIT_TESTCASE_ID_BASE + 13)  /* Testcase-ID 21613 */
#define EIT_TESTCASE_014      (EIT_TESTCASE_ID_BASE + 14)  /* Testcase-ID 21614 */
#define EIT_TESTCASE_015      (EIT_TESTCASE_ID_BASE + 15)  /* Testcase-ID 21615 */
#define EIT_TESTCASE_016      (EIT_TESTCASE_ID_BASE + 16)  /* Testcase-ID 21616 */
#define EIT_TESTCASE_017      (EIT_TESTCASE_ID_BASE + 17)  /* Testcase-ID 21617 */
#define EIT_TESTCASE_018      (EIT_TESTCASE_ID_BASE + 18)  /* Testcase-ID 21618 */
#define EIT_TESTCASE_019      (EIT_TESTCASE_ID_BASE + 19)  /* Testcase-ID 21619 */
#define EIT_TESTCASE_020      (EIT_TESTCASE_ID_BASE + 20)  /* Testcase-ID 21620 */
#define EIT_TESTCASE_021      (EIT_TESTCASE_ID_BASE + 21)  /* Testcase-ID 21621 */
#define EIT_TESTCASE_022      (EIT_TESTCASE_ID_BASE + 22)  /* Testcase-ID 21622 */
#define EIT_TESTCASE_023      (EIT_TESTCASE_ID_BASE + 23)  /* Testcase-ID 21623 */
#define EIT_TESTCASE_024      (EIT_TESTCASE_ID_BASE + 24)  /* Testcase-ID 21624 */
#define EIT_TESTCASE_025      (EIT_TESTCASE_ID_BASE + 25)  /* Testcase-ID 21625 */
#define EIT_TESTCASE_026      (EIT_TESTCASE_ID_BASE + 26)  /* Testcase-ID 21626 */
#define EIT_TESTCASE_027      (EIT_TESTCASE_ID_BASE + 27)  /* Testcase-ID 21627 */
#define EIT_TESTCASE_028      (EIT_TESTCASE_ID_BASE + 28)  /* Testcase-ID 21628 */
#define EIT_TESTCASE_029      (EIT_TESTCASE_ID_BASE + 29)  /* Testcase-ID 21629 */
#define EIT_TESTCASE_030      (EIT_TESTCASE_ID_BASE + 30)  /* Testcase-ID 21630 */
#define EIT_TESTCASE_031      (EIT_TESTCASE_ID_BASE + 31)  /* Testcase-ID 21631 */
#define EIT_TESTCASE_032      (EIT_TESTCASE_ID_BASE + 32)  /* Testcase-ID 21632 */
#define EIT_TESTCASE_033      (EIT_TESTCASE_ID_BASE + 33)  /* Testcase-ID 21633 */
#define EIT_TESTCASE_034      (EIT_TESTCASE_ID_BASE + 34)  /* Testcase-ID 21634 */
#define EIT_TESTCASE_035      (EIT_TESTCASE_ID_BASE + 35)  /* Testcase-ID 21635 */
#define EIT_TESTCASE_036      (EIT_TESTCASE_ID_BASE + 36)  /* Testcase-ID 21636 */
#define EIT_TESTCASE_037      (EIT_TESTCASE_ID_BASE + 37)  /* Testcase-ID 21637 */
#define EIT_TESTCASE_038      (EIT_TESTCASE_ID_BASE + 38)  /* Testcase-ID 21638 */
#define EIT_TESTCASE_039      (EIT_TESTCASE_ID_BASE + 39)  /* Testcase-ID 21639 */
#define EIT_TESTCASE_040      (EIT_TESTCASE_ID_BASE + 40)  /* Testcase-ID 21640 */
#define EIT_TESTCASE_041      (EIT_TESTCASE_ID_BASE + 41)  /* Testcase-ID 21641 */
#define EIT_TESTCASE_100      (EIT_TESTCASE_ID_BASE + 100) /* Testcase-ID 21700 */

/* Testcase-ID range for EITSC GridWindow Testcases from 21701-21800 */
#define EIT_TESTCASE_101      (EIT_TESTCASE_ID_BASE + 101) /* Testcase-ID 21701 */
#define EIT_TESTCASE_102      (EIT_TESTCASE_ID_BASE + 102) /* Testcase-ID 21702 */
#define EIT_TESTCASE_103      (EIT_TESTCASE_ID_BASE + 103) /* Testcase-ID 21703 */
#define EIT_TESTCASE_104      (EIT_TESTCASE_ID_BASE + 104) /* Testcase-ID 21704 */
#define EIT_TESTCASE_105      (EIT_TESTCASE_ID_BASE + 105) /* Testcase-ID 21705 */
#define EIT_TESTCASE_106      (EIT_TESTCASE_ID_BASE + 106) /* Testcase-ID 21706 */
#define EIT_TESTCASE_107      (EIT_TESTCASE_ID_BASE + 107) /* Testcase-ID 21707 */
#define EIT_TESTCASE_108      (EIT_TESTCASE_ID_BASE + 108) /* Testcase-ID 21708 */
#define EIT_TESTCASE_109      (EIT_TESTCASE_ID_BASE + 109) /* Testcase-ID 21709 */
#define EIT_TESTCASE_110      (EIT_TESTCASE_ID_BASE + 110) /* Testcase-ID 21710 */
#define EIT_TESTCASE_111      (EIT_TESTCASE_ID_BASE + 111) /* Testcase-ID 21711 */
#define EIT_TESTCASE_112      (EIT_TESTCASE_ID_BASE + 112) /* Testcase-ID 21712 */
#define EIT_TESTCASE_113      (EIT_TESTCASE_ID_BASE + 113) /* Testcase-ID 21713 */
#define EIT_TESTCASE_114      (EIT_TESTCASE_ID_BASE + 114) /* Testcase-ID 21714 */
#define EIT_TESTCASE_115      (EIT_TESTCASE_ID_BASE + 115) /* Testcase-ID 21715 */
#define EIT_TESTCASE_116      (EIT_TESTCASE_ID_BASE + 116) /* Testcase-ID 21716 */
#define EIT_TESTCASE_117      (EIT_TESTCASE_ID_BASE + 117) /* Testcase-ID 21717 */
#define EIT_TESTCASE_118      (EIT_TESTCASE_ID_BASE + 118) /* Testcase-ID 21718 */
#define EIT_TESTCASE_119      (EIT_TESTCASE_ID_BASE + 119) /* Testcase-ID 21719 */
#define EIT_TESTCASE_120      (EIT_TESTCASE_ID_BASE + 120) /* Testcase-ID 21720 */
#define EIT_TESTCASE_121      (EIT_TESTCASE_ID_BASE + 121) /* Testcase-ID 21721 */
#define EIT_TESTCASE_122      (EIT_TESTCASE_ID_BASE + 122) /* Testcase-ID 21722 */
#define EIT_TESTCASE_123      (EIT_TESTCASE_ID_BASE + 123) /* Testcase-ID 21723 */
#define EIT_TESTCASE_124      (EIT_TESTCASE_ID_BASE + 124) /* Testcase-ID 21724 */
#define EIT_TESTCASE_125      (EIT_TESTCASE_ID_BASE + 125) /* Testcase-ID 21725 */
#define EIT_TESTCASE_126      (EIT_TESTCASE_ID_BASE + 126) /* Testcase-ID 21726 */
#define EIT_TESTCASE_127      (EIT_TESTCASE_ID_BASE + 127) /* Testcase-ID 21727 */
#define EIT_TESTCASE_128      (EIT_TESTCASE_ID_BASE + 128) /* Testcase-ID 21728 */
#define EIT_TESTCASE_129      (EIT_TESTCASE_ID_BASE + 129) /* Testcase-ID 21729 */
#define EIT_TESTCASE_130      (EIT_TESTCASE_ID_BASE + 130) /* Testcase-ID 21730 */
#define EIT_TESTCASE_131      (EIT_TESTCASE_ID_BASE + 131) /* Testcase-ID 21731 */
#define EIT_TESTCASE_132      (EIT_TESTCASE_ID_BASE + 132) /* Testcase-ID 21732 */
#define EIT_TESTCASE_133      (EIT_TESTCASE_ID_BASE + 133) /* Testcase-ID 21733 */
#define EIT_TESTCASE_134      (EIT_TESTCASE_ID_BASE + 134) /* Testcase-ID 21734 */
#define EIT_TESTCASE_135      (EIT_TESTCASE_ID_BASE + 135) /* Testcase-ID 21735 */
#define EIT_TESTCASE_136      (EIT_TESTCASE_ID_BASE + 136) /* Testcase-ID 21736 */
#define EIT_TESTCASE_137      (EIT_TESTCASE_ID_BASE + 137) /* Testcase-ID 21737 */
#define EIT_TESTCASE_138      (EIT_TESTCASE_ID_BASE + 138) /* Testcase-ID 21738 */
#define EIT_TESTCASE_139      (EIT_TESTCASE_ID_BASE + 139) /* Testcase-ID 21739 */
#define EIT_TESTCASE_140      (EIT_TESTCASE_ID_BASE + 140) /* Testcase-ID 21740 */
#define EIT_TESTCASE_141      (EIT_TESTCASE_ID_BASE + 141) /* Testcase-ID 21741 */
#define EIT_TESTCASE_142      (EIT_TESTCASE_ID_BASE + 142) /* Testcase-ID 21742 */
#define EIT_TESTCASE_143      (EIT_TESTCASE_ID_BASE + 143) /* Testcase-ID 21743 */
#define EIT_TESTCASE_144      (EIT_TESTCASE_ID_BASE + 144) /* Testcase-ID 21744 */
#define EIT_TESTCASE_145      (EIT_TESTCASE_ID_BASE + 145) /* Testcase-ID 21745 */
#define EIT_TESTCASE_146      (EIT_TESTCASE_ID_BASE + 146) /* Testcase-ID 21746 */
#define EIT_TESTCASE_147      (EIT_TESTCASE_ID_BASE + 147) /* Testcase-ID 21747 */
#define EIT_TESTCASE_148      (EIT_TESTCASE_ID_BASE + 148) /* Testcase-ID 21748 */
#define EIT_TESTCASE_149      (EIT_TESTCASE_ID_BASE + 149) /* Testcase-ID 21749 */
#define EIT_TESTCASE_150      (EIT_TESTCASE_ID_BASE + 150) /* Testcase-ID 21750 */
#define EIT_TESTCASE_151      (EIT_TESTCASE_ID_BASE + 151) /* Testcase-ID 21751 */
#define EIT_TESTCASE_152      (EIT_TESTCASE_ID_BASE + 152) /* Testcase-ID 21752 */
#define EIT_TESTCASE_153      (EIT_TESTCASE_ID_BASE + 153) /* Testcase-ID 21753 */
#define EIT_TESTCASE_154      (EIT_TESTCASE_ID_BASE + 154) /* Testcase-ID 21754 */
#define EIT_TESTCASE_155      (EIT_TESTCASE_ID_BASE + 155) /* Testcase-ID 21755 */
#define EIT_TESTCASE_156      (EIT_TESTCASE_ID_BASE + 156) /* Testcase-ID 21756 */
#define EIT_TESTCASE_157      (EIT_TESTCASE_ID_BASE + 157) /* Testcase-ID 21757 */
#define EIT_TESTCASE_158      (EIT_TESTCASE_ID_BASE + 158) /* Testcase-ID 21758 */
#define EIT_TESTCASE_159      (EIT_TESTCASE_ID_BASE + 159) /* Testcase-ID 21759 */
#define EIT_TESTCASE_160      (EIT_TESTCASE_ID_BASE + 160) /* Testcase-ID 21760 */
#define EIT_TESTCASE_161      (EIT_TESTCASE_ID_BASE + 161) /* Testcase-ID 21761 */
#define EIT_TESTCASE_162      (EIT_TESTCASE_ID_BASE + 162) /* Testcase-ID 21762 */
#define EIT_TESTCASE_163      (EIT_TESTCASE_ID_BASE + 163) /* Testcase-ID 21763 */
#define EIT_TESTCASE_164      (EIT_TESTCASE_ID_BASE + 164) /* Testcase-ID 21764 */
#define EIT_TESTCASE_165      (EIT_TESTCASE_ID_BASE + 165) /* Testcase-ID 21765 */
#define EIT_TESTCASE_166      (EIT_TESTCASE_ID_BASE + 166) /* Testcase-ID 21766 */
#define EIT_TESTCASE_167      (EIT_TESTCASE_ID_BASE + 167) /* Testcase-ID 21767 */
#define EIT_TESTCASE_168      (EIT_TESTCASE_ID_BASE + 168) /* Testcase-ID 21768 */
#define EIT_TESTCASE_169      (EIT_TESTCASE_ID_BASE + 169) /* Testcase-ID 21769 */
#define EIT_TESTCASE_170      (EIT_TESTCASE_ID_BASE + 170) /* Testcase-ID 21770 */
#define EIT_TESTCASE_171      (EIT_TESTCASE_ID_BASE + 171) /* Testcase-ID 21771 */
#define EIT_TESTCASE_172      (EIT_TESTCASE_ID_BASE + 172) /* Testcase-ID 21772 */
#define EIT_TESTCASE_173      (EIT_TESTCASE_ID_BASE + 173) /* Testcase-ID 21773 */
#define EIT_TESTCASE_174      (EIT_TESTCASE_ID_BASE + 174) /* Testcase-ID 21774 */
#define EIT_TESTCASE_175      (EIT_TESTCASE_ID_BASE + 175) /* Testcase-ID 21775 */
#define EIT_TESTCASE_200      (EIT_TESTCASE_ID_BASE + 200) /* Testcase-ID 21800 */


		/******************************************************************
        *               EIT Acquisition Testcases
        *******************************************************************/
/* Testcase to  aquire EIT(SC/PF) data for various services */
STATUS EIT_001_AcqForVariousServices(USHORT index);

/* Testcase to  aquire EIT(PF/SC) data for ThirdParty services */
STATUS EIT_008_AcqForThirdPartyService(USHORT indx);

/* Testcase to enable eit(SC/PF) data for the same service multiple times */
STATUS EIT_009_AcqForServiceAlreadyEnabled(USHORT index);

/* Testcase to enable eit(SC/PF) data for the Actual & Other TS service in
   STANDBY mode */
STATUS EIT_011_AcqInStandByMode(USHORT index);

/* Testcase to disable EIT(SC/PF) for the service where EIT(SC/PF)
   doesn't acquired */
STATUS EIT_013_AcqDisableForNonAquiredService(USHORT index);

/* Testcase to acquire EIT(SC/PF) for the service which is not there
   in the BAT */
STATUS EIT_014_AcqForInvalidServiceId(USHORT index);

/* Testcase to enable EIT(SC/PF) by passing invalid TS and Network ID */
STATUS EIT_015_AcqForInvalidTSAndNetworkId(USHORT index);

/* Testcase to enable EIT(SC/PF) by passing invalid service ref */
STATUS EIT_016_AcqAndDisableForInvalidServiceRef(USHORT index);

/* Testcase to acquite the EIT(SC/PF) for all the services present in the BAT */
STATUS EIT_017_AcqForAllServicesInBat(USHORT index);

/* Testcase to enable EIT(SC/PF) by passing invalid parameters */
STATUS EIT_035_AcqForInvalidParams(ULONG testcase_id);

/* Testcase to disable EIT by passing invalid parameters */
STATUS EIT_038_AcqDisableForInvalidParams(ULONG testcase_id);


		/******************************************************************
        *               EITSC Grid Window Testcases
        *******************************************************************/

/* Testacse to test the EITSC basic sanity scenarios */
STATUS EIT_101_GWSanityScenarios(USHORT indx);

/* Testacse to get the events for third party service */
STATUS EIT_115_GWGetEventsForThirdPartyService(void);

/* Testcase to get and compare the grid events for all
   the services present in the BAT */
STATUS EIT_116_GWGetEventsForMultipleServices(void);

/* Testcase to get and compare the grid events in STANDBY mode */
STATUS EIT_117_GWGetEventsInStandByMode(void);

/* Testcase to get the events by changing the SI language */
STATUS EIT_118_GWGetEventsByChangeSILang(void);

/* Testcase to get events after disable the EITSC data to the
   service */
STATUS EIT_119_GWGetEventsAfterDisableAndEnableEITSC(void);

/* Testcase to check events for a single service by sending
   multiple service_ref */
STATUS EIT_120_GWGetEventForSingleServiceByPassingMultipleRef(void);

/* Testcase to get events title for the required length */
STATUS EIT_121_GWGetEventsForRequiredLength(void);

/* Testcase to get & compare the present and future events */
STATUS EIT_122_GWGetAndComparePresentAndFutureEvents(void);

/* Testcase for try to get the events after 7 days */
STATUS EIT_123_GWGetFutureEvents(void);

/* Testcase for try to get past events */
STATUS EIT_124_GWGetPastEvents(ULONG testcase_id);

/* Testcase to get the event from past to current time */
STATUS EIT_126_GWGetEvAroundCurrentTimeAndDate(ULONG testcase_id);

/* Testcase for try to get the more events than requested */
STATUS EIT_128_GWGetEventsBeyondMaximumNoOfEvents(void);

/* Testcase to request the no_of_events more than the
   window-duration */
STATUS EIT_129_GWGetEventsMoreThanWindowDuration(void);

/* Testcase to request for events to the various invalid
   grid_req & gris_resp values */
STATUS EIT_130_GWNegativeScenarios(USHORT indx);

/* Testcase to get events for the invalid service_ref */
STATUS EIT_134_GWGetEventsForInvalidServiceRef(ULONG testcase_id);

/* Testcase to get the grid events by passing NULL params */
STATUS EIT_136_GWEGetEventsForNullParams(ULONG testcase_id);

/* Testcase to get the event info By event-id & event time
   AND compare the events with grid_resp */
STATUS EIT_143_GWGetEventsByEventIdAndEventTime(ULONG testcase_id);

/* Testcase to get event-info and compare with grid-resp
   during STANDBY mode */
STATUS EIT_146_GWGetEventsByEventIdAndTimeInStandByMode(ULONG testcase_id);

/* Testcase to get the event-info and compare with grid-resp
   by changing the SI Language */
STATUS EIT_149_GWGetEventsByEventIdAndTimeByChangingLang(ULONG testcase_id);

/* Testcase to get the event info after disabling the eit service */
STATUS EIT_152_GWGetEventInfoAfterDisableEitService(ULONG testcase_id);

/* Testcase to get the events for passing unlike time */
STATUS EIT_154_GWGetEventInfoForPastAndFutureTime(ULONG testcase_id);

/* Testcase to get the event-name for the required length */
STATUS EIT_156_GWGetEventInfoForRequiredLength(ULONG testcase_id);

/* Testcase to get the extended event info for invalid params */
STATUS EIT_158_GWGetExtendedEventInfoForInvalidParams(ULONG testcase_id);

/* Testcase to get the extended event info for NULL params */
STATUS EIT_161_GWGetExtendedEventInfoForNullParams(ULONG testcase_id);

/* Testcase to get the event-info by event-id by passing invalid
   params */
STATUS EIT_164_GWGetEventInfoByEventIdForInvalidParams(ULONG testcase_id);

/* Testcase to get the event info by event-id for NULL params */
STATUS EIT_167_GWGetEventInfoByEventIdForNullParams(ULONG testcase_id);

/* Testcase to get the event-info by event-time by passing
   invalid params */
STATUS EIT_170_GWGetEventInfoByTimeForInvalidParams(ULONG testcase_id);

/* Testcase to get the event-info by event-time by passing
   NULL params */
STATUS EIT_173_GWGetEventInfoByTimeForNullParams(ULONG testcase_id);


#endif /* _EIT_TESTCASE_H_ */
