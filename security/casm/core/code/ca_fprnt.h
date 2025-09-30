/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Generic CA Interface
*  Task/Module Name    :    CA Fingerprinting
*  File Name           :    ca_fprnt.h
*  Author              :    Chris Power
*  Originated          :
*
*  Description         :    This file contains the Generic CA Fingerprinting
*                      :    task and functions
*
******************************************************************************
*
*  Modification History
*  --------------------
*  $Revision:   1.2  $$Author:   aravindan  $$Date:   Aug 25 2006 21:27:02  $
*
******************************************************************************/

/* fingerprinting task definitions and functions */
#define FPT_STACK_SIZE          (2048 * 2)
#define FPTQ_SIZE               (10)

void FingerprintingTask(void *pdata);

/* area booking definitions */
#define AREA_BOOKED                         0
#define DISPLAYING_BITMAP                   1
#define AREA_NOT_BOOKED                     31
#define TEXT_DISPLAY_FAILURE                32
#define ALL_BITMAPS_DISPLAYED               33

/* area position definitions */
#define LEFT_OF_SCREEN                      0
#define TOP_OF_SCREEN                       0
#define WHOLE_LINES                         704
#define WHOLE_LINE_LENGTH                   704
#define PAL_ALL_LINES                       576
#define NTSC_ALL_LINES                      478

#define AREA_NEVER_BOOKED                   0xFF

/* fingerprint type definitions */
#define NO_FINGERPRINT                      0xFF
#define OVERT_FINGERPRINT                   1
#define COVERT_HORIZONTAL_MONO              2
#define COVERT_HORIZONTAL_COLOUR            4
#define COVERT_VERTICAL_MONO                8

/* fingerprint state machine definitions */
#define NO_FINGERPRINT_REQUIRED             1
#define NO_CURRENT_FINGERPRINT              1
#define TRYING_TO_BOOK_AREA                 2
#define DISPLAYING_OVERT_TEXT               3
#define DISPLAYING_MONO_HORIZONTAL          4
#define DISPLAYING_COLOUR_HORIZONTAL        5
#define DISPLAYING_MONO_VERTICAL            6
#define WAITING_FOR_DELAY_TIMER             7

/* dunno???? */
#define BLACK_REQUIRED                      1    /* Ref: Verifier-Decoder Interface Document, Doc. No. ND-T008 */
#define WHITE_REQUIRED                      0    /* Ref: Verifier-Decoder Interface Document, Doc. No. ND-T008 */

#define BLACK_COLOUR_INDEX                  2
#define WHITE_COLOUR_INDEX                  1

#define LEFT_BLACK                          0x80
#define LEFT_WHITE                          0x40
#define RIGHT_BLACK                         0x02
#define RIGHT_WHITE                         0x01
/**************/

/* timing definitions */
#define ONE_SECOND                          100
#define THIRTY_MILLISECONDS                 30
#define FORTY_MILLISECONDS                  40

