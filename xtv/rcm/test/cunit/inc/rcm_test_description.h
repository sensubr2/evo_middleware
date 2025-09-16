/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

/** @mainpage RCM Testing Plan

      @author Zachi Sharvit
      @version 1.0.0
      @date 5/08/2010

    @section Document Information & Copyright

        Document Title: XTV: Device manager Test plan  @n
        Document Number:     @n
        Release date:   @n
        Owner: Zachi Sharvit  @n
        Writer: Zachi Sharvit   @n
        Classification: Confidential    @n
        Restricted to: NDS & Approved Recipients  @n
        © NDS Limited 2007. All rights reserved. @n@n

        This file and the information contained in it is confidential and the property 
	   of NDS Limited. The technologies herein may be the subject of patents 
	   pending and granted or other similar protection. This document must not be 
	   used for commercial purposes other than your own internal discussions, nor 
	   copied, disclosed, reproduced, stored in a retrieval stem, or transmitted in 
	   any form or by any means (electronic, mechanical, photocopying, recording, 
	    or otherwise), or otherwise used, whether in whole or in part except in 
	    accordance with the prior written agreement of NDS Limited. NDS Limited 
         reserves the right to request the return of this document at any time and any 
         copies thereto. NDS Limited standard terms and conditions apply unless 
         specific supply terms have been mutually agreed in writing.

  @section References
  list of documents and other reference sources containing information that may be 
  essential to understanding topics in this document. @n

  - <a HREF="TBD RCM ref </a>

  @section Introduction
    This document came to describe the RCM testing plan. @n
	The RCM testing is done using cunit. 

	Types of the tests, which will run, depend on the project defines defined in the ccflags. 
	The Device manager common tests will run in any configuration.
	The XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK or XTVSER_FEATURE_USE_INTERNAL_FLASH_MEMORY define is required to run 
	Shrek project tests as well as for DVR Lite project tests. The DVR Lite project tests require the 
	XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER flag defined as well to run. The old device manager wrapper tests 
	will run only if the XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER flag is defines in the ccflags. The part of 
	the DVR Lite project tests, which includes test of the devices white list feature, will run only if the 
	XTVSER_FEATURE_DEVICES_WHITE_LIST flag is defined in the ccflags.

	All of the test suites can include error conditions tests, which can be enabled or disabled by a flag bCheckErrors
	supplied to the function, which add the particular suite. This settings requires disabling XDEBUG aborts by using
	XDEBUG_CONFIG_DISABLE_ABORT define. Otherwise the error conditions can cause assertions.
	All the tests require standalone run of XDEBUG and logs output to the serial port.
	
	The test are built to compile and link in the NWNP enviroment with GMS_IN_COMPONENT_MODE flag defined. To compile 
	the tests the following build command should be run from cygwin:

	<i>./scripts/cunit.sh debug nwnp deviceman orchid DT=_d2s_only</i>

	The resulting executable file (xdevman_process.exe) will be created in the build_artifacts folder under build_root.
	The actual path is: build_root_comp\build_artifacts\orchid\debug\nwnp\processes\xdevman. 
	
	Before start tests run the CUNIT XSL-files should be copied to the same directory. To run the test, execute 
/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

/** @mainpage RCM Testing Plan

      @author Dafna Kidron
      @version 1.0.0
      @date 22/6/2010

    @section Document Information & Copyright

        Document Title: XTV: RCM Test plan  @n
        Document Number:     @n
        Release date:   @n
        Owner: Dafna Kidron  @n
        Writer: Dafna Kidron   @n
        Classification: Confidential    @n
        Restricted to: NDS & Approved Recipients  @n
        © NDS Limited 2007. All rights reserved. @n@n

        This file and the information contained in it is confidential and the property 
	   of NDS Limited. The technologies herein may be the subject of patents 
	   pending and granted or other similar protection. This document must not be 
	   used for commercial purposes other than your own internal discussions, nor 
	   copied, disclosed, reproduced, stored in a retrieval stem, or transmitted in 
	   any form or by any means (electronic, mechanical, photocopying, recording, 
	    or otherwise), or otherwise used, whether in whole or in part except in 
	    accordance with the prior written agreement of NDS Limited. NDS Limited 
         reserves the right to request the return of this document at any time and any 
         copies thereto. NDS Limited standard terms and conditions apply unless 
         specific supply terms have been mutually agreed in writing.

  @section References
  list of documents and other reference sources containing information that may be 
  essential to understanding topics in this document. @n

  - <a HREF="http://doogle:90/Download.aspx?ObjectID=!V3!ILDMPRODUCTION1!C!D$190350!D">  Resource and Conflict Manager and Resource Management Framework </a>

  @section Introduction
    This document describes the RCM testing plan. @n
	The RCM testing environment is based on cunit infrastructure. 

	@n 
*/


