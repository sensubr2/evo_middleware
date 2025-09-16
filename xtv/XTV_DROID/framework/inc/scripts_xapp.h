/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

   \- Assumptions:
  
  \- open issues:


  ===========================================================================
   File name: scripts_xapp.h    Author: eorian  Date: 13/03/06

\*****************************************************************************/

#ifndef __XAPP_SCRIPTS_H__
#define __XAPP_SCRIPTS_H__

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
//AG@NDS: moved from scripts_xapp.c, so it will be recognized by scripts_report.c
enum SCRIPT_STATE{
	SCRIPT_START = 0 ,
	SCRIPT_END
};

#define TEST_SET_LENGTH 100 

typedef struct _SCRIPT_REQUEST {
	char test_set [TEST_SET_LENGTH];
	int script_id;
	int run_num;
}SCRIPT_REQUEST;

#define NUM_OF_SCRIPTS 700




/*****************************************************************************\
  \Include files
\*****************************************************************************/

//#include "scripts_xapp.h" AG@NDS
#include "xapp.h"


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


XSTATUS script1 ( void ) ;
XSTATUS script2 ( void ) ;
XSTATUS script3 ( void ) ;
XSTATUS script4 ( void ) ;
XSTATUS script5 ( void ) ;
XSTATUS script6 ( void ) ;
XSTATUS script7 ( void ) ;
XSTATUS script8 ( void ) ;
XSTATUS script9 ( void ) ;
XSTATUS script10 ( void ) ;
XSTATUS script11 ( void ) ;
XSTATUS script12 ( void ) ;
XSTATUS script13 ( void ) ;
XSTATUS script14 ( void ) ;
XSTATUS script15 ( void ) ;
XSTATUS script16 ( void ) ;
XSTATUS script17 ( void ) ;
XSTATUS script18 ( void ) ;
XSTATUS script19 ( void ) ;
XSTATUS script20 ( void ) ;
XSTATUS script21 ( void ) ;
XSTATUS script22 ( void ) ;
XSTATUS script23 ( void ) ;
XSTATUS script24 ( void ) ;
XSTATUS script25 ( void ) ;
XSTATUS script26 ( void ) ;
XSTATUS script27 ( void ) ;
XSTATUS script28 ( void ) ;
XSTATUS script29 ( void ) ;
XSTATUS script30 ( void ) ;
XSTATUS script31 ( void ) ;
XSTATUS script32 ( void ) ;
XSTATUS script33 ( void ) ;
XSTATUS script34 ( void ) ;
XSTATUS script35 ( void ) ;
XSTATUS script36 ( void ) ;
XSTATUS script37 ( void ) ;
XSTATUS script38 ( void ) ;
XSTATUS script39 ( void ) ;
XSTATUS script40 ( void ) ;
XSTATUS script41 ( void ) ;
XSTATUS script42 ( void ) ;
XSTATUS script43 ( void ) ;
XSTATUS script44 ( void ) ;
XSTATUS script45 ( void ) ;
XSTATUS script46 ( void ) ;
XSTATUS script47 ( void ) ;
XSTATUS script48 ( void ) ;
XSTATUS script49 ( void ) ;
XSTATUS script50 ( void ) ;
XSTATUS script51 ( void ) ;
XSTATUS script52 ( void ) ;
XSTATUS script53 ( void ) ;
XSTATUS script54 ( void ) ;
XSTATUS script55 ( void ) ;
XSTATUS script56 ( void ) ;
XSTATUS script57 ( void ) ;
XSTATUS script58 ( void ) ;
XSTATUS script59 ( void ) ;
XSTATUS script60 ( void ) ;
XSTATUS script61 ( void ) ;
XSTATUS script62 ( void ) ;
XSTATUS script63 ( void ) ;
XSTATUS script64 ( void ) ;
XSTATUS script65 ( void ) ;
XSTATUS script66 ( void ) ;
XSTATUS script67 ( void ) ;
XSTATUS script68 ( void ) ;
XSTATUS script69 ( void ) ;
XSTATUS script70 ( void ) ;
XSTATUS script71 ( void ) ;
XSTATUS script72 ( void ) ;
XSTATUS script73 ( void ) ;
XSTATUS script74 ( void ) ;
XSTATUS script75 ( void ) ;
XSTATUS script76 ( void ) ;
XSTATUS script77 ( void ) ;
XSTATUS script78 ( void ) ;
XSTATUS script79 ( void ) ;
XSTATUS script80 ( void ) ;
XSTATUS script81 ( void ) ;
XSTATUS script82 ( void ) ;
XSTATUS script83 ( void ) ;
XSTATUS script84 ( void ) ;
XSTATUS script85 ( void ) ;
XSTATUS script86 ( void ) ;
XSTATUS script87 ( void ) ;
XSTATUS script88 ( void ) ;
XSTATUS script89 ( void ) ;
XSTATUS script90 ( void ) ;
XSTATUS script91 ( void ) ;
XSTATUS script92 ( void ) ;
XSTATUS script93 ( void ) ;
XSTATUS script94 ( void ) ;
XSTATUS script95 ( void ) ;
XSTATUS script96 ( void ) ;
XSTATUS script97 ( void ) ;
XSTATUS script98 ( void ) ;
XSTATUS script99 ( void ) ;
XSTATUS script100 ( void ) ;
XSTATUS script101 ( void ) ;
XSTATUS script102 ( void ) ;
XSTATUS script103 ( void ) ;
XSTATUS script104 ( void ) ;
XSTATUS script105 ( void ) ;
XSTATUS script106 ( void ) ;
XSTATUS script107 ( void ) ;
XSTATUS script108 ( void ) ;
XSTATUS script109 ( void ) ;
XSTATUS script110 ( void ) ;
XSTATUS script111 ( void ) ;
XSTATUS script112 ( void ) ;
XSTATUS script113 ( void ) ;
XSTATUS script114 ( void ) ;
XSTATUS script115 ( void ) ;
XSTATUS script116 ( void ) ;
XSTATUS script117 ( void ) ;
XSTATUS script118 ( void ) ;
XSTATUS script119 ( void ) ;
XSTATUS script120 ( void ) ;
XSTATUS script121 ( void ) ;
XSTATUS script122 ( void ) ;
XSTATUS script123 ( void ) ;
XSTATUS script124 ( void ) ;
XSTATUS script125 ( void ) ;
XSTATUS script126 ( void ) ;
XSTATUS script127 ( void ) ;
XSTATUS script128 ( void ) ;
XSTATUS script129 ( void ) ;
XSTATUS script130 ( void ) ;
XSTATUS script131 ( void ) ;
XSTATUS script132 ( void ) ;
XSTATUS script133 ( void ) ;
XSTATUS script134 ( void ) ;
XSTATUS script135 ( void ) ;
XSTATUS script136 ( void ) ;
XSTATUS script137 ( void ) ;
XSTATUS script138 ( void ) ;
XSTATUS script139 ( void ) ;
XSTATUS script140 ( void ) ;
XSTATUS script141 ( void ) ;
XSTATUS script142 ( void ) ;
XSTATUS script143 ( void ) ;
XSTATUS script144 ( void ) ;
XSTATUS script145 ( void ) ;
XSTATUS script146 ( void ) ;
XSTATUS script147 ( void ) ;
XSTATUS script148 ( void ) ;
XSTATUS script149 ( void ) ;
XSTATUS script150 ( void ) ;
XSTATUS script151 ( void ) ;
XSTATUS script152 ( void ) ;
XSTATUS script153 ( void ) ;
XSTATUS script154 ( void ) ;
XSTATUS script155 ( void ) ;
XSTATUS script156 ( void ) ;
XSTATUS script157 ( void ) ;
XSTATUS script158 ( void ) ;
XSTATUS script159 ( void ) ;
XSTATUS script160 ( void ) ;
XSTATUS script161 ( void ) ;
XSTATUS script162 ( void ) ;
XSTATUS script163 ( void ) ;
XSTATUS script164 ( void ) ;
XSTATUS script165 ( void ) ;
XSTATUS script166 ( void ) ;
XSTATUS script167 ( void ) ;
XSTATUS script168 ( void ) ;
XSTATUS script169 ( void ) ;
XSTATUS script170 ( void ) ;
XSTATUS script171 ( void ) ;
XSTATUS script172 ( void ) ;
XSTATUS script173 ( void ) ;
XSTATUS script174 ( void ) ;
XSTATUS script175 ( void ) ;
XSTATUS script176 ( void ) ;
XSTATUS script177 ( void ) ;
XSTATUS script178 ( void ) ;
XSTATUS script179 ( void ) ;
XSTATUS script180 ( void ) ;
XSTATUS script181 ( void ) ;
XSTATUS script182 ( void ) ;
XSTATUS script183 ( void ) ;
XSTATUS script184 ( void ) ;
XSTATUS script185 ( void ) ;
XSTATUS script186 ( void ) ;
XSTATUS script187 ( void ) ;
XSTATUS script188 ( void ) ;
XSTATUS script189 ( void ) ;
XSTATUS script190 ( void ) ;
XSTATUS script191 ( void ) ;
XSTATUS script192 ( void ) ;
XSTATUS script193 ( void ) ;
XSTATUS script194 ( void ) ;
XSTATUS script195 ( void ) ;
XSTATUS script196 ( void ) ;
XSTATUS script197 ( void ) ;
XSTATUS script198 ( void ) ;
XSTATUS script199 ( void ) ;
XSTATUS script200 ( void ) ;
XSTATUS script201 ( void ) ;
XSTATUS script202 ( void ) ;
XSTATUS script203 ( void ) ;
XSTATUS script204 ( void ) ;
XSTATUS script205 ( void ) ;
XSTATUS script206 ( void ) ;
XSTATUS script207 ( void ) ;
XSTATUS script208 ( void ) ;
XSTATUS script209 ( void ) ;
XSTATUS script210 ( void ) ;
XSTATUS script211 ( void ) ;
XSTATUS script212 ( void ) ;
XSTATUS script213 ( void ) ;
XSTATUS script214 ( void ) ;
XSTATUS script215 ( void ) ;
XSTATUS script216 ( void ) ;
XSTATUS script217 ( void ) ;
XSTATUS script218 ( void ) ;
XSTATUS script219 ( void ) ;
XSTATUS script220 ( void ) ;
XSTATUS script221 ( void ) ;
XSTATUS script222 ( void ) ;
XSTATUS script223 ( void ) ;
XSTATUS script224 ( void ) ;
XSTATUS script225 ( void ) ;
XSTATUS script226 ( void ) ;
XSTATUS script227 ( void ) ;
XSTATUS script228 ( void ) ;
XSTATUS script229 ( void ) ;
XSTATUS script230 ( void ) ;
XSTATUS script231 ( void ) ;
XSTATUS script232 ( void ) ;
XSTATUS script233 ( void ) ;
XSTATUS script234 ( void ) ;
XSTATUS script235 ( void ) ;
XSTATUS script236 ( void ) ;
XSTATUS script237 ( void ) ;
XSTATUS script238 ( void ) ;
XSTATUS script239 ( void ) ;
XSTATUS script240 ( void ) ;
XSTATUS script241 ( void ) ;
XSTATUS script242 ( void ) ;
XSTATUS script243 ( void ) ;
XSTATUS script244 ( void ) ;
XSTATUS script245 ( void ) ;
XSTATUS script246 ( void ) ;
XSTATUS script247 ( void ) ;
XSTATUS script248 ( void ) ;
XSTATUS script249 ( void ) ;
XSTATUS script250 ( void ) ;
XSTATUS script251 ( void ) ;
XSTATUS script252 ( void ) ;
XSTATUS script253 ( void ) ;
XSTATUS script254 ( void ) ;
XSTATUS script255 ( void ) ;
XSTATUS script256 ( void ) ;
XSTATUS script257 ( void ) ;
XSTATUS script258 ( void ) ;
XSTATUS script259 ( void ) ;
XSTATUS script260 ( void ) ;
XSTATUS script261 ( void ) ;
XSTATUS script262 ( void ) ;
XSTATUS script263 ( void ) ;
XSTATUS script264 ( void ) ;
XSTATUS script265 ( void ) ;
XSTATUS script266 ( void ) ;
XSTATUS script267 ( void ) ;
XSTATUS script268 ( void ) ;
XSTATUS script269 ( void ) ;
XSTATUS script270 ( void ) ;
XSTATUS script271 ( void ) ;
XSTATUS script272 ( void ) ;
XSTATUS script273 ( void ) ;
XSTATUS script274 ( void ) ;
XSTATUS script275 ( void ) ;
XSTATUS script276 ( void ) ;
XSTATUS script277 ( void ) ;
XSTATUS script278 ( void ) ;
XSTATUS script279 ( void ) ;
XSTATUS script280 ( void ) ;
XSTATUS script281 ( void ) ;
XSTATUS script282 ( void ) ;
XSTATUS script283 ( void ) ;
XSTATUS script284 ( void ) ;
XSTATUS script285 ( void ) ;
XSTATUS script286 ( void ) ;
XSTATUS script287 ( void ) ;
XSTATUS script288 ( void ) ;
XSTATUS script289 ( void ) ;
XSTATUS script290 ( void ) ;
XSTATUS script291 ( void ) ;
XSTATUS script292 ( void ) ;
XSTATUS script293 ( void ) ;
XSTATUS script294 ( void ) ;
XSTATUS script295 ( void ) ;
XSTATUS script296 ( void ) ;
XSTATUS script297 ( void ) ;
XSTATUS script298 ( void ) ;
XSTATUS script299 ( void ) ;
XSTATUS script300 ( void );
XSTATUS script301 ( void );
XSTATUS script302 ( void );
XSTATUS script303 ( void );
XSTATUS script304 ( void );
XSTATUS script305 ( void );
XSTATUS script306 ( void );
XSTATUS script307 ( void );
XSTATUS script308 ( void );
XSTATUS script309 ( void );
XSTATUS script310 ( void );
XSTATUS script311 ( void );
XSTATUS script312 ( void );
XSTATUS script313 ( void );
XSTATUS script314 ( void );
XSTATUS script315 ( void );
XSTATUS script316 ( void );
XSTATUS script317 ( void );
XSTATUS script318 ( void );
XSTATUS script319 ( void );
XSTATUS script320 ( void );
XSTATUS script321 ( void );
XSTATUS script322 ( void );
XSTATUS script323 ( void );
XSTATUS script324 ( void );
XSTATUS script325 ( void );
XSTATUS script326 ( void );
XSTATUS script327 ( void );
XSTATUS script328 ( void );
XSTATUS script329 ( void );
XSTATUS script330 ( void );
XSTATUS script331 ( void );
XSTATUS script332 ( void );
XSTATUS script333 ( void );
XSTATUS script334 ( void );
XSTATUS script335 ( void );
XSTATUS script336 ( void );
XSTATUS script337 ( void );
XSTATUS script338 ( void );
XSTATUS script339 ( void );
XSTATUS script340 ( void );
XSTATUS script341 ( void );
XSTATUS script342 ( void );
XSTATUS script343 ( void );
XSTATUS script344 ( void );
XSTATUS script345 ( void );
XSTATUS script346 ( void );
XSTATUS script347 ( void );
XSTATUS script348 ( void );
XSTATUS script349 ( void );
XSTATUS script350 ( void );
XSTATUS script351 ( void );
XSTATUS script352 ( void );
XSTATUS script353 ( void );
XSTATUS script354 ( void );
XSTATUS script355 ( void );
XSTATUS script356 ( void );
XSTATUS script357 ( void );
XSTATUS script358 ( void );
XSTATUS script359 ( void );
XSTATUS script360 ( void );
XSTATUS script361 ( void );
XSTATUS script362 ( void );
XSTATUS script363 ( void );
XSTATUS script364 ( void );
XSTATUS script365 ( void );
XSTATUS script366 ( void );
XSTATUS script367 ( void );
XSTATUS script368 ( void );
XSTATUS script369 ( void );
XSTATUS script370 ( void );
XSTATUS script371 ( void );
XSTATUS script372 ( void );
XSTATUS script373 ( void );
XSTATUS script374 ( void );
XSTATUS script375 ( void );
XSTATUS script376 ( void );
XSTATUS script377 ( void );
XSTATUS script378 ( void );
XSTATUS script379 ( void );
XSTATUS script380 ( void );
XSTATUS script381 ( void );
XSTATUS script382 ( void );
XSTATUS script383 ( void );
XSTATUS script384 ( void );
XSTATUS script385 ( void );
XSTATUS script386 ( void );
XSTATUS script387 ( void );
XSTATUS script388 ( void );
XSTATUS script389 ( void );
XSTATUS script390 ( void );
XSTATUS script391 ( void );
XSTATUS script392 ( void );
XSTATUS script393 ( void );
XSTATUS script394 ( void );
XSTATUS script395 ( void );
XSTATUS script396 ( void );
XSTATUS script397 ( void );
XSTATUS script398 ( void );
XSTATUS script399 ( void );
XSTATUS script400 ( void );
XSTATUS script401 ( void );
XSTATUS script402 ( void );
XSTATUS script403 ( void );
XSTATUS script404 ( void );
XSTATUS script405 ( void );
XSTATUS script406 ( void );
XSTATUS script407 ( void );
XSTATUS script408 ( void );
XSTATUS script409 ( void );
XSTATUS script410 ( void );
XSTATUS script411 ( void );
XSTATUS script412 ( void );
XSTATUS script413 ( void );
XSTATUS script414 ( void );
XSTATUS script415 ( void );
XSTATUS script416 ( void );
XSTATUS script417 ( void );
XSTATUS script418 ( void );
XSTATUS script419 ( void );
XSTATUS script420 ( void );
XSTATUS script421 ( void );
XSTATUS script422 ( void );
XSTATUS script423 ( void );
XSTATUS script424 ( void );
XSTATUS script425 ( void );
XSTATUS script426 ( void );
XSTATUS script427 ( void );
XSTATUS script428 ( void );
XSTATUS script429 ( void );
XSTATUS script430 ( void );
XSTATUS script431 ( void );
XSTATUS script432 ( void );
XSTATUS script433 ( void );
XSTATUS script434 ( void );
XSTATUS script435 ( void );
XSTATUS script436 ( void );
XSTATUS script437 ( void );
XSTATUS script438 ( void );
XSTATUS script439 ( void );
XSTATUS script440 ( void );
XSTATUS script441 ( void );
XSTATUS script442 ( void );
XSTATUS script443 ( void );
XSTATUS script444 ( void );
/* JU@NDS Now #define NUM_OF_SCRIPTS 700, if you are adding more than 600 scripts please change it*/
XSTATUS script_temp_1 ( void );
XSTATUS script_temp_2 ( void );
XSTATUS script_temp_3 ( void );
XSTATUS script_temp_4 ( void );
XSTATUS script_temp_5 ( void );
XSTATUS script_temp_6 ( void );
XSTATUS script_temp_7 ( void );
XSTATUS script_temp_8 ( void );
XSTATUS script_temp_9 ( void );
XSTATUS script_temp_10 ( void );
XSTATUS XTV_sanity(void);
XSTATUS XTV_sanity_set1(void);
XSTATUS XTV_sanity_set2(void);
XSTATUS XTV_sanity_set3(void);
XSTATUS XTV_sanity_set4(void);
XSTATUS XTV_sanity_set5(void);
XSTATUS MDI_sanity(void);
XSTATUS RB_sanity(void);
XSTATUS New_scripts(void);
XSTATUS ON_scripts(void);
XSTATUS Set_scripts(void);
XSTATUS Demo_script ( void ) ;
XSTATUS RB_regression(void);
XSTATUS MR_basic(void);
XSTATUS Playback_basic(void);
XSTATUS Stress_scripts(void);
XSTATUS PVR_component_testing(void);
XSTATUS RCM_regression(void);
XSTATUS MDI_stress_scripts(void);
XSTATUS XPVR_UnitTests ( void ) ;
XSTATUS Free_scripts_set ( void ) ;
XSTATUS PDB_scripts_set ( void ) ;
XSTATUS AppendTests(void);
XSTATUS RecordingTests(void);
XSTATUS ReRunCrashScripts(void);
XSTATUS	xtv_sanity_singletuner(void);
XSTATUS RunRebootScript(int scriptnum);
XSTATUS Guardtime_Scripts(void);
XSTATUS ForTest(void);


