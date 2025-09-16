/****************************************************************
* README:  This file is a basic template for the configuration
* options of the MMAC API.  A copy should be made for each build
* and placed in the build directory under "mmac".
****************************************************************/
#ifndef _config_api_h_
#define _config_api_h_
/****************************************************************
*
* FILENAME 	
*           api.h
*
* PURPOSE 
*           Configuration file for the MMAC API
*
* AUTHOR 
*           MMAC
*
* DATE 	 
*           07/JAN/2002
*
*
*****************************************************************
*
* Copyright 2000 NEC Electronics (UK) Ltd. 
*
* This file is the property of NEC Electronics (UK) Ltd. The 
* unauthorised use, copy and transfer of all or any part of this 
* file is forbidden.
*
****************************************************************/

/****************************************************************/
/*								*/
/* NOTE: Use this file to configure the MMAC API.  It is	*/
/*       that each section is checked for the correct system	*/
/*       configuration BEFORE using the API			*/
/*								*/
/****************************************************************/
/****************************************************************/
/*								*/
/*			MMAC GENERAL SYSTEM SETUP		*/
/*								*/
/****************************************************************/

/** Device Select **/
#define EMMA_DEVICE_EMMA2	1
#define	EMMA_DEVICE_EMMA2L	2
#define	EMMA_DEVICE_EMMA2R	3
#define EMMA_DEVICE EMMA_DEVICE_EMMA2

/* Some useful defines */
#define MMAC_YES	(1)
#define MMAC_NO		(0)

#define MMAC_BITBLT_USED					(MMAC_YES)
#define MMAC_BOOT_USED 						(MMAC_YES)
#define MMAC_COPYPROTECT_USED				(MMAC_YES)
#define MMAC_CSI_USED						(MMAC_NO)
#define MMAC_DEBUG_USED 					(MMAC_YES)
#define MMAC_DMA_USED						(MMAC_YES)
#define	MMAC_DSCRAM_USED					(MMAC_YES)
#define MMAC_GPIO_USED						(MMAC_YES)
#define MMAC_ATA_USED						(MMAC_YES)
#define MMAC_ATAPI_USED						(MMAC_YES)
#define MMAC_IIC_USED						(MMAC_YES)
#define MMAC_IR_USED						(MMAC_YES)
#define MMAC_MISC_USED						(MMAC_YES)
#define MMAC_RTOS_USED						(MMAC_YES)
#define MMAC_SCARD_USED						(MMAC_YES)
#define MMAC_UART_USED						(MMAC_YES)
#define MMAC_CAPCOM_USED					(MMAC_YES)
#define MMAC_WATCHDOG_USED					(MMAC_NO)
#define MMAC_RTC_USED						(MMAC_NO)
#define	MMAC_ELU_USED						(MMAC_YES)
#define	MMAC_TIMER_USED						(MMAC_YES)
#define	MMAC_1284_USED						(MMAC_NO)
#define	MMAC_EEPROM_USED					(MMAC_YES)
#define	MMAC_TELETEXT_USED					(MMAC_YES)
#define	MMAC_VIDENC_USED					(MMAC_YES)
#define	MMAC_DEMUX_USED						(MMAC_YES)
#define	MMAC_DEMOD_USED						(MMAC_YES)
#define	MMAC_OSD_USED						(MMAC_YES)
#define	MMAC_CURSOR_USED					(MMAC_YES)
#define	MMAC_VIDEO_USED						(MMAC_YES)
#define	MMAC_PAS_USED						(MMAC_YES)
#define	MMAC_RECORD_USED					(MMAC_YES)
#define MMAC_FILE_USED						(MMAC_YES)
#define	MMAC_PLAYBACK_USED					(MMAC_YES)
#define MMAC_AUDIO_USED						(MMAC_YES)
#define MMAC_RAM_AUDIO_USED					(MMAC_YES)
#define MMAC_TIMECODE_USED 					(MMAC_YES)
#define MMAC_PCI_USED						(MMAC_NO)
#define	MMAC_JPEG_USED						(MMAC_YES)
#define MMAC_DISP_USED						(MMAC_YES)
#define MMAC_SCALER_USED					(MMAC_YES)
#define MMAC_TRICKMODE_USED					(MMAC_YES)
#define MMAC_STILLPIC_USED					(MMAC_YES)
#define MMAC_TRICKMODE_USED					(MMAC_YES)
#define MMAC_CCAPTION_USED		 		 	(MMAC_NO)
#define MMAC_SPU_USED						(MMAC_NO)
#define MMAC_DVI_USED                     	(MMAC_NO)

/* Enable/Disable the api debug output */
#define MMAC_DEBUG_ENABLE					(MMAC_NO)

#if defined (AMSTRAD_X180) && !defined(AMSTRAD_X180_PMON_ON_FUART1)
#define MMAC_PMON						(MMAC_NO)
#else
/* Enable/disable PMON support */
#define MMAC_PMON						(MMAC_YES)
#endif

/* Enable/disable cache */
#define MMAC_CACHE_ENABLE					(MMAC_YES)

/* Select if api debug is direct to the serial port of std out, or open tv */
/* Enable only one of the following */
#define MMAC_DEBUG_SERIAL					(MMAC_NO)
#define MMAC_DEBUG_OPENTV					(MMAC_YES)

/* Select which RTOS is used, these are mutually exclusive */
#define MMAC_RTOS_NUCLEUS					(MMAC_YES)
#define MMAC_RTOS_UCOS						(MMAC_NO)
#define MMAC_RTOS_INTENT					(MMAC_NO)

/* Enable use of GNU tool set */
#define MMAC_USE_GNU_TOOLS					(MMAC_NO)

/* Enable use of C++ */
#define MMAC_INSTANTIATE_CPLUSPLUS			(MMAC_NO)

/* Enable useful boot debug, helpfull when getting your system running from flash */
#define MMAC_BOOT_DEBUG						(MMAC_NO)

/* Set up the boot up code, make sure you select RAM type below */
#define MMAC_RUN_FROM_FLASH					(MMAC_NO)

/* When running from FLASH you must select one of the following */
#define MMAC_EMMA2_64MBIT_BY_32					(MMAC_NO)
#define MMAC_EMMA2_128MBIT_BY_16				(MMAC_YES)

/* Enable final production bootcode */
#define MMAC_PRODUCTION_BOOTCODE				(MMAC_NO)

/* Enable halt/reboot on exception */
#define MMAC_HALT_ON_EXCEPTION					(MMAC_NO)

/* Some boot config setup */
#define MMAC_INITIALISE_PORT_EXPANDER				(MMAC_NO)
#define MMAC_DONT_RELEASE_THE_IIC_BUS				(MMAC_NO)
#define MMAC_NO_USER_TIMER_HANDLER				(MMAC_YES)

/* Select only one of the following to enable system profiling, MMAC_DEBUG_PROFILE is recommended */
#define MMAC_PROFILE						(MMAC_NO)
#if defined(AMSTRAD_X180) && defined(AMSTRAD_X180_TRACE_DEBUG_PROFILE)
#define MMAC_DEBUG_PROFILE					(MMAC_YES)
#else
#define MMAC_DEBUG_PROFILE					(MMAC_NO)
#endif

/* Enable/disable the MMAC RTOS idle task */
#define MMAC_RTOS_IDLE_TASK					(MMAC_NO)

/* Some MMAC RTOS memory checing options */
#define MMAC_RTOS_MEMORY_VALIDATE				(MMAC_NO)
#define MMAC_RTOS_CHECK_MEMORY_LINK_LIST			(MMAC_NO)

/* some debug for infinite interrupt loop problems */
#define MMAC_RTOS_INFINITE_INTERRUPT_LOOP_DEBUG	(MMAC_YES)
/* Define if we use UI64 as structs or long longs */
#define MMAC_UI64_STRUCT					(MMAC_NO)

/* Default baud rate for the DSI serial module */
#define MMAC_DSI_UART0_BAUD_RATE				(DSI_BR_115200)
#define MMAC_DSI_UART1_BAUD_RATE				(DSI_BR_115200)
#define MMAC_DSI_UART2_BAUD_RATE				(DSI_BR_115200)
#define MMAC_DSI_UART3_BAUD_RATE				(DSI_BR_115200)

#define MMAC_ERROR_CHECKING					(MMAC_YES)

/* System HISR Values, these can be minimised after system testing */
#define MMAC_RTOS_WAKEUP_HISR_STACK_SIZE		(400)
#define MMAC_UART_HISR_STACK_SIZE				(400)
#define MMAC_IIC_HISR_STACK_SIZE				(400)	
#define MMAC_SCARD_HISR_STACK_SIZE				(400)
#define MMAC_1284_HISR_STACK_SIZE				(400)
#define MMAC_DEMUX_HISR_STACK_SIZE				(400)
#define MMAC_ATAPI_HISR_STACK_SIZE				(400)
#define MMAC_DMA_HISR_STACK_SIZE				(400)	  
#define MMAC_HDD_HISR_STACK_SIZE				(400)	  
#define	MMAC_ELU_HISR_STACK_SIZE				(400)
#define MMAC_RECORD_HISR_STACK_SIZE				(400)		
#define MMAC_PLAYBACK_HISR_STACK_SIZE			(1024)		
#define MMAC_PCI_HISR_STACK_SIZE				(400)		

/* System Task Values, these can be optimised after system testing */

/* - - - - TASK PRIORITIES AND STACK SIZES FOR NUCLEUS Operating System - - - - */
#if MMAC_RTOS_NUCLEUS