#ifndef RCM_TEST_DESCRIPTION_H
#define RCM_TEST_DESCRIPTION_H

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \2SR_TESTS
\*****************************************************************************/
/**
  @defgroup 2SR_TESTS [1] Two Simultamious Recording tests.
   @brief Tests with 2sr with/out live.
 */

/** @addtogroup 2SR_TESTS */
/* @{ */
#define RCM_2SR_TEST_0	"[1.0] 2sr no live no conflict"					/*!< @brief [1.0] 2sr no live no conflict */
#define RCM_2SR_TEST_1	"[1.1] 2sr plus live no conflict"					/*!< @brief [1.0] 2sr plus live no conflict */
/** @addtogroup TODO_TEST */	/* @{ */
	#define RCM_2SR_TEST_2	"[1.1] 2sr same service with live and rb"			/*!< @brief [1.1] 2sr same service with live and rb */
	#define RCM_2SR_TEST_3	"[1.2] 2sr live assigned stop SGT no user "			/*!< @brief [1.2] 2sr live assigned stop SGT */
	#define RCM_2SR_TEST_4	"[1.3] 2sr plus live plus DA Share no conflict"		/*!< @brief [1.3] 2sr plus live plus DA Share no conflict */
	#define RCM_2SR_TEST_5	"[1.4] 2sr plus live plus DA Share with conflict"	/*!< @brief [1.4] 2sr plus live plus DA Share with conflict */
	/* @} */
/* @} */

/*****************************************************************************\
  \JOB_TYPES_AND_PROPS_TESTS
\*****************************************************************************/

/**
  @defgroup JOB_TYPES_AND_PROPS_TESTS [2] Job's types and properties Tests
   @brief Resources assignment for different job types, or based on job's properties.
 */

/** @addtogroup JOB_TYPES_AND_PROPS_TESTS */
/* @{ */
#define RCM_JOB_TYPES_AND_PROPS_TEST_1	"[2.1] create and assign disk to cdl job"					/*!< @brief [2.1] create and assign disk to cdl job */
#define RCM_JOB_TYPES_AND_PROPS_TEST_2	"[2.2] create and assign disk & ip to cdl job"				/*!< @brief [2.2] create and assign disk & ip to cdl job */
#define	RCM_JOB_TYPES_AND_PROPS_TEST_3	"[2.3] create and assign DA Job"							/*!< @brief [2.3] create and assign DA Job */
#define	RCM_JOB_TYPES_AND_PROPS_TEST_4	"[2.4] create and assign Live and DA Jobs with share"		/*!< @brief [2.4] create and assign Live and DA Jobs with share */
#define	RCM_JOB_TYPES_AND_PROPS_TEST_5	"[2.5] create and assign Live and DA Jobs without_share"	/*!< @brief [2.5] create and assign Live and DA Jobs without_share */
#define	RCM_JOB_TYPES_AND_PROPS_TEST_6	"[2.6] create and assign pvod"								/*!< @brief [2.6] create and assign pvod */
#define	RCM_JOB_TYPES_AND_PROPS_TEST_7	"[2.7] create and assign reserved disk"						/*!< @brief [2.7] create and assign reserved disk */
#define	RCM_JOB_TYPES_AND_PROPS_TEST_8	"[2.8] create and assign reserved disk reservation failed"	/*!< @brief [2.8] create and assign reserved disk reservation failed */
#define	RCM_JOB_TYPES_AND_PROPS_TEST_9	"[2.9] create and assign second live"						/*!< @brief [2.9] create and assign second live */
#define	RCM_JOB_TYPES_AND_PROPS_TEST_10	"[2.10] create and assign series recurring"					/*!< @brief [2.10] create and assign series recurring */
#define	RCM_JOB_TYPES_AND_PROPS_TEST_11	"[2.11] create and assign rec keep job"						/*!< @brief [2.11] create and assign rec keep job */
#define	RCM_JOB_TYPES_AND_PROPS_TEST_12	"[2.12] create and assign MR + live on same service"		/*!< @brief [2.11] create and assign MR + live on same service each gets a different tuner*/