/*===========================================================================*/
/* services functions section */

/*===========================================================================*/
XSTATUS SCRIPT_BookRecordingNoClash ( _in_ XUSHORT		  channel , 
			          	              _in_ int			  delta ,
							          _out_ XPROGHANDLE * prog_handle ) ;
/*!<
  \Description: Books a recording where there is no tuner booking clash in it
  \Parameters:
      \- channel
	  \- delta
	  \- prog_handle 
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS SCRIPT_BookReminderNoClash ( _in_ XUSHORT		  channel , 
					                 _in_ int			  delta ,
							         _out_ XPROGHANDLE * prog_handle ) ;
/*!<
  \Description: Books a reminder where there is no tuner booking clash in it
  \Parameters:
      \- channel
	  \- delta
	  \- prog_handle 
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
/*===========================================================================*/
XSTATUS SCRIPT_InitTest ( _in_ int cycle, _in_ XBOOL delete_ctlg, _in_ XBOOL stop_xpush, _in_ int time_correction) ;
/*!<
  \Description: Inits the test
  \Parameters:
      \- cycle
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
/*===========================================================================*/
XSTATUS SCRIPT_LiveWithRB ( _in_ XUSHORT channel_key ) ;
							   
/*!<
  \Description:  Starts live on the given channels, 
                waits 10 seconds, and starts the RB
  \Parameters:
      \- channel_key
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS SCRIPT_SetNotifyPayload (  _in_  XULONG				identifier ,
								   _in_  XULONG				reason ,XULONG res_unsigned_val,
						   		   _out_ XNOTIFY_PAYLOAD *	notify_payload );

/*!<
  \Description: Sets notify_payload with the given identifier and reason 
  \Parameters:
      \- identifier 
	  \- reason
	  \- notify_payload
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS SCRIPT_GetStartTimeOfMR (_in_  XLONG delta, _out_ XTIME * start_time) ;
/*!<
  \Description: Get start time for manual recording according to delta (mins)

  \Parameters:
  
	  \- delta   
	  \- start_time
	
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
/*===========================================================================*/
XSTATUS SCRIPT_bookManualRecordingNoClash (_in_ XDURATION duration,
										   _in_ XTIME start_time,
										   _in_ XUSHORT channel,
										   _in_ XRECORD_MAN_FREQUENCY frequency) ;
