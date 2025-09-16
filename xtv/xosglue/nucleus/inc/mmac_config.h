#ifndef _mmac_config_h_
#define _mmac_config_h_
/****************************************************************
* 
* FILENAME     
*           mmac_config.h
*
* PURPOSE 
*           Configuration file for the MMAC API
*
* AUTHOR 
*           MMAC - JD
*
* DATE      
*           24/FEB/2000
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


/*#############################################################*/
/*#                                                           #*/
/*#  Much of this file is convoluted with an inconsistant     #*/
/*#   method of naming.   This is there to cope with legacy   #*/
/*#   code and build systems.  Please do not alter it without #*/
/*#   regard to all the build systems that use it.            #*/
/*#                                                           #*/
/*#############################################################*/



/****************************************************************/
/*                                                              */
/* NOTE: Use this file to configure the MMAC API.  It is        */
/*       that each section is checked for the correct system    */
/*       configuration BEFORE using the API                     */
/*                                                              */
/****************************************************************/
/****************************************************************/
/*                                                              */
/*                    Global / System defines                   */
/*                                                              */
/****************************************************************/
  /* Enable/Disable the api debug output */
#ifndef EMMA_INTERNAL_UART
/*  #define EMMA_INTERNAL_UART */
#endif
#ifndef MMAC_DEBUG_USES_UART1
/*  #define MMAC_DEBUG_USES_UART1 */
#endif

#ifndef MMAC_UI64_STRUCT
 #define MMAC_UI64_STRUCT
#endif

#ifndef MMAC_NO_USER_TIMER_HANDLER
/*  #define MMAC_NO_USER_TIMER_HANDLER */
#endif

#ifndef EMBEDDED
/*  #define EMBEDDED */
#endif

#ifndef USE_MMAC_MENU_SYSTEM
/*  #define USE_MMAC_MENU_SYSTEM */
#endif

#ifndef MMAC_DEBUG_ENABLE
/* #define MMAC_DEBUG_ENABLE*/
#endif

  /* Enable/disable PMON support - used to support Debugger */
#ifndef MMAC_PMON  
 #define MMAC_PMON
#endif

  /* Enable/disable cache - only disable for system debugging */
#ifndef MMAC_CACHE_ENABLE  
 #define MMAC_CACHE_ENABLE
#endif

  /* this is to support in-lining when using the GNU MIPS compiler */
#ifndef MMAC_USE_GNU_TOOLS
/* #define MMAC_USE_GNU_TOOLS*/
#endif

#ifndef MMAC_VERIFY_SDRAM_OPERATION
/* #define MMAC_VERIFY_SDRAM_OPERATION*/
#endif

#ifndef MMAC_HALT_ON_EXCEPTION
/* #define MMAC_HALT_ON_EXCEPTION*/
#endif

  /* The next two should be mutually exclusive */
#if !defined( MMAC_PROFILE ) && !defined( MMAC_DEBUG_PROFILE )
/* #define MMAC_PROFILE*/
/* #define MMAC_DEBUG_PROFILE*/
#endif

#ifndef CHECK_MEMORY_LINK_LIST
/* #define CHECK_MEMORY_LINK_LIST*/
#endif

  /* Define the chip version, only enable ONE of the following */
#if !defined( MMAC_UPD61030 ) && !defined( MMAC_UPD61032 )
/* #define MMAC_UPD61030*/
 #define MMAC_UPD61032
#endif

  /* Define the chip version, only enable ONE of the following */
#if !defined( EMMA_V200 ) && !defined( EMMA_V210 ) && !defined( EMMA_V220 ) && !defined( EMMA_V300 )
/* #define EMMA_V200*/
/* #define EMMA_V210*/
 #define EMMA_V220
/* #define EMMA_V300*/
#endif


  /* Define the wait time for the default access control + completed */
  /* semaphores, default to wait for ever */
#define ACCESS_CONTROL_WAIT_TIME     (MMAC_RTOS_MAX_TIMEOUT)

/****************************************************************/
/*                                                              */
/*                        MMAC RTOS SETUP                       */
/*                                                              */
/****************************************************************/
  /* select which rtos (if any) is used */
#ifndef MMAC_RTOS_NUCLEUS
 #define MMAC_RTOS_NUCLEUS
#endif

  /* For final compilation we do not want Nucleus error checking */
#ifndef NU_NO_ERROR_CHECKING
/* #define NU_NO_ERROR_CHECKING*/
#endif

  /* Used for debug -> helps enable task awareness in Multi */