/* @} */

/*****************************************************************************\
  \CHANNEL_CHANGE_TESTS
\*****************************************************************************/

/**
  @defgroup CHANNEL_CHANGE_TESTS [3] Channel-change Tests
   @brief Channel change in different scenarios.
 */

/** @addtogroup CHANNEL_CHANGE_TESTS */
/* @{ */
#define RCM_CHANNEL_CHANGE_TEST_0			"[3.0] Channel Change"
#define RCM_CHANNEL_CHANGE_TEST_1	"[3.1] channel change clash"														/*!< @brief [3.1] channel change clash */
#define RCM_CHANNEL_CHANGE_TEST_2	"[3.2] channel change clash and snatch"												/*!< @brief [3.2] channel change clash and snatch */
#define	CHANNEL_CHANGE_TEST_3	"[3.3] channel change old live share with recording"								/*!< @brief [3.3] channel change old live share with recording */
#define	CHANNEL_CHANGE_TEST_4	"[3.4] channel change old live share with recording and new live exclusive"			/*!< @brief [3.4] channel change old live share with recording and new live exclusive */
#define	CHANNEL_CHANGE_TEST_5	"[3.5] channel change old live share with releasing recording"						/*!< @brief [3.5] channel change old live share with releasing recording */
#define	CHANNEL_CHANGE_TEST_6	"[3.6] channel change old live on tuner2 new gets tuner2"							/*!< @brief [3.6] channel change old live on tuner2 new gets tuner2 */
#define	CHANNEL_CHANGE_TEST_7	"[3.7] channel change old live on tuner2 recording on tuner1 new live exclusive"	/*!< @brief [3.7] channel change old live on tuner2 recording on tuner1 new live exclusive */
#define	CHANNEL_CHANGE_TEST_8	"[3.8] channel change conflict with future rec"										/*!< @brief [3.8] channel change conflict with future rec */
#define	CHANNEL_CHANGE_TEST_9	"[3.9] channel change conflict with future rec dont look ahead"						/*!< @brief [3.9] channel change conflict with future rec dont look ahead */
#define	CHANNEL_CHANGE_TEST_10	"[3.10] channel change on same service"												/*!< @brief [3.10] channel change on same service */
#define	CHANNEL_CHANGE_TEST_11	"[3.11] channel change old live share with DA"										/*!< @brief [3.11] channel change old live share with DA */
/* @} */

/*****************************************************************************\
  \1_MINUTE_BEFORE_TESTS
\*****************************************************************************/

/**
  @defgroup 1_MINUTE_BEFORE_TESTS [4] 1-minute-before Tests
   @brief simulating scenarios 1 minute before a booked recording should start.
 */

/** @addtogroup 1_MINUTE_BEFORE_TESTS */
/* @{ */
#define RCM_1MIN_BEFORE_TEST_1	 "[4.1] 1min before cancel live"												/*!< @brief [4.1] 1min before cancel live */	
#define RCM_1MIN_BEFORE_TEST_2	 "[4.2] 1min before cancel live after conflict situation ended"					/*!< @brief [4.2] 1min before cancel live after conflict situation ended */		
#define RCM_1MIN_BEFORE_TEST_3	 "[4.3] 1min before cancel live GetTuneOption"									/*!< @brief [4.3] 1min before cancel live GetTuneOption */
#define RCM_1MIN_BEFORE_TEST_4	 "[4.4] 1min before cancel live GetTuneOptions before recording was assigned"	/*!< @brief [4.4] 1min before cancel live GetTuneOptions before recording was assigned */		
#define RCM_1MIN_BEFORE_TEST_5	 "[4.5] 1min before cancel rec2"												/*!< @brief [4.5] 1min before cancel rec2 */
#define RCM_1MIN_BEFORE_TEST_6	 "[4.6] 1min before cancel rec2 record another one"								/*!< @brief [4.6] 1min before cancel rec2 record another one */
#define RCM_1MIN_BEFORE_TEST_7	 "[4.7] 1min before conflict notification sent"									/*!< @brief [4.7] 1min before conflict notification sent */
#define RCM_1MIN_BEFORE_TEST_8	 "[4.8] 1min before destroy live before release conflict"						/*!< @brief [4.8] 1min before destroy live before release conflict */
#define RCM_1MIN_BEFORE_TEST_9	 "[4.9] 1min before destroy live before release handle"							/*!< @brief [4.9] 1min before destroy live before release handle */
#define RCM_1MIN_BEFORE_TEST_10	 "[4.10] 1min before destroy live before release handle assign new live"		/*!< @brief [4.10] 1min before destroy live before release handle assign new live */
#define RCM_1MIN_BEFORE_TEST_11	 "[4.11] 1min before destroyOldLive createNew releaseHandle"					/*!< @brief [4.11] 1min before destroyOldLive createNew releaseHandle */
#define RCM_1MIN_BEFORE_TEST_12	 "[4.12] 1min before situation ended by deletion of recording"					/*!< @brief [4.12] 1min before situation ended by deletion of recording */
#define RCM_1MIN_BEFORE_TEST_13	 "[4.13] 1min before where LP exists"											/*!< @brief [4.13] 1min before where LP exists */
#define RCM_1MIN_BEFORE_TEST_14	 "[4.14] 1min before with RB cancel rec2"										/*!< @brief [4.14] 1min before with RB cancel rec2 */
/* @} */