/*!<
  \Description: Book manual recording according to the given duration and delta

  \Parameters:
      \- duration
	  \- start_time
	  \- channel
	  \- frequency
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
/*===========================================================================*/
XSTATUS SCRIPT_SFRB_ALL(_out_ int* number) ;
		
/*!<
  \Description: save from RB all events

  \Parameters:
		\- number    number events that were SFRB
	
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
/*===========================================================================*/
XSTATUS SCRIPT_UnRegisterAllCrids(void) ;

		
/*!<
  \Description: unrigester all crids
                You must open XPUSH DB before!!!!!  

  \Parameters:
		\- number    number events that were SFRB
	
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
/*===========================================================================*/
XSTATUS SCRIPT_RunScriptSet (int script_set, XBOOL display_report) ;
/*!<
  \Description: Run Script Set
  \Parameters:
		\- script_set    
		\- display_report
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
/*===========================================================================*/
 XSTATUS SCRIPT_RunScriptRequest (SCRIPT_REQUEST *script_request) ;
/*!<
  \Description: 
  \Parameters:
		\- 
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
/*===========================================================================*/
XSTATUS SCRIPT_NotifyXProcess (char *script_name) ;
/*!<
  \Description: Notify XProcess when a script finished running
  \Parameters:
		\- Script_name    
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
/*===========================================================================*/
/* report functions section */
/*===========================================================================*/
XSTATUS REPORT_PrintCurrentTime(int script_state); 
/*!<
  \Description: Print the current local STB time to the xml file 
  \Parameters: 			   
	  \- None
  \Returns: None 
/*===========================================================================*/