#ifndef NU_DEBUG
 #define NU_DEBUG
#endif


  /* Enable/disable the MMAC RTOS idle task */
#ifndef MMAC_RTOS_IDLE_TASK
/* #define MMAC_RTOS_IDLE_TASK*/
#endif

  /* Some MMAC RTOS memory checing options */
#ifndef MEMORY_VALIDATE
/* #define MEMORY_VALIDATE*/
#endif

/****************************************************************/
  /* Defined HISR stack sizes for NUCLEUS based systems */
  /* If a stack size is not defined then  
                        DEFAULT_HISR_STACK_SIZE is used */
#ifdef MMAC_RTOS_NUCLEUS
#define DEFAULT_HISR_STACK_SIZE               (400)
#define MMAC_DEMUX_HISR_STACK_SIZE           (4096)

/*#define MMAC_AUDIO_HISR_STACK_SIZE          (400)*/
/*#define MMAC_BITBLT_HISR_STACK_SIZE         (400)*/
/*#define MMAC_IIC_HISR_STACK_SIZE            (400)*/
/*#define MMAC_UART_HISR_STACK_SIZE           (400)*/
/*#define MMAC_1284_HISR_STACK_SIZE           (400)*/
/*#define MMAC_SCARD_HISR_STACK_SIZE          (400)*/
/*#define MMAC_RTOS_WAKEUP_HISR_STACK_SIZE    (400)*/
#endif


#define RTOS_MAX_QUEUES                           (128)
#define RTOS_SYSTEM_HEAP_MIN_ALLOCATION            (32)            
#define RTOS_SUSPEND_TYPE                 (NU_PRIORITY)  
#define RTOS_MEMORY_BLOCKING            (NU_NO_SUSPEND)

/*#define USE_SEMAPHORE_PROTECTION_FOR_TASKINFO*/

/****************************************************************/
/*                                                              */
/*                      MMAC BOOT SETUP                         */
/*                                                              */
/****************************************************************/
  /* allows reporting of boot progress 
               - needs modification of code to suit each system */
#ifndef MMAC_BOOT_DEBUG
/* #define MMAC_BOOT_DEBUG*/
#endif

#ifndef MMAC_PRODUCTION_BOOTCODE
/* #define MMAC_PRODUCTION_BOOTCODE*/
#endif

  /* Set up the boot up code */
#ifndef MMAC_RUN_FROM_FLASH
/*  #define MMAC_RUN_FROM_FLASH */
#endif

  /* the following set up the board in flash builds */
#ifndef MMAC_MSM_DRAM
/* #define MMAC_MSM_DRAM*/
#endif

#ifndef MMAC_64MB_DRAM_BOARD
/*  #define MMAC_64MB_DRAM_BOARD */
#endif

#ifndef MMAC_61035_64MB_DRAM
/* #define MMAC_61035_64MB_DRAM*/
#endif

#ifndef INITIALISE_PORT_EXPANDER
/* #define INITIALISE_PORT_EXPANDER*/
#endif

#ifndef MMAC_DONT_RELEASE_THE_IIC_BUS
/* #define MMAC_DONT_RELEASE_THE_IIC_BUS*/
#endif

/****************************************************************/
#define MMAC_BOOT_DEBUG_PORT               (DSI_PORT_1)
/* General system configuration */
/* Set the baudrate for the DSI UART's */
#define MMAC_DSI_UART0_BAUD_RATE			(19200)
#define MMAC_DSI_UART1_BAUD_RATE			(19200)
#define MMAC_DSI_UART2_BAUD_RATE			(19200)

/****************************************************************/
/*                                                              */
/*                       MMAC 1284 SETUP                        */
/*                                                              */
/****************************************************************/
/****************************************************************/
  /* Define the length of the 1284 Pulse Widths */
  /* 0x00 short pulse, 0xFF long pulse */
#define PWR_DEFAULT                              (0x1F)

  /* Define block size for transfers */
#define DMA_1284_BLOCK_SIZE                         (8)


  /* Define the read and write timeout defaults */
#define MMAC_1284_DEFAULT_READ_TIMEOUT      (MMAC_RTOS_MAX_TIMEOUT)
#define MMAC_1284_DEFAULT_WRITE_TIMEOUT     (MMAC_RTOS_MAX_TIMEOUT)

/****************************************************************/
/*                                                              */
/*                       MMAC AUDIO SETUP                       */
/*                                                              */
/****************************************************************/
  /* Select is audio is by PID or by DMA */