/* Main ELU task stack size and priority */
#define	MMAC_ELU_TASK_STACK_SIZE				(4096)
#define	MMAC_ELU_TASK_PRIORITY					(9)
/* Main RECORD task size and priority */
#define MMAC_RECORD_TASK_STACK_SIZE             (8*1024)
#define MMAC_RECORD_TASK_PRIORITY               (15)
/* Main SCARD task size and priority */
#define MMAC_SCARD_TASK_STACK_SIZE              (4096)
#define MMAC_SCARD_TASK_PRIORITY                (50)
#define MMAC_SCARD_PROTOCOL_TASK_STACK_SIZE     (4*1024)
#define MMAC_SCARD_PROTOCOL_TASK_PRIORITY       (80)
/* Main ATAPI task size and priority */
#define MMAC_ATAPI_TASK_STACK_SIZE				(8192)
#define MMAC_ATAPI_TASK_PRIORITY				(14)

/* Main menu task stack size and priority */
#define MMAC_MENU_TASK_STACK_SIZE				(4096)
#define MMAC_MENU_TASK_PRIORITY					(200)

#define	MMAC_PLAYBACK_TASK_STACK_SIZE			(8196)
#define	MMAC_PLAYBACK_TASK_PRIORITY				(20)

#define  MMAC_BITBLT_TASK_STACK_SIZE			(4096)
#define  MMAC_BITBLT_TASK_PRIORITY				(16)

#define ATA_CALLBACK_TASK_STACK_SIZE			(400)
#define ATA_CALLBACK_TASK_PRIORITY 	    		(220)

/********************************************************************************
MMAC_RAM_AUDIO_TASK_STACK_SIZE: Stack size for RAM AUDIO API generate TASK.
MMAC_RAM_AUDIO_TASK_PRIORITY:   Priority for RAM AUDIO API generate TASK.

  The Symbol of MMAC_RAM_AUDIO_TASK_STACK_SIZE should have larger than 4096.
*********************************************************************************/
#define MMAC_RAM_AUDIO_TASK_STACK_SIZE        (4096)
#define MMAC_RAM_AUDIO_TASK_PRIORITY          (30)

/********************************************************************************
MMAC_AUDIO_TASK_STACK_SIZE: Stack size for AUDIO API generate TASK.
MMAC_AUDIO_TASK_PRIORITY:   Priority for AUDIO API generate TASK.

  The Symbol of MMAC_AUDIO_TASK_STACK_SIZE should have larger than 4096.
*********************************************************************************/
#define MMAC_AUDIO_TASK_STACK_SIZE        (4096)
#define MMAC_AUDIO_TASK_PRIORITY          (30)

/********************************************************************************
Task priorities and stack sizes for the 3 Audio API tasks.
  The stack sizes should be no less than 4096 bytes.
*********************************************************************************/
#define AUDIO_MONITOR_TASK_STACK_SIZE 	  			   (4096)
#define AUDIO_MONITOR_TASK_PRIORITY		  			   (10)

#define AUDIO_REMOTE_EXECUTOR_TASK_STACK_SIZE   	   (4096)
#define AUDIO_REMOTE_EXECUTOR_TASK_PRIORITY			   (10)

#define AUDIO_DECODE_STATUS_MONITOR_TASK_STACK_SIZE    (4096)
#define AUDIO_DECODE_STATUS_MONITOR_TASK_PRIORITY	   (10)



#define MMAC_TRICKAUDIO_NUMCLR_TASK_STACK_SIZE		(4*1024)
#define MMAC_TRICKAUDIO_NUMCLR_TASK_PRIORITY		(30)

/* - - - -  TASK PRIORITIES AND STACK SIZES FOR UC/OS Operating System  - - - - */
#elif MMAC_RTOS_UCOS

/* uC/OS Task priorities for API tasks
   (each task must have a unique priority
    from 0 to 63) */

/* ( RTOS.C uses priority 4 for its timers ) */

/* Main ELU task stack size and priority */
#define	MMAC_ELU_TASK_STACK_SIZE				(4096)
#define	MMAC_ELU_TASK_PRIORITY					(21)
/* Main RECORD task size and priority */
#define MMAC_RECORD_TASK_STACK_SIZE             (4*1024)
#define MMAC_RECORD_TASK_PRIORITY               (15)
/* Main SCARD task size and priority */
#define MMAC_SCARD_TASK_STACK_SIZE              (1024)
#define MMAC_SCARD_TASK_PRIORITY                (42)
#define MMAC_SCARD_PROTOCOL_TASK_STACK_SIZE     (4*1024)
#define MMAC_SCARD_PROTOCOL_TASK_PRIORITY       (25)
/* Main ATAPI task size and priority */
#define MMAC_ATAPI_TASK_STACK_SIZE				(8192)
#define MMAC_ATAPI_TASK_PRIORITY				(14)

/* Main menu task stack size and priority */
#define MMAC_MENU_TASK_STACK_SIZE				(4096)
#define MMAC_MENU_TASK_PRIORITY					(44)

#define	MMAC_PLAYBACK_TASK_STACK_SIZE			(4096)
#define	MMAC_PLAYBACK_TASK_PRIORITY				(20)

#define MMAC_BITBLT_TASK_STACK_SIZE				(2048)
#define MMAC_BITBLT_TASK_PRIORITY				(8)

#define ATA_CALLBACK_TASK_STACK_SIZE			(2048)
#define ATA_CALLBACK_TASK_PRIORITY 	    		(43)

/********************************************************************************
MMAC_RAM_AUDIO_TASK_STACK_SIZE: Stack size for RAM AUDIO API generate TASK.
MMAC_RAM_AUDIO_TASK_PRIORITY:   Priority for RAM AUDIO API generate TASK.

  The Symbol of MMAC_RAM_AUDIO_TASK_STACK_SIZE should have larger than 4096.
*********************************************************************************/
#define MMAC_RAM_AUDIO_TASK_STACK_SIZE        (4096)
#define MMAC_RAM_AUDIO_TASK_PRIORITY          (19)

/********************************************************************************
Task priorities and stack sizes for the 3 Audio API tasks.
  The stack sizes should be no less than 4096 bytes.
*********************************************************************************/
#define AUDIO_MONITOR_TASK_STACK_SIZE 	  			   (4096)
#define AUDIO_MONITOR_TASK_PRIORITY		  			   (5)

#define AUDIO_REMOTE_EXECUTOR_TASK_STACK_SIZE   	   (4096)
#define AUDIO_REMOTE_EXECUTOR_TASK_PRIORITY			   (6)

#define AUDIO_DECODE_STATUS_MONITOR_TASK_STACK_SIZE    (4096)
#define AUDIO_DECODE_STATUS_MONITOR_TASK_PRIORITY	   (7)

#define MMAC_TRICKAUDIO_NUMCLR_TASK_STACK_SIZE		(2048)
#define MMAC_TRICKAUDIO_NUMCLR_TASK_PRIORITY		(8)

/* - - - -  TASK PRIORITIES AND STACK SIZES FOR Intent Operating System  - - - -*/
#elif MMAC_RTOS_INTENT

/* Main ELU task stack size and priority */
#define	MMAC_ELU_TASK_STACK_SIZE				(4096)
#define	MMAC_ELU_TASK_PRIORITY					(80)
/* Main RECORD task size and priority */
#define MMAC_RECORD_TASK_STACK_SIZE             (4*1024)
#define MMAC_RECORD_TASK_PRIORITY               (15)
/* Main SCARD task size and priority */
#define MMAC_SCARD_TASK_STACK_SIZE              (1024)
#define MMAC_SCARD_TASK_PRIORITY                (50)
#define MMAC_SCARD_PROTOCOL_TASK_STACK_SIZE     (4*1024)
#define MMAC_SCARD_PROTOCOL_TASK_PRIORITY       (80)
/* Main ATAPI task size and priority */
#define MMAC_ATAPI_TASK_STACK_SIZE				(8192)
#define MMAC_ATAPI_TASK_PRIORITY				(14)

/* Main menu task stack size and priority */
#define MMAC_MENU_TASK_STACK_SIZE				(4096)
#define MMAC_MENU_TASK_PRIORITY					(200)

#define	MMAC_PLAYBACK_TASK_STACK_SIZE			(4096)
#define	MMAC_PLAYBACK_TASK_PRIORITY				(80)

#define  MMAC_BITBLT_TASK_STACK_SIZE			(512)
#define  MMAC_BITBLT_TASK_PRIORITY				(16)

#define ATA_CALLBACK_TASK_STACK_SIZE			(400)
#define ATA_CALLBACK_TASK_PRIORITY 	    		(220)

/********************************************************************************
MMAC_RAM_AUDIO_TASK_STACK_SIZE: Stack size for RAM AUDIO API generate TASK.
MMAC_RAM_AUDIO_TASK_PRIORITY:   Priority for RAM AUDIO API generate TASK.

  The Symbol of MMAC_RAM_AUDIO_TASK_STACK_SIZE should have larger than 4096.
*********************************************************************************/
#define MMAC_RAM_AUDIO_TASK_STACK_SIZE        (4096)
#define MMAC_RAM_AUDIO_TASK_PRIORITY          (100)

/********************************************************************************
MMAC_AUDIO_TASK_STACK_SIZE: Stack size for AUDIO API generate TASK.
MMAC_AUDIO_TASK_PRIORITY:   Priority for AUDIO API generate TASK.

  The Symbol of MMAC_AUDIO_TASK_STACK_SIZE should have larger than 4096.
*********************************************************************************/
#define MMAC_AUDIO_TASK_STACK_SIZE        (4096)
#define MMAC_AUDIO_TASK_PRIORITY          (100)