/*===========================================================================*/
XSTATUS REPORT_InitReport();
/*!<
  \Description: Create and open xml report file , write initial text to file
  \Parameters: 			   
	  \- None
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
/*============================================================================*/	 

/*===========================================================================*/
XSTATUS  REPORT_InitTestSet(char *test_set_name);
/*!<
  \Description: Write initial text of Test Set to file
  \Parameters: 			   
	  \- None
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
/*============================================================================*/	 

/*===========================================================================*/
XSTATUS  REPORT_InitScript();
/*!<
  \Description: Write initial text of Script to file
  \Parameters: 			   
	  \- None
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
/*============================================================================*/	 

/*============================================================================*/
XSTATUS REPORT_TermReport();
/*!<;
  \Description: Terminate the report: close file
  \Parameters: 			   
	  \- None
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
/*============================================================================*/	 

/*============================================================================*/
XSTATUS REPORT_TermTestSet();
/*!<
  \Description: Write ending text of test set to file
  \Parameters: 			   
	  \- None
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
/*============================================================================*/	 

/*============================================================================*/
XSTATUS REPORT_TermScript();
/*!<
  \Description: Write ending text of Script to file
  \Parameters: 			   
	  \- None
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
/*============================================================================*/	 

/*============================================================================*/
XSTATUS REPORT_GenerateHtml();
/*!<
  \Description: Generate a matching html file for the xml report file
  \Parameters: 			   
	  \- None
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
/*============================================================================*/

/*============================================================================*/
XSTATUS REPORT_DisplayReport(XBOOL display_report);
/*!<
  \Description: 
  \Parameters: 			   
	  \- display_report
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
/*============================================================================*/




#endif /* __XAPP_SCRIPTS_H__ */