#ifndef AUDIO_BY_PID
 #define AUDIO_BY_PID
#endif

/****************************************************************/
  /* Define the size of the PTS LOG for AUDIO PTS Debugging */
/* see PTS_LOG_SIZE in video setup*/

/****************************************************************/
/*                                                              */
/*                      MMAC BITBLT SETUP                       */
/*                                                              */
/****************************************************************/
/****************************************************************/
#define  BITBLT_MAX_QUEUE_LENGTH                   (32)

/****************************************************************/
/*                                                              */
/*                       MMAC CSI SETUP                         */
/*                                                              */
/****************************************************************/
/****************************************************************/
#define MMAC_CSI_READ_TIMEOUT               (MMAC_RTOS_MAX_TIMEOUT)
#define MMAC_CSI_WRITE_TIMEOUT              (MMAC_RTOS_MAX_TIMEOUT)

/****************************************************************/
/*                                                              */
/*                     MMAC CURSOR SETUP                        */
/*                                                              */
/****************************************************************/
/****************************************************************/
#define MAX_NUMBER_OF_CURSORS                      (20)
#define CURSOR_SEMAPHORE_TIMEOUT                    (0)

/****************************************************************/
/*                                                              */
/*                      MMAC DEBUG SETUP                        */
/*                                                              */
/****************************************************************/
  /* Select if api debug is direct to the serial port of std out */
#ifndef MMAC_DEBUG_SERIAL
 #define MMAC_DEBUG_SERIAL
#endif

/****************************************************************/
  /* Define MAX size of the debug log */
#define DEBUG_LOG_SIZE                            (100)

  /* Define MAX size of debug log entry */
#define DEBUG_LOG_ENTRY_MSG_SIZE                  (128)

  /* The following define enables overriting of log entries */
  /* when the log becomes full */
#define MMAC_DEBUG_LOG_OVERWRITE           (MMAC_FALSE)

#define MMAC_DEBUG_CHANNEL                 (MMAC_UART_1)


  /* Set up default baudrates for api and dsi drivers */
#define MMAC_DEBUG_DEFAULT_BAUDRATE           (MMAC_UART_BR_19200)
#define MMAC_DEBUG_DEFAULT_DSI_BAUDRATE             (DSI_BR_19200)

/****************************************************************/
/*                                                              */
/*                      MMAC DEMOD SETUP                        */
/*                                                              */
/****************************************************************/
/****************************************************************/
    /* NONE  */

/****************************************************************/
/*                                                              */
/*                      MMAC DEMUX SETUP                        */
/*                                                              */
/****************************************************************/
/****************************************************************/
#define DEMUX_MAX_FILTERS                          (32)
#define DEMUX_ACCESS_TIMEOUT        (MMAC_RTOS_SUSPEND)
#define MAX_NUMBER_OF_SECTIONS                    (200)

#define DEMUX_MAX_PIDS                             (32)

  /* Queue Settings:  these values may be customised.
 * Note that changing these may severely affect performance
 * and may result in buffer overflows.  The PES nearly full
 * size is critical in this respect.
 */
  /* Set up a default queue size */
#define DEMUX_DEFAULT_QUEUE_SIZE            (1024 * 12)

  /* Set the following to be the actual size of the demux queue data area */
  /* I rekon this should be done using the linker and linker symbols */
#define DEMUX_MAX_BUFFER_SIZE     ((DEMUX_DEFAULT_QUEUE_SIZE) * DEMUX_MAX_PIDS)
  /* nearly full offset for all channels */
#define DEMUX_NEARLY_FULL_SIZE_OFFSET              (32)    

  /* nearly full offset when using a PES channel */
#define DEMUX_PES_NEARLY_FULL_SIZE               (1024)

  /* Now define the queue sizes for each individual queue */