/********************************************************************************
Task priorities and stack sizes for the 3 Audio API tasks.
  The stack sizes should be no less than 4096 bytes.
*********************************************************************************/
#define AUDIO_MONITOR_TASK_STACK_SIZE 	  			   (4096)
#define AUDIO_MONITOR_TASK_PRIORITY		  			   (100)

#define AUDIO_REMOTE_EXECUTOR_TASK_STACK_SIZE   	   (4096)
#define AUDIO_REMOTE_EXECUTOR_TASK_PRIORITY			   (100)

#define AUDIO_DECODE_STATUS_MONITOR_TASK_STACK_SIZE    (4096)
#define AUDIO_DECODE_STATUS_MONITOR_TASK_PRIORITY	   (100)

#define MMAC_TRICKAUDIO_NUMCLR_TASK_STACK_SIZE		(2048)
#define MMAC_TRICKAUDIO_NUMCLR_TASK_PRIORITY		(100)

#endif


/****************************************************************/
/*								*/
/*			MMAC RTOS SETUP				*/
/*								*/
/****************************************************************/
#if MMAC_RTOS_USED

/* Set this to allow maximum size needed for RTOS objects */
#define MMAC_RTOS_INTERNAL_POOL	(100 * 1024)


#define MMAC_RTOS_MSEC_PER_TICK					(10)
#define MMAC_RTOS_MSEC_TO_TICKS(msec)				((msec / MMAC_RTOS_MSEC_PER_TICK) + 1)
#define MMAC_RTOS_MAX_QUEUES 					(46)
#define MMAC_RTOS_MAX_SEMAPHORES				(200)
#define MMAC_RTOS_SYSTEM_HEAP_MIN_ALLOCATION			(16)    		
#define MMAC_RTOS_SUSPEND_TYPE 					(NU_PRIORITY)  
#define MMAC_RTOS_MEMORY_BLOCKING				(NU_NO_SUSPEND)

#define MMAC_RTOS_MAX_TASKS					(90)
#define MMAC_RTOS_MAX_TIMESLICE_TICKS			   1		/* Nucleus scheduling parameter */

#define MMAC_RTOS_USE_SEMAPHORE_PROTECTION_FOR_TASKINFO		(MMAC_NO)


#endif
/****************************************************************/
/*								*/
/*			MMAC AUDIO SETUP			*/
/*								*/
/****************************************************************/
#if MMAC_AUDIO_USED 
/*******************************************************************************
* MMAC_AUDIO_SUPPORT_ES2: this symbol enabled the C source for ES2.0
* Following symbol may deleted at End of July in 2001 year.
*******************************************************************************/
#define MMAC_AUDIO_SUPPORT_ES2   (1)

/*******************************************************************************
* MMAC_AUDIO_MP3_AVAILABLE: When user has lisence of MP3, this symbol should be 1
* MMAC_AUDIO_AC3_AVAILABLE: When user has lisence of AC3, this symbol should be 1
*******************************************************************************/
#define MMAC_AUDIO_MP3_AVAILABLE   (0)
#define MMAC_AUDIO_AC3_AVAILABLE   (1)

/********************************************************************************
MMAC_AUDIO_PARAMETER_CHECKING: When user want to use assert code of AUDIO.
  The Symbol of MMAC_DEBUG_LOG_SIZE should have larger than 400 when enable
  AUDIO assert code.
********************************************************************************/
#define MMAC_AUDIO_PARAMETER_CHECKING    (MMAC_YES)

/*********************************************************************************
MMAC_AUDIO_HISR_STACK_SIZE: Stack size for AUDIO API generate HISR object.
*********************************************************************************/
#define MMAC_AUDIO_HISR_STACK_SIZE        (1024)

/*********************************************************************************
Default Audio Hardware Configuration
This setting is depend on SCLK. The SCLK has various 
*********************************************************************************/
#define MMAC_AUDIO_DEFAULT_SICTRL_CLOCK      (10)
#define MMAC_AUDIO_DEFAULT_ESICTRL_CLOCK     (9)
#ifdef AMSTRAD_X180
#define MMAC_AUDIO_DEFAULT_ESICTRL_BITWIDTH  (EMMA_BIOS_AUDIO_BITWIDTH16) //MIKE: 16 (24)
#define MMAC_AUDIO_DEFAULT_ESICTRL_BITCLOCK  (EMMA_BIOS_AUDIO_BITRATE_CLK32) //MIKE: 32 (64)
#define MMAC_AUDIO_DEFAULT_ESICTRL_STUFFMODE (EMMA_BIOS_AUDIO_STUFFAHEAD) //MIKE: (EMMA_BIOS_AUDIO_STUFFBACKWARD)
#else
#define MMAC_AUDIO_DEFAULT_ESICTRL_BITWIDTH  (EMMA_BIOS_AUDIO_BITWIDTH16)
#define MMAC_AUDIO_DEFAULT_ESICTRL_BITCLOCK  (EMMA_BIOS_AUDIO_BITRATE_CLK32)
#define MMAC_AUDIO_DEFAULT_ESICTRL_STUFFMODE (EMMA_BIOS_AUDIO_STUFFBACKWARD)
#endif


/**********************************************************************************
Default Audio Firmware Configuration
**********************************************************************************/
#define MMAC_AUDIO_DEFAULT_FIRMWARE_AC3DOWNMIX_TYPE  (MMAC_AUDIO_AC3DMIX_LTRT)
//#define MMAC_AUDIO_DEFAULT_FIRMWARE_OUTPUT_CONFIG    (MMAC_AUDIO_OUTCONFIG_LCRSLSR)
#define MMAC_AUDIO_DEFAULT_FIRMWARE_OUTPUT_CONFIG    (MMAC_AUDIO_OUTCONFIG_LTRT)
#define MMAC_AUDIO_DEFAULT_FIRMWARE_LPCM_CONFIG      (MMAC_AUDIO_LPCM_6CH)
#define MMAC_AUDIO_DEFAULT_FIRMWARE_AC3_KMODE        (MMAC_AUDIO_AC3_2_0_PLAY)
#define MMAC_AUDIO_DEFAULT_FIRMWARE_AC3_WVOCAL       (MMAC_AUDIO_AC3_TWO_VOCAL)
#define MMAC_AUDIO_DEFAULT_FIRMWARE_AC3_SLDELAY      (0)
#define MMAC_AUDIO_DEFAULT_FIRMWARE_AC3_SRDELAY      (0)
#define MMAC_AUDIO_DEFAULT_FIRMWARE_AC3_CDELAY       (0)
#define MMAC_AUDIO_DEFAULT_FIRMWARE_AC3_DYNCOMPMODE  (MMAC_AUDIO_AC3_DYNCOMP_LINE)
#define MMAC_AUDIO_DEFAULT_FIRMWARE_AC3_DYNCOMPCUT   (0x40)
#define MMAC_AUDIO_DEFAULT_FIRMWARE_AC3_DYNCOMPBST   (0x40)
#define MMAC_AUDIO_DEFAULT_FIRMWARE_SYNC_STC_PERIOD  (MMAC_AUDIO_SYNCPCR_90K)
#define MMAC_AUDIO_DEFAULT_FIRMWARE_MPEG_AMP         (MMAC_AUDIO_MPEG_AMP6DB)

#define MMAC_AUDIO_DEFAULT_HARDWARE_PCM_STUFFING     (MMAC_AUDIO_STUFFBACKWARD)
/********************************************************************************
MMAC_AUDIO_USE_1ST_STC_ONLY: 
MMAC_YES... The AUDIO API uses the TTSD_1ST_STC register to take synchronization 
            for AudioDMA Channel0 and AudioDMA Channel1.
MMAC_NO ... The AUDIO API uses the TTSD_1ST_STC register to take synchronization
            for AudioDMA Channel0.
            The AUDIO API uses the TTSD_2ND_STC register to take synchronization
            for AudioDMA Channel1. 
********************************************************************************/
#define MMAC_AUDIO_USE_1ST_STC_ONLY      (MMAC_NO)


/********************************************************************************
To configure the muting operation when MMAC_AUDIO_Mute() called.
	MMAC_YES... All audio output including tone and PCM sample are muted .
	MMAC_NO.... Only Decoded audio is muted. (Default)
********************************************************************************/
#define MMAC_AUDIO_ATTENUATOR_OF_ALL_CONTROLED_BY_MUTE	(MMAC_NO)

/**********************************************************************************
Set MMAC_TRUE to support LL,RR,L+R output for stereo stream.
If set to MMAC_NO (default) then fixing the problem in pass through coded audio to the 
SPDIF output when there are few amounts of coded-data of ABUF.
**********************************************************************************/
#define MMAC_AUDIO_SUPPORT_MONO_FOR_STEREO_STREAM       (MMAC_NO)
#endif

/****************************************************************/
/*								*/
/*			MMAC RAM AUDIO SETUP			*/
/*								*/
/****************************************************************/
#if MMAC_RAM_AUDIO_USED
/********************************************************************************
MMAC_RAM_AUDIO_PARAMETER_CHECKING: When user want to use assert code of RAM AUDIO.
  The Symbol of MMAC_DEBUG_LOG_SIZE should have larger than 400 when enable
  RAM AUDIO assert code.
********************************************************************************/
#define MMAC_RAM_AUDIO_PARAMETER_CHECKING    (MMAC_YES)

/*********************************************************************************
MMAC_RAM_AUDIO_HISR_STACK_SIZE: Stack size for RAM AUDIO API generate HISR object.
*********************************************************************************/
#define MMAC_RAM_AUDIO_HISR_STACK_SIZE        (1024)

#endif