/*****************************************************************************\
  \TUNER_BOOKING_CONFLICT_TESTS
\*****************************************************************************/

/**
  @defgroup TUNER_BOOKING_CONFLICT_TESTS [5] tuner-booking-conflict Tests
   @brief booking scenarios that cause tuner conflict.
 */

/** @addtogroup TUNER_BOOKING_CONFLICT_TESTS */
/* @{ */
#define RCM_TBC_TEST_1	 "[5.1] Two events no TBC"												/*!< @brief [5.1] Two recordings no TBC */	
#define RCM_TBC_TEST_2	 "[5.2] Third Recording results in TBC"										/*!< @brief [5.2] Three recordings resulting in Tuner Booking conflict */	
#define RCM_TBC_TEST_3	 "[5.3] tuner booking conflict 3 future recs"												/*!< @brief [5.1] tuner booking conflict 3 future recs */	
#define RCM_TBC_TEST_4	 "[5.4] tuner booking conflict 3SR_1JobNotInResolution"	/*!< @brief [5.2] tuner booking conflict 3 future recs change start time send resolved notification */	
#define RCM_TBC_TEST_5	 "[5.5] tuner booking conflict 5 future recs and reslove"								/*!< @brief [5.3] tuner booking conflict numerous future recs overbooked */	
#define RCM_TBC_TEST_9   "[5.6] back to back recordings and tbc"

#define RCM_TBC_TEST_6	 "[5.7]Viasat OTT tuner booking conflict 3 future recs change start time send resolved notification"	/*!< @brief [5.2] tuner booking conflict 3 future recs change start time send resolved notification */	
#define RCM_TBC_TEST_7	 "[5.8]Viasat OTT tuner booking conflict numerous future recs overbooked"								/*!< @brief [5.3] tuner booking conflict numerous future recs overbooked */	
#define RCM_TBC_TEST_8	 "[5.9]Viasat OTT tuner booking conflict remove job from resolution"									/*!< @brief [5.4] tuner booking conflict remove job from resolution */	