#define MMAC_DEMUX_QUEUE_0_SIZE             (DEMUX_DEFAULT_QUEUE_SIZE)
#define MMAC_DEMUX_QUEUE_1_SIZE             (DEMUX_DEFAULT_QUEUE_SIZE)
#define MMAC_DEMUX_QUEUE_2_SIZE             (DEMUX_DEFAULT_QUEUE_SIZE)
#define MMAC_DEMUX_QUEUE_3_SIZE             (DEMUX_DEFAULT_QUEUE_SIZE)
#define MMAC_DEMUX_QUEUE_4_SIZE             (DEMUX_DEFAULT_QUEUE_SIZE)
#define MMAC_DEMUX_QUEUE_5_SIZE             (DEMUX_DEFAULT_QUEUE_SIZE)
#define MMAC_DEMUX_QUEUE_6_SIZE             (DEMUX_DEFAULT_QUEUE_SIZE)
#define MMAC_DEMUX_QUEUE_7_SIZE             (DEMUX_DEFAULT_QUEUE_SIZE)
#define MMAC_DEMUX_QUEUE_8_SIZE             (DEMUX_DEFAULT_QUEUE_SIZE)
#define MMAC_DEMUX_QUEUE_9_SIZE             (DEMUX_DEFAULT_QUEUE_SIZE)
#define MMAC_DEMUX_QUEUE_10_SIZE            (DEMUX_DEFAULT_QUEUE_SIZE)
#define MMAC_DEMUX_QUEUE_11_SIZE            (DEMUX_DEFAULT_QUEUE_SIZE)
#define MMAC_DEMUX_QUEUE_12_SIZE            (DEMUX_DEFAULT_QUEUE_SIZE)
#define MMAC_DEMUX_QUEUE_13_SIZE            (DEMUX_DEFAULT_QUEUE_SIZE)
#define MMAC_DEMUX_QUEUE_14_SIZE            (DEMUX_DEFAULT_QUEUE_SIZE)
#define MMAC_DEMUX_QUEUE_15_SIZE            (DEMUX_DEFAULT_QUEUE_SIZE)
#define MMAC_DEMUX_QUEUE_16_SIZE            (DEMUX_DEFAULT_QUEUE_SIZE)
#define MMAC_DEMUX_QUEUE_17_SIZE            (DEMUX_DEFAULT_QUEUE_SIZE)
#define MMAC_DEMUX_QUEUE_18_SIZE            (DEMUX_DEFAULT_QUEUE_SIZE)
#define MMAC_DEMUX_QUEUE_19_SIZE            (DEMUX_DEFAULT_QUEUE_SIZE)
#define MMAC_DEMUX_QUEUE_20_SIZE            (DEMUX_DEFAULT_QUEUE_SIZE)
#define MMAC_DEMUX_QUEUE_21_SIZE            (DEMUX_DEFAULT_QUEUE_SIZE)
#define MMAC_DEMUX_QUEUE_22_SIZE            (DEMUX_DEFAULT_QUEUE_SIZE)
#define MMAC_DEMUX_QUEUE_23_SIZE            (DEMUX_DEFAULT_QUEUE_SIZE)
#define MMAC_DEMUX_QUEUE_24_SIZE            (DEMUX_DEFAULT_QUEUE_SIZE)
#define MMAC_DEMUX_QUEUE_25_SIZE            (DEMUX_DEFAULT_QUEUE_SIZE)
#define MMAC_DEMUX_QUEUE_26_SIZE            (DEMUX_DEFAULT_QUEUE_SIZE)
#define MMAC_DEMUX_QUEUE_27_SIZE            (DEMUX_DEFAULT_QUEUE_SIZE)
#define MMAC_DEMUX_QUEUE_28_SIZE            (DEMUX_DEFAULT_QUEUE_SIZE)
#define MMAC_DEMUX_QUEUE_29_SIZE            (DEMUX_DEFAULT_QUEUE_SIZE)
#define MMAC_DEMUX_QUEUE_30_SIZE            (DEMUX_DEFAULT_QUEUE_SIZE)
#define MMAC_DEMUX_QUEUE_31_SIZE            (DEMUX_DEFAULT_QUEUE_SIZE)

/****************************************************************/
/*                                                              */
/*                       MMAC DMA SETUP                         */
/*                                                              */
/****************************************************************/
/****************************************************************/
  /* Define the default block transfer size */
#define DMA_DEFAULT_BLOCK_SIZE                   (1024)

/****************************************************************/
/*                                                              */
/*                       MMAC DSCRAM SETUP                      */
/*                                                              */
/****************************************************************/
/****************************************************************/
#define MMAC_DSCRAM_MAX_PIDS                       (34)
#define MMAC_DSCRAM_MAX_KEYS                        (8)

/****************************************************************/
/*                                                              */
/*                       MMAC GPIO SETUP                        */
/*                                                              */
/****************************************************************/
/****************************************************************/
    /* NONE */

/****************************************************************/
/*                                                              */
/*                       MMAC IIC SETUP                         */
/*                                                              */
/****************************************************************/
#ifndef MMAC_IIC_SLAVE_MODE_SUPPORT
 #define MMAC_IIC_SLAVE_MODE_SUPPORT
#endif