/****************************************************************/
/*								*/
/*			MMAC BITBLT SETUP			*/
/*								*/
/****************************************************************/
#ifdef MMAC_BITBLT_USED 
#define MMAC_BITBLT_PARAMETER_CHECKING          (MMAC_YES)

#define  MMAC_BITBLT_MAX_QUEUE_LENGTH				(8)
#define  MMAC_BITBLT_TIMEOUT					(1000)

#endif
/****************************************************************/
/*								*/
/*			MMAC BOOT SETUP				*/
/*								*/
/****************************************************************/
#if MMAC_BOOT_DEBUG
#define MMAC_BOOT_DEBUG_PORT	(DSI_PORT_1)
#endif

/****************************************************************/
/*								*/
/*			MMAC 1284 SETUP				*/
/*								*/
/****************************************************************/
#if MMAC_1284_USED

#define MMAC_1284_PARAMETER_CHECKING		(MMAC_YES)

/* Define the length of the 1284 Pulse Widths */
/* 0x00 short pulse, 0xFF long pulse */
#define MMAC_1284_PWR_DEFAULT             	(0x1F)

/* Define block size for transfers */
#define MMAC_1284_DMA_BLOCK_SIZE 		(8)

/* Define the wait time for the 1284 access control semaphore */
/* Default to wait for ever */
#define MMAC_1284_ACCESS_CONTROL_WAIT_TIME 	(MMAC_RTOS_MAX_TIMEOUT)

/* Define the read and write timeout defaults */
#define MMAC_1284_DEFAULT_READ_TIMEOUT 		(MMAC_RTOS_MAX_TIMEOUT)
#define MMAC_1284_DEFAULT_WRITE_TIMEOUT 	(MMAC_RTOS_MAX_TIMEOUT)

#endif

/****************************************************************/
/*																*/
/*			MMAC ATA SETUP										*/
/*																*/
/****************************************************************/
#if MMAC_ATA_USED 

/* HDD HISR stack size - 1k stack should be ok.                 */
#define MMAC_ATA_HISR_STACK_SIZE			(1024)	  

/* Define the wait time for the HDD access semaphores */
/* Default to wait for ever */
#define MMAC_ATA_SEMAPHORE_TIMEOUT		(MMAC_RTOS_MAX_TIMEOUT)

#define MMAC_ATA_MAXBYTESPERTRANSFER 	(0x20000)

/* Flag used to enable/disable subsystem parameter/flag checks - */
/* disabling these checks means smaller, faster code, but should */
/* only be done after development/testing has been completed...  */
#define MMAC_ATA_PARAMETER_CHECKING		(MMAC_YES)

/* Flag used to turn on/off ATA module debug information...      */
#define MMAC_ATA_DEBUG_ENABLE       	(MMAC_NO)

#endif

/****************************************************************/
/*								*/
/*			MMAC ATAPI SETUP										*/
/*																*/
/****************************************************************/
#if MMAC_ATAPI_USED

/* define for the length of time a calling task will be blocked 
	when requesting an ATA/ATAPI command */ 
#define MMAC_ATAPI_ACCESS_TIMEOUT     (0xffff)

/* If a 40way cable is used to connect the ATA/ATAPI device then the 
   following define must be set to (MMAC_YES) 
   For 40 way cables UDMA transfer mode must be limited to UDMA2 as 
   defined in ATAPI spec											*/
#define MMAC_ATAPI_40WAY_CABLE_USED   (MMAC_NO)

/* set to MMAC_YES to let driver configure interface to fastest */
/* compatible mode 												*/
#define MMAC_ATAPI_OPTIMISE_INTERFACE (MMAC_YES)

/* action an IDENTIFY DEVICE command to update IdentifyData -   *
 * each time a MMAC_ATAPI_Control() GET_PARAMS call is made     */
#define MMAC_ATAPI_UPDATE_IDENTIFY_DATA (MMAC_YES)

/* action a REQUEST SENSE command if a packet command fails */
#define MMAC_ATAPI_REQUEST_SENSE_ENABLE (MMAC_NO)
/* default sense data buffer size if the above defined as MMAC_YES */
#define MMAC_ATAPI_REQUEST_SENSE_MAX_DATA (16)

/* defines for blocking timeouts */  
/* duration (mSecs)to block the task waiting for a device interrupt*/
#define MMAC_ATAPI_INTRQ_SEM_TIMEOUT   (800)

/* duration (mSecs) to poll for required status condition before fail */
#define MMAC_ATAPI_STATUS_POLL_TIMEOUT  (100) 

/* delay (mSecs) between Alt Status register reads */
#define MMAC_ATAPI_STATUS_POLL_INTERVAL  (10) 


 /* if a command has failed and the device is left in a BSY state it will not */
 /* accept any new commands.  For some applications it is best to reset the   */
 /* device so that comms can continue. For some applications the host may     */
 /* prefer to control when a reset is actioned                                */   
#define MMAC_ATAPI_RESET_BUSY_DEVICE    (MMAC_YES)
/* Flag used to enable/disable subsystem parameter/flag checks - */
/* disabling these checks means smaller, faster code, but should */
/* only be done after development/testing has been completed...  */
#define MMAC_ATAPI_PARAMETER_CHECKING      (MMAC_YES)

/* Flag used to turn on/off ATAPI module debug information...      */
#define MMAC_ATAPI_DEBUG_ENABLE       	   (MMAC_YES)

/* enables DMA write check for single sector writes */
#define MMAC_ATAPI_CHECK_SINGLE_SECTOR_WRITE	(MMAC_YES)

#endif 


/****************************************************************/
/*																*/
/*			MMAC DEMUX SETUP				*/
/*								*/
/****************************************************************/

#if MMAC_DEMUX_USED
/* disable AV interrupts as this just wastes processing time */
#define MMAC_DEMUX_ENABLE_AV_INTERRUPTS			(MMAC_NO)
/* set default values for other interrupts registers */
#define MMAC_DEMUX_DEVICE_DEFAULT_ZERO_EVENTS_REGISTER_ONE	(0x00100000)
#define MMAC_DEMUX_DEVICE_DEFAULT_ZERO_EVENTS_REGISTER_TWO	(0x00000000)
#define MMAC_DEMUX_DEVICE_DEFAULT_ONE_EVENTS_REGISTER_ONE	(0x00200000)
#define MMAC_DEMUX_DEVICE_DEFAULT_ONE_EVENTS_REGISTER_TWO	(0x00000000)
#define MMAC_DEMUX_DEVICE_DEFAULT_TWO_EVENTS_REGISTER_ONE	(0x00400000)
#define MMAC_DEMUX_DEVICE_DEFAULT_TWO_EVENTS_REGISTER_TWO	(0x00000000)

#define MMAC_DEMUX_MIN_BUFFER_SIZE 			    (8 * 1024)		/* use 12k RAM queues */
#define MMAC_DEMUX_BUFFER_NEARLY_FULL_SIZE	    (4 * 1024)		/* use 4k MAX section length */

#define MMAC_DEMUX_ACCESS_TIMEOUT				(MMAC_RTOS_SUSPEND)

#define MMAC_DEMUX_PARAMETER_CHECKING           (MMAC_YES)
#endif

/****************************************************************/
/*								*/
/*		    MMAC COPYPROTECT SETUP			*/
/*								*/
/****************************************************************/
#if MMAC_COPYPROTECT_USED 

/* Flag used to enable/disable subsystem parameter/flag checks - */
/* disabling these checks means smaller, faster code, but should */
/* only be done after development/testing has been completed...  */
#define MMAC_COPYPROTECT_PARAMETER_CHECKING	(MMAC_YES)

/* Define the wait time for the CopyProtect access semaphore */
/* Default to wait for ever */
#define MMAC_COPYPROTECT_SEMAPHORE_TIMEOUT	(MMAC_RTOS_MAX_TIMEOUT)

#endif

/****************************************************************/
/*																*/
/*			MMAC CSI SETUP										*/
/*																*/
/****************************************************************/
#if MMAC_CSI_USED 

#define MMAC_CSI_PARAMETER_CHECKING			(MMAC_YES)

/* Define the wait time for the CSI access control semaphore */
/* Default to wait for ever */
#define MMAC_CSI_ACCESS_CONTROL_WAIT_TIME  	(MMAC_RTOS_MAX_TIMEOUT)
#define MMAC_CSI_READ_TIMEOUT            	(MMAC_RTOS_MAX_TIMEOUT)
#define MMAC_CSI_WRITE_TIMEOUT           	(MMAC_RTOS_MAX_TIMEOUT)

#endif


/****************************************************************/
/*								*/
/*			MMAC DEBUG SETUP			*/
/*								*/
/****************************************************************/
#if MMAC_DEBUG_USED 

/* Define MAX size of the debug log */
#define MMAC_DEBUG_LOG_SIZE				(1)

/* Define MAX size of debug log entry */
#define MMAC_DEBUG_LOG_ENTRY_MSG_SIZE			(256)

/* The following define enables overriting of log entries */
/* when the log becomes full */
#define MMAC_DEBUG_LOG_OVERWRITE			(MMAC_FALSE)

#ifdef AMSTRAD_X180
#ifdef AMSTRAD_X180_PMON_ON_FUART1
/*Set to 2 when PMON uses FUART1 (Also see Opentvconfig.h)*/
#define MMAC_DEBUG_CHANNEL					(MMAC_UART_2)
#else
#define MMAC_DEBUG_CHANNEL					(MMAC_UART_1)
#endif
#else
#define MMAC_DEBUG_CHANNEL					(MMAC_UART_1)
#endif