#define RCM_TBC_TEST_10  "[5.10] SBB ,1SR, 2 Satellite booking, Conflict And Resolve "   
#define RCM_TBC_TEST_11  "[5.11] SBB ,1SR, 2 Terrestrial booking,conflict And Resolve "   
#define RCM_TBC_TEST_12  "[5.12] SBB ,1SR, 4 Satellite booking,conflict And Resolve "   
#define RCM_TBC_TEST_13  "[5.13] SBB ,1SR, 4 Terrestrial booking,conflict And Resolve "   
#define RCM_TBC_TEST_14  "[5.14] SBB ,1SR, 3 Terrestrial B2B And 1 Satellite booking,conflict And Resolve "   
#define RCM_TBC_TEST_15  "[5.15] SBB ,1SR, 2 Terrestrial  And 2 Satellite booking,No Conflict  "
#define RCM_TBC_TEST_16  "[5.16] SBB ,1SR, 3 Satellite B2B And 1 Satellite booking,No Conflict "
#define RCM_TBC_TEST_17  "[5.17] SBB ,2SR, 2 Satellite booking ,Conflict and Resolve"   
#define RCM_TBC_TEST_18  "[5.18] SBB ,2SR, 2 Terrestrial booking Conflict and Resolve"   
#define RCM_TBC_TEST_19  "[5.19] SBB ,2SR, 2 Terrestrial, 1 Satellite booking Conflict and Resolve"   
#define RCM_TBC_TEST_20  "[5.20] SBB ,2SR, 4 Terrestrial, 1 Satellite booking Conflict and Resolve"   
#define RCM_TBC_TEST_21  "[5.21] SBB ,2SR, 1 Terrestrial, 1 Satellite booking No Conflict"   
#define RCM_TBC_TEST_22  "[5.22] SBB ,2SR, 3 Terrestrial, 1 Satellite booking No Conflict"   
#define RCM_TBC_TEST_23  "[5.23] SBB ,3SR, 3 Satellite booking ,Conflict and Resolve"   
#define RCM_TBC_TEST_24  "[5.24] SBB ,3SR, 1 Terrestrial, 1 Satellite booking Conflict and Resolve"   
#define RCM_TBC_TEST_25  "[5.25] SBB ,3SR, 1 Terrestrial, 3 Satellite booking Conflict and Resolve"   
#define RCM_TBC_TEST_26  "[5.26] SBB ,3SR, 4 Terrestrial, 2 Satellite booking Conflict and Resolve"   
#define RCM_TBC_TEST_27  "[5.27] SBB ,3SR, 1 Terrestrial, 2 Satellite booking Conflict and Resolve"   
#define RCM_TBC_TEST_28  "[5.28] SBB ,3SR, 3 Terrestrial, 2 Satellite booking Conflict and Resolve"   
#define RCM_TBC_TEST_29  "[5.29]  SBB ,3SR, 5 Satellite booking and 1 Satellite booking , conflict and resolve]"
#define RCM_TBC_TEST_30  "[5.30]  SBB ,3SR, 7 Satellite booking and 1 Satellite booking , conflict and resolve]"
#define RCM_TBC_TEST_31  "[5.31]  SBB ,3SR, 4S, 2T and 1 S booking conflict and resolve   "
#define RCM_TBC_TEST_32  "[5.32]  SBB ,2SR, 2 Satellite booking and 1 Satellite booking , conflict and resolve]"
#define RCM_TBC_TEST_33  "[5.33]  SBB ,1SR, 3 Satellite booking and 1 Satellite booking ,2 jobs in conflict and resolve]"
#define RCM_TBC_TEST_34	 "[5.34]"
#define RCM_TBC_TEST_35  "[5.35]"
#define RCM_TBC_TEST_36  "[5.36]"














/* @} */

/*****************************************************************************\
  \DISK_BOOKING_CONFLICT_TESTS
\*****************************************************************************/

/**
  @defgroup DISK_BOOKING_CONFLICT_TESTS [6] disk-booking-conflict Tests
   @brief recordings/assets cause disk immediate conflict due to lack of disk space.
 */

/** @addtogroup DISK_BOOKING_CONFLICT_TESTS */
/* @{ */
#define RCM_DBC_TEST_1	 "[6.1] Reservation for CDL makes no conflict"				/*!< @brief [6.1] Reservation for CDL makes no conflict */	
#define RCM_DBC_TEST_2	 "[6.2] Reservation for CDL makes a conflict which is resolved auomatically"	/*!< @brief [6.2] Reservation for CDL makes a conflict which is resolved auomatically */	
/** @addtogroup TODO_TEST */	/* @{ */
	#define RCM_DBC_TEST_3	 "[6.3] Recording event, autom mode, no free space but there are non-keep viewd events"	/*!< @brief [6.3] Recording event, autom mode, no free space but there are non-keep viewd events */	
	#define RCM_DBC_TEST_4	 "[6.4] Recording event, autom mode, no free space all recorded events are keep"		/*!< @brief [6.4]Recording event, autom mode, no free space all recorded events are keep */	
	#define RCM_DBC_TEST_5	 "[6.5] Recording event, manual mode, no free space, conflict to user"	/*!< @brief [6.5] Recording event, manual mode, no free space, conflict to user */	
	/* @} */
/* @} */

/*****************************************************************************\
  \DISK_IMMEDIATE_CONFLICT_TESTS
\*****************************************************************************/

/**
  @defgroup DISK_IMMEDIATE_CONFLICT_TESTS [7] disk-immediate-conflict Tests
   @brief recordings cause disk immediate conflict due to lack of disk space.
 */