/****************************************************************/
  /* 
  **    If KEEP_PORT_ALIVE is 1 then on Close the IIC lines are left tri-state
  **    If not they are pulled low if the lines are not left TRI-State no other 
  **    IIC Bus master can access the bus !
  */
#define KEEP_PORT_ALIVE  0

  /* Define the wait time for the IIC ack's */
#define MMAC_IIC_DEFAULT_ACK_TIMEOUT       (MMAC_RTOS_MAX_TIMEOUT)

  /* Define the default IIC clock speed */
#define IIC_DEFAULT_CLOCK_SPEED          (MMAC_IIC_CLOCK_SPEED_76)

  /* Maximum slave message data length */
#ifdef MMAC_IIC_SLAVE_MODE_SUPPORT
 #define MAX_SLAVE_MSG_SIZE                         (64)
#endif

  /* Define the default value for number of sub address bytes */
#define IIC_DEFAULT_NUM_SUB_ADDR_BYTES  (MMAC_IIC_ONE_BYTE_ADDRESSING)

/****************************************************************/
/*                                                              */
/*                      MMAC IMAGEDEC SETUP                     */
/*                                                              */
/****************************************************************/
/****************************************************************/
    /* NONE */

/****************************************************************/
/*                                                              */
/*                       MMAC MISC SETUP                        */
/*                                                              */
/****************************************************************/
/****************************************************************/
    /* NONE */

/****************************************************************/
/*                                                              */
/*                       MMAC OSD SETUP                         */
/*                                                              */
/****************************************************************/
/****************************************************************/
    /* NONE */

/****************************************************************/
/*                                                              */
/*                      MMAC SCARD SETUP                        */
/*                                                              */
/****************************************************************/
/****************************************************************/
  /* Defines the size of the receive buffer */
#define MMAC_SCARD_RX_BUFF_LEN                   (1024)

  /* if on, callback function called if smart card is present */
  /* when a channel is first opened                             */
#define SCARD_OPEN_NOTIFY_ON

  /*
  ** if defined, reset is automatically performed on Open()
  */
/*#define SCARD_RESET_ON_OPEN_ENABLE*/

  /* Select Smart card driver chip type */
  /* if SCARD_DRIVER_TDA8004 not defined then TDA8002 requires Active High RESET */
  /* if SCARD_DRIVER_TDA8004 defined then TDA8004 requires Active Low  RESET - cannot use EMMA auto reset feature */
/*#define SCARD_DRIVER_TDA8004*/
#ifdef SCARD_DRIVER_TDA8004
 #define SCARD_DRIVER_TDA8002
#endif        

  /* The number of msec to sleep for debounce of SCARD switch */
#define SCARD_DEBOUNCE_TIME           (MMAC_RTOS_MSEC_TO_TICKS(5))

  /* Define default guard time value */
#define MMAC_SCARD_DEFAULT_WRITE_TIMEOUT   (MMAC_RTOS_MAX_TIMEOUT)
#define MMAC_SCARD_DEFAULT_READ_TIMEOUT          (0x00)
#define DEFAULT_GUARD_TIME                       (0x10) /* 0x00 = ISO/IEC 7816-3 default */
#define DEFAULT_D1                               (0x01) /* ISO/IEC 7816-3 default */
#define DEFAULT_F1                               (0x01) /* ISO/IEC 7816-3 default */
#define DEFAULT_PROTOCOL                  (MMAC_SCARD_PROTOCOL_T0)
#define MMAC_SCARD_DEFAULT_PARITY      (MMAC_SCARD_PARITY_DISABLE)
#define DEFAULT_SCARD_TYPE                 (MMAC_SCARD_TYPE_12ETU)
#define DEFAULT_BLOCK_WAIT_TIME                  (0x04) /* ISO/IEC 7816-3 default */
#define DEFAULT_CHARACTER_WAIT_TIME              (0x0D) /* ISO/IEC 7816-3 default */
#define DEFAULT_WORK_WAIT_TIME                   (0x0A) /* ISO/IEC 7816-3 default */

  /* Auto detection and implementation of inverse convention */
/*#define SCARD_AUTO_CONVENTION_DETECTION*/

  /* Use or ignore emma's PSCI_SCS register for SCARD_STATUS_CONVENTION */
#define MMAC_SCARD_IGNORE_PSCI_SCS_SCARD_STATUS_CONVENTION

  /* Enable extended smart card debug */
/*#define MMAC_SCARD_DEBUG_SERIAL*/