#define MMAC_DEBUG_ACCESS_CONTROL_WAIT_TIME 		(MMAC_RTOS_MAX_TIMEOUT)

/* Set up default baudrates for api and dsi drivers */
#define MMAC_DEBUG_DEFAULT_BAUDRATE 			(MMAC_UART_BR_115200)
#define MMAC_DEBUG_DEFAULT_DSI_BAUDRATE 		(DSI_BR_115200)

#endif
/****************************************************************/
/*																*/
/*			MMAC DISP SETUP										*/
/*																*/
/****************************************************************/
#if MMAC_DISP_USED 
#define	MMAC_DISP_PARAMETER_CHECKING	(MMAC_YES)
#define	MMAC_DISP_SEMAPHORE_TIMEOUT		(MMAC_RTOS_MAX_TIMEOUT)
#endif
/****************************************************************/
/*																*/
/*			MMAC SCALER SETUP									*/
/*																*/
/****************************************************************/
#if MMAC_SCALER_USED 
#define	MMAC_SCALER_PARAMETER_CHECKING	(MMAC_YES)
#define	MMAC_SCALER_SEMAPHORE_TIMEOUT	(MMAC_RTOS_MAX_TIMEOUT)
#endif
/****************************************************************/
/*																*/
/*			MMAC DMA SETUP										*/
/*																*/
/****************************************************************/
#if MMAC_DMA_USED 

/* DMA HISR stack size - 1k stack should be ok.                 */
/* Note - The DMA HISR stack space is used by ALL the DMA HISRs */
/*        (there is a HISR for each DMA channel) - as all the   */
/*        HISRs are of the same priority, this should be ok...  */

/* Define the default values for the DMA Channel Priorities...  */
#define MMAC_DMA_DEFAULT_PRI_CHSEL1					(0x046289AB)
#define MMAC_DMA_DEFAULT_PRI_CHSEL2					(0xEC000000)
/* Define the default values for the DMA Channel Wait Limits... */
#define MMAC_DMA_DEFAULT_PRI_WAIT_LIMIT1			(0x00112233)
#define MMAC_DMA_DEFAULT_PRI_WAIT_LIMIT2			(0x44000000)

/* Define the wait time for the DMA access semaphores */
/* Default to wait for ever */
#define MMAC_DMA_SEMAPHORE_TIMEOUT		(MMAC_RTOS_MAX_TIMEOUT)

/* Define the maximum number of DMA List Entries per DMA Channel */
#define MMAC_DMA_MAX_DMA_LIST_ENTRIES          		(10)

/* Define the default burst length for DMA transfers */
#define MMAC_DMA_DEFAULT_BURST_LENGTH				(8)

/* Flag used to enable/disable the audio list dma functionality */
/* for continuous sample play. */
#define	MMAC_DMA_PCM_CONTINUOUS	(MMAC_YES)

/* Flag used to enable/disable subsystem parameter/flag checks - */
/* disabling these checks means smaller, faster code, but should */
/* only be done after development/testing has been completed...  */
#define MMAC_DMA_PARAMETER_CHECKING					(MMAC_YES)

/* Flag used to turn on/off DMA module debug information...      */
#define MMAC_DMA_DEBUG_ENABLE       				(MMAC_NO)

#endif
/****************************************************************/
/*								*/
/*			MMAC DSCRAM SETUP				*/
/*								*/
/****************************************************************/
#if MMAC_DSCRAM_USED 

/* Define to enable parameter checking in the DSCRAM API */
#define	MMAC_DSCRAM_PARAMETER_CHECKING		(MMAC_YES)

#endif
/****************************************************************/
/*								*/
/*			MMAC GPIO SETUP				*/
/*								*/
/****************************************************************/
#if MMAC_GPIO_USED 

/* Define the wait time for the GPIO access semaphore */
/* Default to wait for ever */
#define MMAC_GPIO_SEMAPHORE_TIMEOUT   		(MMAC_RTOS_MAX_TIMEOUT)

/* Flag used to enable/disable subsystem parameter/flag checks - */
/* disabling these checks means smaller, faster code, but should */
/* only be done after development/testing has been completed...  */
#define MMAC_GPIO_PARAMETER_CHECKING		(MMAC_YES)

#endif
/****************************************************************/
/*								*/
/*			MMAC IR SETUP				*/
/*								*/
/****************************************************************/
#if MMAC_IR_USED 

#define MMAC_IR_PARAMETER_CHECKING	        (MMAC_YES)

/* Define which of the Capture/Compare Timers will be used to   */
/* implement the Infra-Red driver  */
#define MMAC_IR_CAPCOM_TIMER				(MMAC_CAPCOM_0)
#define MMAC_IR_RF_CAPCOM_TIMER				(MMAC_CAPCOM_1)

/* Define the default IR FIFO size (in number of key codes)   */
#define MMAC_IR_FIFO_SIZE 					(100)

/* select only one of the supported protocols */
#define MMAC_IR_PROTOCOL_RC_5               (MMAC_YES)
#define MMAC_IR_SYS_ADDR                    (0)

#endif
/****************************************************************/
/*								*/
/*			MMAC MISC SETUP				*/
/*								*/
/****************************************************************/
#if MMAC_MISC_USED 

/* Enable/disable parameter checking */
#define MMAC_MISC_PARAMETER_CHECKING		(MMAC_YES)

#define MMAC_MISC_REBOOT_ON_FATAL_ERROR 	(MMAC_NO)

#endif
/****************************************************************/
/*																*/
/*			MMAC SCARD SETUP									*/
/*																*/
/****************************************************************/
#if MMAC_SCARD_USED 

//DY

/* Define to enable parameter checking in the SCARD API */
#define	MMAC_SCARD_PARAMETER_CHECKING           (MMAC_YES)

/* Define if the scard control drives are via the SCARD_CNTRL API */	
#define MMAC_SCARD_USE_CONTROL_API              (MMAC_NO)

/* Define the wait time for the SCARD access control + completed */
/* semaphores, default to wait for ever */
#define MMAC_SCARD_ACCESS_CONTROL_WAIT_TIME     (MMAC_RTOS_MSEC_TO_TICKS(3000))

/* Defines the size of the receive buffer */
#define MMAC_SCARD_RX_BUFF_LEN                  (1024)

/* The number of msec to sleep for debounce of SCARD switch 	*/    
#define MMAC_SCARD_DEBOUNCE_TIME                (MMAC_RTOS_MSEC_TO_TICKS(5))

/* Define default guard time value */
#define MMAC_SCARD_DEFAULT_WRITE_TIMEOUT        (0xff)
#define MMAC_SCARD_DEFAULT_READ_TIMEOUT         (0x4F)	/*(0x0f)*/
#define MMAC_SCARD_DEFAULT_GUARD_TIME           (0x00) /* ISO/IEC 7816-3 default */
#define MMAC_SCARD_DEFAULT_D1                   (0x01) /* ISO/IEC 7816-3 default */
#define MMAC_SCARD_DEFAULT_F1                   (0x01) /* ISO/IEC 7816-3 default */
#define MMAC_SCARD_DEFAULT_PROTOCOL             (MMAC_SCARD_PROTOCOL_T0)
#define MMAC_SCARD_DEFAULT_PARITY               (MMAC_SCARD_PARITY_AUTO)
#define MMAC_SCARD_DEFAULT_SCARD_TYPE           (MMAC_SCARD_TYPE_12ETU)
#define MMAC_SCARD_DEFAULT_BLOCK_WAIT_TIME      (0x04) /* ISO/IEC 7816-3 default */
#define MMAC_SCARD_DEFAULT_CHARACTER_WAIT_TIME  (0x0D) /* ISO/IEC 7816-3 default */
#define MMAC_SCARD_DEFAULT_WORK_WAIT_TIME       (0x0A) /* ISO/IEC 7816-3 default */
#define MMAC_SCARD_DEFAULT_CLOCK_FREQ           (MMAC_SCARD_CLOCK_INTERNAL_3682KHZ)
//Mike
#if VTS_TESTING
#define MMAC_SCARD_DEFAULT_COMPATIBILITY	(MMAC_SCARD_COMPATIBILITY_ISO7816) 
#else
#define MMAC_SCARD_DEFAULT_COMPATIBILITY		(MMAC_SCARD_COMPATIBILITY_EMV2000)
#endif
/* Enable extended smart card debug 							*/
#define MMAC_SCARD_DEBUG_SERIAL                 (MMAC_NO)


#endif

/****************************************************************/
/*								*/
/*			MMAC UART SETUP				*/
/*								*/
/****************************************************************/
#ifdef MMAC_UART_USED
/* Enable/disable parameter checking */
#define MMAC_UART_PARAMETER_CHECKING	(MMAC_YES)

/* Define size of UART receive buffer */
#define MMAC_UART_RX_BUFF_LEN			(1128)

/* Define default channel behaviour */
#define MMAC_UART_DEFAULT_BAUD_RATE		(MMAC_UART_BR_57600)
#define MMAC_UART_DEFAULT_STOP_BITS		(MMAC_UART_STOP_1)
#define MMAC_UART_DEFAULT_DATA_BITS		(MMAC_UART_DATA_8)
#define MMAC_UART_DEFAULT_PARITY		(MMAC_UART_PARITY_NONE)
#define MMAC_UART_DEFAULT_FLOW			(MMAC_UART_FLOW_OFF)
#define MMAC_UART_DEFAULT_WRITE_TIMEOUT		(MMAC_RTOS_MAX_TIMEOUT)
#define MMAC_UART_DEFAULT_READ_TIMEOUT		(0)	
	
