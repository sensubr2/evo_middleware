/*            
GENERATED FILE - DO NOT EDIT  
*/              
/* # */
/* #COPYRIGHT NOTICE */
/* #(c) Canal+Technologies 2003 */
/* #END COPYRIGHT NOTICE */
/* # */
/* # */
/* # %name:        Configuration.make % */
/* # %version:     7 %	 */
/* # %instance:    10 % */
/* # */
/* ## */

/* ##########################################################################  */
/* ### */
/* ### Devices in the system */
/* ### */

/* ##MH Profile 10 configuration (Chang Hong) */

#define MH_DLI_VERSION 202
#define MH_DLI_PROFILE 10

#define MH_DEVICE_MANAGER_VERSION 504
#define MH_EVENT_INTERFACE_VERSION 405
#define MH_FLASH_LOADER_VERSION 106
#define MH_TOOLBOX_VERSION 408
#define MH_AUDIO_VERSION 113
#define MH_CLOCK_VERSION 105
#define MH_DISPLAY_VERSION 105
#define MH_LOADER_VERSION 106
#define MH_MASS_STORAGE_VERSION 204
#define MH_MLOAD_VERSION 204
#define MH_POWER_VERSION 104
#define MH_SCTV_VERSION 107
#define MH_SERIAL_VERSION 106
#define MH_SERVICE_VERSION 204
#define MH_TIMER_VERSION 106
#define MH_TUNER_CABLE_SAT_VERSION 107
#define MH_VIDEO_VERSION 203
#define MH_ETHERNET_VERSION 100

/* ##########################################################################  */
/* ### */
/* ### Hardware Features to be enabled/disabled. */
/* ### */

#define PLATFORM_5514 0
#define PLATFORM_5516 0
#define PLATFORM_5516_REV_A 0
#define PLATFORM_5516_REV_B 0
#define PLATFORM_5517 1

#define MH_TUNER_CABLE_TUNER 1
#define MH_TUNER_SAT_TUNER 0

/* ##########################################################################  */
/* ### */
/* ### Software Features to be enabled/disabled */
/* ### */

#define MH_NO_FIFO 1

#define DW_MEM_NO_SHARED_MEM 1

#define DW_BOOTSTRAP_NO_STUB_AUTH 1


/* ##########################################################################  */
/* ### */
/* ### Profile/Device Features to be enabled/disabled */
/* ### */

#define MH_AUDIO_NO_PCM 1
#define MH_AUDIO_NO_WAV 1

#define MH_DVBSUBTITLE_NO_MANUAL_MODE 1

#define MH_SERIAL_NO_STOP 1

#define MH_TELETEXT_NO_TELETEXT 1

#define MH_VIDEO_NO_SEQUENCE 1
#define MH_VIDEO_NO_ARBITRARY_FACTOR 1

#define MH_SCTV_NO_AC_OUTLET 1
#define MH_SCTV_NO_HDTV 1
#define MH_SCTV_NO_SCART 1

/* ## */
/* ## Graphics */
/* ## */

#define FLASH_BOOT_SIZE 0

/* ### End of Configuration.make */
/* ##########################################################################  */