/** @addtogroup DISK_IMMEDIATE_CONFLICT_TESTS */
/* @{ */
#define RCM_DIC_TEST_1	 "[7.1] disk imm conf automatic resolution"				/*!< @brief [7.1] disk imm conf automatic resolutio */	
#define RCM_DIC_TEST_2	 "[7.2] disk imm conf user deletion"					/*!< @brief [7.2] disk imm conf user deletion */	
#define RCM_DIC_TEST_3	 "[7.3] disk imm conf user deletion insufficient set"	/*!< @brief [7.3] disk imm conf user deletion insufficient set */	
#define RCM_DIC_TEST_4	 "[7.4] disk imm conf user deletion sufficient set"		/*!< @brief [7.4] disk imm conf user deletion sufficient set */	
#define RCM_DIC_TEST_5	 "[7.5] disk imm conf user deletion 2 resolvers exist"	/*!< @brief [7.5] disk imm conf user deletion 2 resolvers exist */	
/* @} */

/*****************************************************************************\
  \REMINDER_BOOKING_CONFLICT_TESTS
\*****************************************************************************/

/**
  @defgroup REMINDER_BOOKING_CONFLICT_TESTS [7] reminder-booking-conflict Tests
   @brief reminders conflict scenarios .
 */

/** @addtogroup REMINDER_BOOKING_CONFLICT_TESTS */
/* @{ */
#define RCM_RBC_TEST_1	 "[7.1] reminder booking conflict 3 future reminders"									/*!< @brief [7.1] reminder booking conflict 3 future reminders */	
#define RCM_RBC_TEST_2	 "[7.2] reminder booking conflict numerous future reminders overbooked"					/*!< @brief [7.2] reminder booking conflict numerous future reminders overbooked */	
#define RCM_RBC_TEST_3	 "[7.3] same start time reminder booking conflict 3 future reminders"					/*!< @brief [7.3] same start time reminder booking conflict 3 future reminders */	
#define RCM_RBC_TEST_4	 "[7.4] same start time reminder booking conflict numerous future reminders overbooked"	/*!< @brief [7.4] same start time reminder booking conflict numerous future reminders overbooked */	
/* @} */

/*****************************************************************************\
  \EXTERNAL_DISK_TESTS
\*****************************************************************************/

/**
  @defgroup EXTERNAL_DISK_TESTS [8] external disk Tests
   @brief simulating scenarios with external disk connected.
 */

/** @addtogroup EXTERNAL_DISK_TESTS */
/* @{ */
#define RCM_EXTERNAL_DISK_TEST_1	 "[8.1] ed create and assign live and rec jobs"					/*!< @brief [8.1] ed create and assign live and rec jobs */	
#define RCM_EXTERNAL_DISK_TEST_2	 "[8.2] ed assign rec job when one quota-part is not allowed"	/*!< @brief [8.2] ed assign rec job when one quota-part is not allowed */	
#define RCM_EXTERNAL_DISK_TEST_3	 "[8.3] ed disk booking conflict exist"							/*!< @brief [8.3] ed disk booking conflict exist */	
#define RCM_EXTERNAL_DISK_TEST_4	 "[8.4] ed disk booking conflict not exist"						/*!< @brief [8.4] ed disk booking conflict not exist */	
#define RCM_EXTERNAL_DISK_TEST_5	 "[8.5] ed disk imm conf after reboot"							/*!< @brief [8.5] ed disk imm conf after reboot */	
#define RCM_EXTERNAL_DISK_TEST_6	 "[8.6] ed disk imm conf all disks full automatic resolution"	/*!< @brief [8.6] ed disk imm conf all disks full automatic resolution */	
#define RCM_EXTERNAL_DISK_TEST_7	 "[8.7] ed disk imm conf all disks full manual resolution"		/*!< @brief [8.7] ed disk imm conf all disks full manual resolution */	
#define RCM_EXTERNAL_DISK_TEST_8	 "[8.8] ed disk imm conf delete job on a disabled disk"			/*!< @brief [8.8] ed disk imm conf delete job on a disabled disk */	
#define RCM_EXTERNAL_DISK_TEST_9	 "[8.9] ed disk imm conf disable disk during resolution"		/*!< @brief [8.9] ed disk imm conf disable disk during resolution */	
#define RCM_EXTERNAL_DISK_TEST_10	 "[8.10] ed check disk save conflict"							/*!< @brief [8.10] ed check disk save conflict */	
/* @} */


#endif /* RCM_TEST_DESCRIPTION_H */