/* Defines for flow control levels, 90% and 10% respectively */
#define MMAC_UART_FLOW_CONTROL_ON_LEVEL		(MMAC_UART_RX_BUFF_LEN - 34)
#define MMAC_UART_FLOW_CONTROL_OFF_LEVEL	((MMAC_UART_RX_BUFF_LEN * 10)/100)
 
/* Define the wait time for the UART access control + completed */
/* semaphores, default to wait for ever */
#define MMAC_UART_ACCESS_CONTROL_WAIT_TIME 	(MMAC_RTOS_MAX_TIMEOUT)

#endif

/****************************************************************/
/*								*/
/*			MMAC IIC SETUP				*/
/*								*/
/****************************************************************/
#if MMAC_IIC_USED 

#define MMAC_IIC_PARAMETER_CHECKING			(MMAC_YES)
/* 
**	If KEEP_PORT_ALIVE is 1 then on Close the IIC lines are left tri-state
**	If not they are pulled low if the lines are not left TRI-State no other 
**	IIC Bus master can access the bus !
*/
#define MMAC_IIC_KEEP_PORT_ALIVE 			(MMAC_YES)

/* Define the wait time for the IIC ack's */
#define MMAC_IIC_DEFAULT_ACK_TIMEOUT			(MMAC_RTOS_MAX_TIMEOUT)

/* Define the wait time for the IIC access control semaphore */
/* Default to wait for ever */
#define MMAC_IIC_ACCESS_CONTROL_WAIT_TIME 		(MMAC_RTOS_MAX_TIMEOUT)

/* Define the default IIC clock speed */
#define MMAC_IIC_DEFAULT_CLOCK_SPEED			(MMAC_IIC_CLOCK_SPEED_76)

/* Maximum slave message data length */
#if MMAC_IIC_SLAVE_MODE_SUPPORT
#define MMAC_IIC_MAX_SLAVE_MSG_SIZE		    	(64)
#endif

/* Define the default value for number of sub address bytes */
#define MMAC_IIC_DEFAULT_NUM_SUB_ADDR_BYTES	 	(MMAC_IIC_ONE_BYTE_ADDRESSING)

#endif
/* select if IIC driver supports slave mode */
#define MMAC_IIC_SLAVE_MODE_SUPPORT			(MMAC_NO)

/****************************************************************/
/*								*/
/*			MMAC CAPCOM SETUP				*/
/*								*/
/****************************************************************/
#if MMAC_CAPCOM_USED

/* Define the wait time for the CAPCOM access control */
/* semaphore, default to wait for ever */
#define MMAC_CAPCOM_ACCESS_CONTROL_WAIT_TIME 	(MMAC_RTOS_MAX_TIMEOUT)

/* Flag used to enable/disable subsystem parameter/flag checks - */
/* disabling these checks means smaller, faster code, but should */
/* only be done after development/testing has been completed...  */
#define	MMAC_CAPCOM_PARAMETER_CHECKING	(MMAC_YES)

#endif

/****************************************************************/
/*								*/
/*			MMAC WATCHDOG SETUP				*/
/*								*/
/****************************************************************/
#if MMAC_WATCHDOG_USED

#define MMAC_WATCHDOG_PARAMETER_CHECKING		(MMAC_YES)

/* Define the wait time for the WATCHDOG access control */
/* semaphore, default to wait for ever */
#define MMAC_WATCHDOG_ACCESS_CONTROL_WAIT_TIME 	(MMAC_RTOS_MAX_TIMEOUT)

#endif

/****************************************************************/
/*								*/
/*			MMAC RTC SETUP				*/
/*								*/
/****************************************************************/
#if MMAC_RTC_USED

#define MMAC_RTC_PARAMETER_CHECKING		(MMAC_YES)

/* Define the wait time for the RTC access control */
/* semaphore, default to wait for ever */
#define MMAC_RTC_ACCESS_CONTROL_WAIT_TIME 	(MMAC_RTOS_MAX_TIMEOUT)

#endif

/****************************************************************/
/*								*/
/*			MMAC ELU SETUP				*/
/*								*/
/****************************************************************/
#if MMAC_ELU_USED

/* if set to MMAC_YES, the SRU buffers are aloocated fromt he linker file. Need to add section .eluBuffers 
 * to linker file (NOTE: - section needs to be in non-cache, and aligned to 64Kbyte address
 */
#define USE_DEDICATED_LINKER_SEGMENT_FOR_ELU_BUFFERS	MMAC_YES

/* Define the size of the ELU event log buffers */
#define MMAC_ELU_BUFFER_SIZE 		(0x10000)

/* Define the size of the ELU interrupt message queue */
#define	MMAC_ELU_QUEUE_SIZE		(32)

/* Define to enable parameter checking in the ELU API */
#define	MMAC_ELU_PARAMETER_CHECKING	(MMAC_YES)

/* Define mechanism to activate tick event recovery */
#define MMAC_ELU_TICKEVENT_RECOVERY			(MMAC_YES)

/* Define to enable debug ouput related to tick event */
#define MMAC_ELU_TICKEVENT_DEBUG	(MMAC_NO)

/* define to enable general debug output from the ELU API */
#define MMAC_ELU_DEBUG_ENABLE		(MMAC_NO)

/* define to include the block notify ECMs function */
#define	MMAC_BLOCK_NOTIFY_ECMS		(MMAC_YES)

#endif

/****************************************************************/
/*																*/
/*			MMAC JPEG SETUP										*/
/*																*/
/****************************************************************/
#if MMAC_JPEG_USED 
#define	MMAC_JPEG_PARAMETER_CHECKING		(MMAC_YES)
#endif
/****************************************************************/
/*								*/
/*			MMAC RECORD SETUP				*/
/*								*/
/****************************************************************/
#if MMAC_RECORD_USED

/* if set to MMAC_YES, the SRU buffers are aloocated fromt he linker file. Need to add sections .recordBufferA 
 * and .recordBufferB to linker file (NOTE: - both sections need to be in non-cache, and aligned to 64Kbyte address
 */
#define USE_DEDICATED_LINKER_SEGMENT_FOR_SRU_BUFFERS	MMAC_YES
/* Define the size of the SRU buffers */
#define MMAC_RECORD_BUFFER_SEGMENT		((UI32)0x0002f000)

#define MMAC_RECORD_BUFFER_SIZE			((UI32)(4 * MMAC_RECORD_BUFFER_SEGMENT))

/* divisable by 512 smallest HDD write, 
                188 packet size,
                and will sit on cluster boundary */

/* Define to enable parameter checking in the record API */
#define	MMAC_RECORD_PARAMETER_CHECKING	(MMAC_YES)

/* define to enable debug output from the record API */
#define MMAC_RECORD_DEBUG_ENABLE		(MMAC_NO)

#endif

/****************************************************************/
/*																*/
/*			MMAC PLAYBACK SETUP									*/
/*																*/
/****************************************************************/
#if (MMAC_PLAYBACK_USED==MMAC_YES)

/* Define the size of individual segments in the playback buffer this should always be a
	multiple of the TS packet size! */
#define MMAC_PLAYBACK_BUFFER_SEGMENT_SIZE			(0x0005e000)  /* 188 * 512 * 5 */
/* Define the number of individual segments in the playback buffer */
#define MMAC_PLAYBACK_BUFFER_NUMBER_SEGMENTS		(4)
/* specify if the buffer will be allocated by the playback api from
    the RTOS heap */
#define MMAC_PLAYBACK_BUFFER_ALLOCATE_INTERNAL      (MMAC_YES)
/* Specify how many segment should be kept full during playback, 
	if this level cannot be maintained application will be notified 
	with MMAC_PLAYBACK_SOURCE_DATA_RATE_TOO_LOW */
#define MMAC_PLAYBACK_NEARLY_EMPTY_LEVEL			(1)
/* Define the memry alignment of individual segments in the playback buffer */
#define MMAC_PLAYBACK_BUFFER_SEGMENT_ALIGNMENT		(8)					/* this is reqiured by ATA DMA */
 /* define to specify if playback buffers go into cached or non-cached mem */
#define MMAC_PLAYBACK_BUFFER_IN_CACHED_MEMORY		(MMAC_NO)			   
/* specify if the playback API should always attempt to play full packets */
#define MMAC_PLAYBACK_TS_PACKET_MODE				(MMAC_NO)
/* if MMAC_PLAYBACK_TS_PACKET_MODE is enabled add extra defines */
#if (MMAC_PLAYBACK_TS_PACKET_MODE==MMAC_YES)
	/* the following define allows to specify how many consecutive 
		sync bytes need to be found to re-establish sync.  */
	#define MMAC_PLAYBACK_SYNC_LOCK_NUMBER				(2)
	/* specify how many bytes to search for new synck before giving up and 
		reporting packet sync error to application */
	#define MMAC_PLAYBACK_MAX_SYNC_SEARCH_LENGTH		(0x800)	/* a bit more than 10 packets */
#endif
/* specify the maximum output rate of the PBU - in KHz
	1000 KHz is equivalent to 1 MByte/sec */
#define MMAC_PLAYBACK_MAX_OUTPUT_RATE_KHZ				(12000)

/* Define to enable parameter checking in the playback API */
#define	MMAC_PLAYBACK_PARAMETER_CHECKING		(MMAC_YES)