/****************************************************************/
/*                                                              */
/*                       MMAC STILLPIC SETUP                    */
/*                                                              */
/****************************************************************/
/****************************************************************/
#define MAX_STILL_PICTURES                         (32)

/****************************************************************/
/*                                                              */
/*                       MMAC TELETEXT SETUP                    */
/*                                                              */
/****************************************************************/
/****************************************************************/
    /* NONE */

/****************************************************************/
/*                                                              */
/*                       MMAC TIMECODE SETUP                    */
/*                                                              */
/****************************************************************/
/****************************************************************/
    /* NONE */

/****************************************************************/
/*                                                              */
/*                        MMAC TIMER SETUP                      */
/*                                                              */
/****************************************************************/
/****************************************************************/
    /* NONE */

/****************************************************************/
/*                                                              */
/*                        MMAC UART SETUP                       */
/*                                                              */
/****************************************************************/
#ifndef MMAC_UART_DMA_MODE
/* #define MMAC_UART_DMA_MODE*/
#endif

/****************************************************************/
  /* Select whether DTR or RTS is being used for flow control */
#ifndef MMAC_UART_DTR_FLOW_CONTROL
 #define MMAC_UART_DTR_FLOW_CONTROL
#endif

  /* Define size of UART receive buffer */
#define MMAC_UART_RX_BUFF_LEN                    (1024)

  /* Define default channel behaviour */
#define DEFAULT_BAUD_RATE                   (MMAC_UART_BR_57600)
#define DEFAULT_STOP_BITS                     (MMAC_UART_STOP_1)
#define DEFAULT_DATA_BITS                     (MMAC_UART_DATA_8)
#define MMAC_UART_DEFAULT_PARITY         (MMAC_UART_PARITY_NONE)
#define DEFAULT_FLOW                        (MMAC_UART_FLOW_OFF)
#define MMAC_UART_DEFAULT_WRITE_TIMEOUT  (MMAC_RTOS_MAX_TIMEOUT)
#define MMAC_UART_DEFAULT_READ_TIMEOUT              (0)    
    
  /* Defines for flow control levels, 90% and 10% respectively */
#define FLOW_CONTROL_ON_LEVEL        (RX_BUFF_LEN - 18)
#define FLOW_CONTROL_OFF_LEVEL ((RX_BUFF_LEN * 10)/100)
 
/****************************************************************/
/*                                                              */
/*                       MMAC VIDENC SETUP                      */
/*                                                              */
/****************************************************************/
/****************************************************************/
    /* NONE */

/****************************************************************/
/*                                                              */
/*                       MMAC VIDEO SETUP                       */
/*                                                              */
/****************************************************************/
  /* Audio / Video buffer controlled by interrupts rather than polling */
#ifndef USE_VBINTS
/* #define USE_VBINTS */
#endif

/****************************************************************/
#define SCREEN_WIDTH                              (720)
#define PAL_SCREEN_HEIGHT                         (576)
#define NTSC_SCREEN_HEIGHT                        (480)

  /* Video PTS non-occurence processing */
#define V_PTS_COUNT                                (10)
#define A_PTS_COUNT                                (10)
#define PTS_RESET_LIMIT                             (7)
#define MAX_VIDEO_PTS_VFIPS_AFTER_CHAN_CHANGE     (250)
#define MAX_VIDEO_PTS_VFIPS_GAP                    (50)

  /* Timeouts (in VFIP's) for video PARLOD3 interrupt and Audio PTS interrupt.
     These are used for resetting the respective decoders because of very
     high bit error rates in the incoming streams.
     Actual timeout durations will be sligtly different for PAL / NTSC */
#define MAX_PARLOD3_VFIPS_AFTER_CHAN_CHANGE       (500)
#define MAX_PARLOD3_VFIPS_AFTER_SHDR              (100)
#define MAX_PARLOD3_VFIPS_AFTER_PARLOD3            (50)
#define MAX_AUDIO_PTS_VFIPS_AFTER_CHAN_CHANGE     (500)
#define MAX_AUDIO_PTS_OUT_VFIPS_GAP                (50)
  /* Timeout (in VFIP's) for audio / video PTS in interrupt as generated by
     the PES decoder. This is used for resetting the PES decoder because of very
     high bit error rates in the incoming streams.
     Actual timeout durations will be sligtly different for PAL / NTSC */
#define MAX_PES_PTS_IN_VFIPS_GAP                  (500)

#define PTS_LOG_SIZE                                (1)

/****************************************************************/
/*                        END OF UNIT                           */
/****************************************************************/
#endif
