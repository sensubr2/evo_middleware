
/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core 4.0
*  Task/Module Name    : test/debug over IP
*  File Name           : scripto.h
*  Author              : Bharathiraja K.
*  Originated          : 28 Jan 2009
*
*  Description         :  Header file for the functions to support
*                         Scripto test automization.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

#ifndef SCRIPTO_HEADER
#define SCRIPTO_HEADER

/**********************************************************************************/
/*
 * KBR - introducing some dummy events which are not in the range of HDI events values
 * Lets define the dummy events value range from 0x80009000 to 0x80009FFF
 *
 * Since these are defined for BAT, prefix "BAT_" is added in event name to
 * to differeniate these from HDI & other events.
 */

#define SCRIPTO_EVENT_BASE                  0x80009000UL
/* Key List */
#define SCRIPTO_EV_FLUSH_KEY_LIST               (SCRIPTO_EVENT_BASE + 0x0001)
#define SCRIPTO_EV_PRINT_KEY_LIST               (SCRIPTO_EVENT_BASE + 0x0002)
#define SCRIPTO_EV_CLEAR_KEY_LIST               (SCRIPTO_EVENT_BASE + 0x0003)

/* Graphics Profiling */
#define SCRIPTO_EV_ENABLE_GRAPHICS_PROFILING    (SCRIPTO_EVENT_BASE + 0x0004)
#define SCRIPTO_EV_PRINT_GRAPHICS_PROFILING     (SCRIPTO_EVENT_BASE + 0x0005)
#define SCRIPTO_EV_DISABLE_GRAPHICS_PROFILING   (SCRIPTO_EVENT_BASE + 0x0006)
#define SCRIPTO_EV_CLEAR_GRAPHICS_PROFILING     (SCRIPTO_EVENT_BASE + 0x0007)

/* NVRAM Profiling */
#define SCRIPTO_EV_PRINT_NVM_PROFILING          (SCRIPTO_EVENT_BASE + 0x0008)
#define SCRIPTO_EV_CLEAR_NVM_PROFILING          (SCRIPTO_EVENT_BASE + 0x0009)

/* Boot-up Profiling */
#define SCRIPTO_EV_PRINT_BOOTUP_PROFILING       (SCRIPTO_EVENT_BASE + 0x000A)

/* Native Profiling */
#define SCRIPTO_EV_ENABLE_NATIVE_PROFILING		(SCRIPTO_EVENT_BASE + 0x000B)
#define SCRIPTO_EV_PRINT_NATIVE_PROFILING		(SCRIPTO_EVENT_BASE + 0x000C)
#define SCRIPTO_EV_CLEAR_NATIVE_PROFILING		(SCRIPTO_EVENT_BASE + 0x000D)
#define SCRIPTO_EV_DISABLE_NATIVE_PROFILING		(SCRIPTO_EVENT_BASE + 0x000E)

/* Java Profiling */
#define SCRIPTO_EV_ENABLE_JAVA_PROFILING		(SCRIPTO_EVENT_BASE + 0x000F)
#define SCRIPTO_EV_PRINT_JAVA_PROFILING			(SCRIPTO_EVENT_BASE + 0x0010)
#define SCRIPTO_EV_CLEAR_JAVA_PROFILING			(SCRIPTO_EVENT_BASE + 0x0011)
#define SCRIPTO_EV_DISABLE_JAVA_PROFILING		(SCRIPTO_EVENT_BASE + 0x0012)

/* SI dump in Flash */
#define SCRIPTO_EV_GENERATE_SI_DUMP_IN_FLASH	(SCRIPTO_EVENT_BASE + 0x0013)

/* Block / Unblock IR */
#define SCRIPTO_EV_BLOCK_IR_KEYS				(SCRIPTO_EVENT_BASE + 0x0014)
#define SCRIPTO_EV_UNBLOCK_IR_KEYS				(SCRIPTO_EVENT_BASE + 0x0015)

/* Reboot STB */
#define SCRIPTO_EV_REBOOT_STB					(SCRIPTO_EVENT_BASE + 0x0016)

/**********************************************************************************/

/* KBR */
void ScriptoHandleDummyKeys(ULONG BAT_key, LONG sockfd);

#endif /* SCRIPTO_HEADER */