#endif
/****************************************************************/
/*																*/
/*			MMAC TIMECODE SETUP										*/
/*																*/
/****************************************************************/
#if MMAC_TIMECODE_USED 
#define	MMAC_TIMECODE_PARAMETER_CHECKING	(MMAC_YES)
#endif
/****************************************************************/
/*																*/
/*			MMAC CURSOR SETUP									*/
/*																*/
/****************************************************************/
#if MMAC_CURSOR_USED 
#define	MMAC_CURSOR_PARAMETER_CHECKING		(MMAC_YES)
#define	MMAC_CURSOR_SEMAPHORE_TIMEOUT		(0)
#define	MMAC_CURSOR_MAX_NUMBER_OF_CURSORS	(20)
#endif
/****************************************************************/
/*																*/
/*			MMAC OSD SETUP										*/
/*																*/
/****************************************************************/
#if MMAC_OSD_USED 
#define	MMAC_OSD_PARAMETER_CHECKING	(MMAC_YES)
#define	MMAC_OSD_OVERLAP_CHECKING	(MMAC_NO)
#define	MMAC_OSD_VIRTUAL_PLANE		(MMAC_NO)
#define	MMAC_OSD_SEMAPHORE_TIMEOUT	(0)
#define	 MMAC_OSD_SOFTWARE_BLIT_USED	(MMAC_NO)
#define	 MMAC_OSD_SOFTWARE_BLIT_MAX_WIDTH	 (64)
#define	 MMAC_OSD_SOFTWARE_BLIT_MAX_HEIGHT	 (64)
#endif
/****************************************************************/
/*																*/
/*			MMAC PAS SETUP										*/
/*																*/
/****************************************************************/
#if MMAC_PAS_USED 
#define	MMAC_PAS_PARAMETER_CHECKING	(MMAC_YES)
#define	MMAC_PAS_SEMAPHORE_TIMEOUT	(MMAC_RTOS_MAX_TIMEOUT)
#define	MMAC_PAS_SCL1_LBUFSTART	0
#define	MMAC_PAS_SCL1_LBUFSIZE	170
#define	MMAC_PAS_SCL2_LBUFSTART	171
#define	MMAC_PAS_SCL2_LBUFSIZE	170
#define	MMAC_PAS_SCL3_LBUFSTART	342
#define	MMAC_PAS_SCL3_LBUFSIZE	169
#endif
/****************************************************************/
/*																*/
/*			MMAC VIDEO SETUP									*/
/*																*/
/****************************************************************/
#if MMAC_VIDEO_USED 
#define	MMAC_VIDEO_PARAMETER_CHECKING	(MMAC_YES)

#define	MMAC_VIDEO_SCALING_AFTER_STOP	(MMAC_NO)

#define MMAC_VIDEO_DISABLE_SQUARE_PIXEL_ASPECT_RATIO (MMAC_YES)

#define	MMAC_VIDEO_FRAME_FILTER_USED_FOR_PROGRESSIVE_SEQUENCE	(MMAC_NO)
#define	MMAC_VIDEO_FRAME_NTSC	(30)
#define	MMAC_VIDEO_FRAME_PAL	(25)
#define	MMAC_VIDEO_CLK			(45000)

#define	MMAC_VIDEO_MAX_JITTER_NTSC_1ST		((MMAC_VIDEO_CLK / MMAC_VIDEO_FRAME_NTSC) * 1)
#define	MMAC_VIDEO_MAX_JITTER_NTSC			((MMAC_VIDEO_CLK / MMAC_VIDEO_FRAME_NTSC) * 1)

#define	MMAC_VIDEO_MIN_JITTER_NTSC_1ST		(0 - ((MMAC_VIDEO_CLK / MMAC_VIDEO_FRAME_NTSC) * 1))
#define	MMAC_VIDEO_MIN_JITTER_NTSC			(0 - ((MMAC_VIDEO_CLK / MMAC_VIDEO_FRAME_NTSC) * 1))

#define	MMAC_VIDEO_MAX_JITTER_PAL_1ST		((MMAC_VIDEO_CLK / MMAC_VIDEO_FRAME_PAL) * 1)
#define	MMAC_VIDEO_MAX_JITTER_PAL			((MMAC_VIDEO_CLK / MMAC_VIDEO_FRAME_PAL) * 1)

#define	MMAC_VIDEO_MIN_JITTER_PAL_1ST		(0 - ((MMAC_VIDEO_CLK / MMAC_VIDEO_FRAME_PAL) * 1))
#define	MMAC_VIDEO_MIN_JITTER_PAL			(0 - ((MMAC_VIDEO_CLK / MMAC_VIDEO_FRAME_PAL) * 1))

#define	MMAC_VIDEO_SYNC_DELAY_OFFSET_NTSC	(0)
#define	MMAC_VIDEO_SYNC_DELAY_OFFSET_PAL	(0)

#define	MMAC_VIDEO_NTSC_ONLY				(MMAC_NO)
#define	MMAC_VIDEO_VERTICAL_PANSCAN			(MMAC_NO)
#endif
/****************************************************************/
/*																*/
/*			MMAC RAM_VIDEO SETUP								*/
/*																*/
/****************************************************************/
#if MMAC_RAM_VIDEO_USED 
#define	MMAC_RAM_VIDEO_PARAMETER_CHECKING	(MMAC_YES)
#endif
/****************************************************************/
/*																*/
/*			MMAC TELETEXT SETUP									*/
/*																*/
/****************************************************************/
#if MMAC_TELETEXT_USED 
#define	MMAC_TELETEXT_PARAMETER_CHECKING		(MMAC_YES)
#endif
/****************************************************************/
/*																*/
/*			MMAC VIDENC SETUP									*/
/*																*/
/****************************************************************/
#if (MMAC_VIDENC_USED == MMAC_YES)
#define	MMAC_VIDENC_PARAMETER_CHECKING	(MMAC_YES)
#define	MMAC_VIDENC_DEBUG	(MMAC_YES)

#define MMAC_VIDENC_SEMAPHORE_TIMEOUT	(MMAC_RTOS_SUSPEND)

#define	MMAC_VIDENC_TELETEXT_RST6N_DELAY	(0)				/* RST6_N Delay Control */
#define	MMAC_VIDENC_ESYNC_MODE				(MMAC_FALSE)	/* External sync mode
																MMAC_FALSE	: Normal mode
																MMAC_TRUE	: Extrenal Sync */
#define	MMAC_VIDENC_ESYNC_AUTO_SYNC			(MMAC_FALSE)	/* Automatically turns sync input ON/OFF by hardware 
																if there is no external sync.
																	MMAC_FALSE: OFF
																	MMAC_TRUE: ON */
#define	MMAC_VIDENC_ESYNC_POL				(MMAC_VIDENC_ESYNC_POLARITY_NEGATIVE)	/* Polarity to detect external sync.
																						MMAC_VIDENC_ESYNC_POLARITY_NEGATIVE: Negedge
																						MMAC_VIDENC_ESYNC_POLARITY_POSITIVE: Posedge */
#define	MMAC_VIDENC_ESYNC_VMSK				(MMAC_FALSE)							/* Masks the external Vsync. When 
																						MMAC_VIDENC_ESYNC_AUTO_SYNC is MMAC_TRUE, 
																						Vsync can be self-generated.*/
#define	MMAC_VIDENC_ESYNC_HMSK				(MMAC_FALSE)							/* Masks the external Hsync. When 
																							MMAC_VIDENC_ESYNC_AUTO_SYNC is MMAC_TRUE, 
																							Vsync can be self-generated.*/
#define	MMAC_VIDENC_ESYNC_VS_NOISE_ELIMINATION1	(0)	/* External Vsync noise elimination setting value when MMAC_VIDENC_ESYNC_POL is 0. */
#define	MMAC_VIDENC_ESYNC_VS_NOISE_ELIMINATION2	(0)	/* External Vsync noise elimination setting value when MMAC_VIDENC_ESYNC_POL is 1. */
#define	MMAC_VIDENC_ESYNC_HS_NOISE_ELIMINATION1	(0)	/* External Hsync noise elimination setting value when MMAC_VIDENC_ESYNC_POL is 0. */
#define	MMAC_VIDENC_ESYNC_HS_NOISE_ELIMINATION2	(0)	/* External Hsync noise elimination setting value when MMAC_VIDENC_ESYNC_POL is 1. */
#define	MMAC_VIDENC_ESYNC_VS_WINDOW_START		(0)	/* External Vsync normal window period start setting value. */
#define	MMAC_VIDENC_ESYNC_VS_WINDOW_END			(0)	/* External Vsync normal window period end setting value. */
#define	MMAC_VIDENC_ESYNC_HS_WINDOW_START		(0)	/* External Hsync normal window period start setting value. */
#define	MMAC_VIDENC_ESYNC_HS_WINDOW_END			(0)	/* External Hsync normal window period end setting value. */
#define	MMAC_VIDENC_ESYNC_VS_AUTO_WINDOW_START	(0)	/* Start setting value of window period during external Vsync automatic sync insertion. */
#define	MMAC_VIDENC_ESYNC_VS_AUTO_WINDOW_END	(0)	/* End setting value of window period during external Vsync automatic sync insertion. */
#define	MMAC_VIDENC_ESYNC_HS_AUTO_WINDOW_START	(0)	/* Start setting value of window period during external Hsync automatic sync insertion. */
#define	MMAC_VIDENC_ESYNC_HS_AUTO_WINDOW_END	(0)	/* End setting value of window period during external Hsync automatic sync insertion. */

#define MMAC_VIDENC_FID_SEL			(MMAC_VIDENC_FIELD_1ST)	/* Field setting parameter when the margin subtracted Vsync from Hsync is more than threshold */
#define	MMAC_VIDENC_ESYNC_FID_TH	(0)	/* H,Vsync phase differential threshold value for field detection */
#define	MMAC_VIDENC_ESYNC_FID_DET_MODE	(MMAC_VIDENC_ESYNC_FIELD_DETECTION_AUTO) /* Field detection setting.
																						MMAC_VIDENC_ESYNC_FIELD_DETECTION_AUTO: 
																							Automatic detection by hardware.
																						MMAC_VIDENC_ESYNC_FIELD_DETECTION_CPU: 
																							CPU detection.
																						MMAC_VIDENC_ESYNC_FIELD_DETECTION_INT: 
																							interrupt generated when score 
																							threshold value after automatic 
																							detection by hardware is greater 
																							than the automatically detected value. */
#define	MMAC_VIDENC_ESYNC_NEXT_FIELD	(MMAC_VIDENC_FIELD_1ST)	/* When MMAC_VIDENC_ESYNC_FIELD_DET_MODE is Åg01Åh, 
																	the next field  is set directly from the CPU.
																		MMAC_VIDENC_ESYNC_FIELD_1ST: 1st field
																		MMAC_VIDENC_ESYNC_FIELD_2ND: 2nd field */
#define	MMAC_VIDENC_ESYNC_FID_DET_PRIORITY	(MMAC_VIDENC_ESYNC_FIELD_DETECTION_INTERLACE)	/* Sets the priority order of interlace mode 
																								and progressive mode when the field is 
																								automatically detected by hardware.
																			MMAC_VIDENC_ESYNC_FIELD_DETECTION_INTERLACE: Interlace mode
																			MMAC_VIDENC_ESYNC_FIELD_DETECTION_PROGRESSIVE: Progressive mode */
#define	MMAC_VIDENC_ESYNC_FID_DET_SCORE	(0)	/* This is valid when MMAC_VIDENC_ESYNC_FID_DET_MODE is 
												MMAC_VIDENC_ESYNC_FIELD_DETECTION_INT. If the value 
												is less than this score threshold value, an interrupt 
												is issued to the CPU, wichi then determines next field. */
#define	MMAC_VIDENC_ESYNC_HISTORY_REF	(MMAC_VIDENC_ESYNC_HISTORY_REFERENCE_NONE)	/* The number of reference stages of the History_table */

#define	MMAC_VIDENC_SUBCARRIER_EARLY_PHASE_CTRL	(MMAC_FALSE)	/* Colour SubcarrierÅfs early phase control.
																	MMAC_FALSE: OFF
																	MMAC_TRUE: ON */
#define	MMAC_VIDENC_SUCCARRIER_PHASE_RESET_VALUE	(MMAC_VIDENC_SUBCARRIER_PHASE_RESET_NONE)	/* Colour SubcarrierÅfs phase reset control.
																									MMAC_VIDENC_SUBCARRIER_PHASE_RESET_NONE: none
																									MMAC_VIDENC_SUBCARRIER_PHASE_RESET_8FIELD: 8 field reset
																									MMAC_VIDENC_SUBCARRIER_PHASE_RESET_4FIELD: 4 field reset */
#define	MMAC_VIDENC_SIGNAL_YNOTCH_FILTER	(MMAC_FALSE)	/* Y notch filter ON/OFF.
																MMAC_FALSE: OFF
																MMAC_TURE: ON */
#define	MMAC_VIDENC_SIGNAL_Y_UPSAMPLING	(MMAC_VIDENC_SIGNAL_Y_UPSAMPLING_FILTER4)	/* Input Y data up_sampling filter control 
																								coefficient.	Yes	No */
#define	MMAC_VIDENC_SIGNAL_C_LPF_3375	(MMAC_TRUE)	/* C low pass filter ON/OFF.
														MMAC_FALSE: OFF
														MMAC_TURE: ON */
#define	MMAC_VIDENC_SIGNAL_C_LPF_16875	(MMAC_TRUE)	/* C low pass filter ON/OFF.
														MMAC_FALSE: OFF
														MMAC_TURE: ON */
#define	MMAC_VIDENC_SIGNAL_PIXEL_SIZE_CTRL	(MMAC_VIDENC_SIGNAL_PIXEL_711_702)	/* Pixel size control.
																					MMAC_VIDENC_SIGNAL_PIXEL_711_702: 711(NTSC), 702(PAL)
																					MMAC_VIDENC_SIGNAL_PIXEL_720: 720(all)	No	Yes */
#define	MMAC_VIDENC_SIGNAL_TIP_LVL_YC_PAL		(21)	/* Supply SYNC tip level for YC. (PAL) */
#define	MMAC_VIDENC_SIGNAL_TIP_LVL_YC_NTSC		(37)	/* Supply SYNC tip level for YC. (NTSC) */

#endif
/****************************************************************/
/*								*/
/*			MMAC TIMER SETUP				*/
/*								*/
/****************************************************************/
#if MMAC_TIMER_USED

#define MMAC_INTENT_USES_TIMER_1_HARDWARE		(MMAC_NO)
/* Define the wait time for the TIMER access control */
/* semaphore, default to wait for ever */
#define MMAC_TIMER_ACCESS_CONTROL_WAIT_TIME 	(MMAC_RTOS_MAX_TIMEOUT)
#define	MMAC_TIMER_PARAMETER_CHECKING			(MMAC_YES)

#endif

/****************************************************************/
/*																*/
/*						MMAC STILLPIC SETUP						*/
/*																*/
/****************************************************************/
#if MMAC_STILLPIC_USED == MMAC_YES
/* Define to enable parameter checking in the STILLPIC API */
#define	MMAC_STILLPIC_PARAMETER_CHECKING	(MMAC_YES)
#endif

/****************************************************************/
/*																*/
/*						MMAC CCAPTION SETUP						*/
/*																*/
/****************************************************************/
#if MMAC_CCAPTION_USED == MMAC_YES

#define MMAC_CCAPTION_PARAMETER_CHECKING	(MMAC_YES)
#define MMAC_CCAPTION_BUF_SIZE		 		 	(200)
#define MMAC_CCAPTION_THRESHOLDCOUNT		 	(90000)	/* 45000(count/s) x 2(s) */
#define MMAC_CCAPTION_PTS_QUE_SIZE		 		(10)

#endif

/****************************************************************/
/*																*/
/*						MMAC SPU SETUP							*/
/*																*/
/****************************************************************/
#if MMAC_SPU_USED == MMAC_YES

#define MMAC_SPU_PARAMETER_CHECKING	(MMAC_YES)

#define MMAC_SPU_THRESHOLDCOUNT		 			(90000)	/* 45000(count/s) x 2(s) */
#define MMAC_SPU_COMMAND_THRESHOLDCOUNT			(4500)	/* 1500(count/frame) x 3(frame) */
#define MMAC_SPU_SYNC_CHECKING					(MMAC_NO)

#endif

/****************************************************************/
/*																*/
/*						MMAC DEMOD SETUP						*/
/*																*/
/****************************************************************/
#if MMAC_DEMOD_USED == MMAC_YES
#define	MMAC_DEMOD_PARAMETER_CHECKING	(MMAC_YES)
#endif
/****************************************************************/
/*								*/
/*			MMAC PCI SETUP				*/
/*								*/
/****************************************************************/
#if MMAC_PCI_USED

/* Define to enable parameter checking in the PCI API */
#define	MMAC_PCI_PARAMETER_CHECKING	(MMAC_YES)

/* Define the wait time for the PCI access control */
/* semaphore, default to wait for ever */
#define MMAC_PCI_ACCESS_CONTROL_WAIT_TIME 	(MMAC_RTOS_MAX_TIMEOUT)

/* Define the wait time for the PCI DMA synchronisation */
/* semaphore, default to wait for ever */
#define MMAC_PCI_DMA_SYNC_WAIT_TIME			(MMAC_RTOS_MAX_TIMEOUT)

/* Define the wait time for the PCI interface characteristics */
/* semaphore, default to wait for ever */
#define MMAC_PCI_GEN_INTERFACE_WAIT_TIME           (MMAC_RTOS_MAX_TIMEOUT)

/* define if EMMA2 is a target device on the PCI bus */
#define MMAC_PCI_EMMA2_IS_TARGET_DEVICE            (MMAC_YES)

/* Define the EMMA2 arbiter mode on the PCI interface */
#if ( (MMAC_PCI_EMMA2_IS_TARGET_DEVICE)==(MMAC_NO) )
#define MMAC_PCI_DEFAULT_ARBITER_MODE    (MMAC_PCI_ARBITER_INTERNAL)
#else
#define MMAC_PCI_DEFAULT_ARBITER_MODE    (MMAC_PCI_ARBITER_EXTERNAL)
#endif

#endif
/****************************************************************/
/*																*/
/*			MMAC DVI SETUP										*/
/*																*/
/****************************************************************/
#if MMAC_DVI_USED
#define MMAC_DVI_PARAMETER_CHECKING       (MMAC_YES)
#define MMAC_DVI_NTSC_ONLY                (MMAC_NO)
#endif

/****************************************************************/
/*								*/
/*			MMAC FILE SETUP										*/
/*																*/
/****************************************************************/
#if MMAC_FILE_USED
#define MSM_DEBUG_MSG_ERROR					(MMAC_YES)
#endif
/****************************************************************/
/*								*/
/*			MMAC MENU Test Harness				*/
/*								*/
/****************************************************************/
/* Define the menu parameters */
#define MMAC_MENU_MAX_ITEMS_IN_MENU 			(50) /* this should NEVER be more than 97 */
#define MMAC_MENU_MAX_MENU_DEPTH 				(20)
#define MMAC_MENU_MAX_NAME_LENGTH 				(50)
#define	MMAC_MENU_MAX_DISPLAY_LINE_LENGTH		(1024)

/****************************************************************/
/*                          END OF UNIT                         */
/****************************************************************/
#endif
