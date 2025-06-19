/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  KeyBoard Module                                     *
*  File Name           :  KeyBoard.c                                          *
*  Author              :  Ramaraj Bijur                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with EPG keyBoard                 *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.1  $$Author:   ramarajb  $$Date:   12 Oct 2006 17:59:52  $ *
*                                                                             *
******************************************************************************/

#include "type.h"
#include "device.h"

#include "xtv1_037.h"

#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apigui.h"
#include "appmgr.h"

#include "keyboard.h"

/* Keyboard translation map (English) for the PC keyboard (basically Open.... with F keys + insert */
static APPMGR_KEYBOARD_MAPPING_TABLE PCKbd_eng = {
    {{'e','n','g'}},
    ' ',
    /* Table entry 0 is char for EV_IR_KEYBOARD_KEY_001, entry 192 is char for EV_IR_KEYBOARD_KEY_193 */
    /* Caps lock OFF table */
    {/*1-10*/   '1','2','3','4','5','6','7','8','9','0',
     /*11-20*/  '-','=',8,  'q','w','e','r','t','y','u',
     /*21-30*/  'i','o','p','[',']','\\','a','s','d','f', 
     /*31-40*/  'g','h','j','k','l',';','\'','z','x','c',
     /*41-50*/  'v','b','n','m',',','.','/','!',0xA2,0xA3,
     /*51-60*/  '$','%','^','&','*','(',')','_','+',0,
     /*61-70*/  'Q','W','E','R','T','Y','U','I','O','P',
     /*71-80*/  '{','}','|','A','S','D','F','G','H','J',
     /*81-90*/  'K','L',':','"','Z','X','C','V','B','N',
     /*91-100*/ 'M','<','>','?','@','~','#',0,  0,  APPMGR_KEYBOARD_ACTION_PAGE_UP,
     /*101-110*/APPMGR_KEYBOARD_ACTION_PAGE_DOWN,  APPMGR_KEYBOARD_ACTION_HOME,  APPMGR_KEYBOARD_ACTION_END,  0,  0,  0,  0,  0,  0,  APPMGR_KEYBOARD_ACTION_F1,
     /*111-120*/APPMGR_KEYBOARD_ACTION_F2,  APPMGR_KEYBOARD_ACTION_F3,  APPMGR_KEYBOARD_ACTION_F4,  APPMGR_KEYBOARD_ACTION_F5,  APPMGR_KEYBOARD_ACTION_F6,  APPMGR_KEYBOARD_ACTION_F7,  APPMGR_KEYBOARD_ACTION_F8,  APPMGR_KEYBOARD_ACTION_F9,  APPMGR_KEYBOARD_ACTION_F10,  APPMGR_KEYBOARD_ACTION_F11,
     /*121-130*/APPMGR_KEYBOARD_ACTION_F12,  APPMGR_KEYBOARD_ACTION_INSERT,  '`',  0,  0,  0,  0,  0,  0,  0,
     /*131-140*/0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
     /*141-150*/0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
     /*151-160*/0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
     /*161-170*/0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
     /*171-180*/0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
     /*181-190*/0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
     /*190-192*/0,  0,  0},
    /* Caps lock ON table */
    {/*1-10*/   '1','2','3','4','5','6','7','8','9','0',
     /*11-20*/  '-','=',8,  'Q','W','E','R','T','Y','U',
     /*21-30*/  'I','O','P','[',']','\\','A','S','D','F',
     /*31-40*/  'G','H','J','K','L',';','\'','z','x','c',
     /*41-50*/  'v','b','n','m',',','.','/','!',0xA2,0xA3,
     /*51-60*/  '$','%','^','&','*','(',')','_','+',0,
     /*61-70*/  'q','w','e','r','t','y','u','i','o','p',
     /*71-80*/  '{','}','|','a','s','d','f','g','h','j',
     /*81-90*/  'K','L',':','"','z','x','c','v','b','n',
     /*91-100*/ 'm','<','>','?','@','~','#',0,  0,  APPMGR_KEYBOARD_ACTION_PAGE_UP,
     /*101-110*/APPMGR_KEYBOARD_ACTION_PAGE_DOWN,  APPMGR_KEYBOARD_ACTION_HOME,  APPMGR_KEYBOARD_ACTION_END,  0,  0,  0,  0,  0,  0,  APPMGR_KEYBOARD_ACTION_F1,
     /*111-120*/APPMGR_KEYBOARD_ACTION_F2,  APPMGR_KEYBOARD_ACTION_F3,  APPMGR_KEYBOARD_ACTION_F4,  APPMGR_KEYBOARD_ACTION_F5,  APPMGR_KEYBOARD_ACTION_F6,  APPMGR_KEYBOARD_ACTION_F7,  APPMGR_KEYBOARD_ACTION_F8,  APPMGR_KEYBOARD_ACTION_F9,  APPMGR_KEYBOARD_ACTION_F10,  APPMGR_KEYBOARD_ACTION_F11,
     /*121-130*/APPMGR_KEYBOARD_ACTION_F12,  APPMGR_KEYBOARD_ACTION_INSERT,  0,  0,  0,  0,  0,  0,  0,  0,
     /*131-140*/0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
     /*141-150*/0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
     /*151-160*/0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
     /*161-170*/0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
     /*171-180*/0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
     /*181-190*/0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
     /*190-192*/0,  0,  0}
};

/* Keyboard translation map (Hebrew) for the PC keyboard (basically Open.... with F keys + insert */
static APPMGR_KEYBOARD_MAPPING_TABLE PCKbd_heb = {
    {{'h','e','b'}},
    ' ',
    /* Table entry 0 is char for EV_IR_KEYBOARD_KEY_001, entry 192 is char for EV_IR_KEYBOARD_KEY_193 */
    /* Caps lock OFF table */
    {/*1-10*/   '1','2','3','4','5','6','7','8','9','0',
     /*11-20*/  '-','=', 8, '/',0x27,0xF7,0xF8,0xE0,0xE8,0xE5,
     /*21-30*/  0xEF,0xED,0xF4,'[',']','\\',0xF9,0xE3,0xE2,0xEB, 
     /*31-40*/  0xF2,0xE9,0xE7,0xEC,0xEA,0xF3,',',0xE6,0xF1,0xE1,
     /*41-50*/  0xE4,0xF0,0xEE,0xF6,0xFA,0xF5,'/','!',0xA2,0xA3,
     /*51-60*/  '$','%','^','&','*','(',')','_','+',0,
     /*61-70*/  'Q','W','E','R','T','Y','U','I','O','P',
     /*71-80*/  '{','}','|','A','S','D','F','G','H','J',
     /*81-90*/  'K','L',':','"','Z','X','C','V','B','N',
     /*91-100*/ 'M','<','>','?','@','~','#',0,  0,  APPMGR_KEYBOARD_ACTION_PAGE_UP,
     /*101-110*/APPMGR_KEYBOARD_ACTION_PAGE_DOWN,  APPMGR_KEYBOARD_ACTION_HOME,  APPMGR_KEYBOARD_ACTION_END,  0,  0,  0,  0,  0,  0,  APPMGR_KEYBOARD_ACTION_F1,
     /*111-120*/APPMGR_KEYBOARD_ACTION_F2,  APPMGR_KEYBOARD_ACTION_F3,  APPMGR_KEYBOARD_ACTION_F4,  APPMGR_KEYBOARD_ACTION_F5,  APPMGR_KEYBOARD_ACTION_F6,  APPMGR_KEYBOARD_ACTION_F7,  APPMGR_KEYBOARD_ACTION_F8,  APPMGR_KEYBOARD_ACTION_F9,  APPMGR_KEYBOARD_ACTION_F10,  APPMGR_KEYBOARD_ACTION_F11,
     /*121-130*/APPMGR_KEYBOARD_ACTION_F12,  APPMGR_KEYBOARD_ACTION_INSERT,  0,  0,  0,  0,  0,  0,  0,  0,
     /*131-140*/0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
     /*141-150*/0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
     /*151-160*/0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
     /*161-170*/0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
     /*171-180*/0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
     /*181-190*/0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
     /*190-192*/0,  0,  0},
    /* Caps lock ON table */
    {/*1-10*/   '1','2','3','4','5','6','7','8','9','0',
     /*11-20*/  '-','=',8,  'Q','W','E','R','T','Y','U',
     /*21-30*/  'I','O','P','[',']','\\','A','S','D','F',
     /*31-40*/  'G','H','J','K','L',';','\'','z','x','c',
     /*41-50*/  'v','b','n','m',',','.','/','!',0xA2,0xA3,
     /*51-60*/  '$','%','^','&','*','(',')','_','+',0,
     /*61-70*/  '/',0x27,0xF7,0xF8,0xE0,0xE8,0xE5,0xEF,0xED,0xF4,
     /*71-80*/  '{','}','|',0xF9,0xE3,0xE2,0xEB,0xF2,0xE9,0xE7,
     /*81-90*/  0xEC,0xEA,0xF3,'"',0xE6,0xF1,0xE1,0xE4,0xF0,0xEE,
     /*91-100*/ 0xF6,0xFA,0xF5,'?','@','~','#',0,  0,  APPMGR_KEYBOARD_ACTION_PAGE_UP,
     /*101-110*/APPMGR_KEYBOARD_ACTION_PAGE_DOWN,  APPMGR_KEYBOARD_ACTION_HOME,  APPMGR_KEYBOARD_ACTION_END,  0,  0,  0,  0,  0,  0,  APPMGR_KEYBOARD_ACTION_F1,
     /*111-120*/APPMGR_KEYBOARD_ACTION_F2,  APPMGR_KEYBOARD_ACTION_F3,  APPMGR_KEYBOARD_ACTION_F4,  APPMGR_KEYBOARD_ACTION_F5,  APPMGR_KEYBOARD_ACTION_F6,  APPMGR_KEYBOARD_ACTION_F7,  APPMGR_KEYBOARD_ACTION_F8,  APPMGR_KEYBOARD_ACTION_F9,  APPMGR_KEYBOARD_ACTION_F10,  APPMGR_KEYBOARD_ACTION_F11,
     /*121-130*/APPMGR_KEYBOARD_ACTION_F12,  APPMGR_KEYBOARD_ACTION_INSERT,  0,  0,  0,  0,  0,  0,  0,  0,
     /*131-140*/0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
     /*141-150*/0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
     /*151-160*/0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
     /*161-170*/0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
     /*171-180*/0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
     /*181-190*/0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
     /*190-192*/0,  0,  0}
};

/* Keyboard translation map (English) for the PC keyboard (basically Open.... with F keys + insert).
Arabic translation, see:
http:iiwww.microsoft.com/globaldev/keyboards/keyboards.asp 
http:iiwww.unicode.org/Public/MAPPINGS/ISO8859/
*/
static APPMGR_KEYBOARD_MAPPING_TABLE PCKbd_ara = {
    {{'a','r','a'}},
    ' ',
    /* Table entry 0 is char for EV_IR_KEYBOARD_KEY_001, entry 192 is char for EV_IR_KEYBOARD_KEY_193 */
    /* Caps lock OFF table */
    {/*1-10*/   '1','2','3','4','5','6','7','8','9','0',
     /*11-20*/  '-','=',8,  0xD6,0xD5,0xCB,0xE2,0xE1,0xDA,0xD9,
     /*21-30*/  0xE7,0xCE,0xCD,0xCC,0xCF,'\\',0xD4,0xD3,0xEA,0xC8, 
     /*31-40*/  0xE4,0xC7,0xCA,0xE6,0xE5,0xE3,0xD7,0xC6,0xC1,0xC4,
     /*41-50*/  0xD1,0,0xE9,0xC9,0xE8,0xD2,0xD8,'!','@','#',
     /*51-60*/  '$','%','^','&','*',')','(','_','+',0,
     /*61-70*/  0xEE,0xEB,0xEF,0xEC,0,0xC5,0x60,0xF7,0xD7,0xBB,
     /*71-80*/  '<','>','|',0xF0,0xED,']','[',0,0xC3,0xE0,
     /*81-90*/  0xAC,'/',':','"','~',0xF2,'}','{',0,0xC2,
     /*91-100*/ '\'',',','.',0xBF,'@','~','#',0,  0,  APPMGR_KEYBOARD_ACTION_PAGE_UP,
     /*101-110*/APPMGR_KEYBOARD_ACTION_PAGE_DOWN,  APPMGR_KEYBOARD_ACTION_HOME,  APPMGR_KEYBOARD_ACTION_END,  0,  0,  0,  0,  0,  0,  APPMGR_KEYBOARD_ACTION_F1,
     /*111-120*/APPMGR_KEYBOARD_ACTION_F2,  APPMGR_KEYBOARD_ACTION_F3,  APPMGR_KEYBOARD_ACTION_F4,  APPMGR_KEYBOARD_ACTION_F5,  APPMGR_KEYBOARD_ACTION_F6,  APPMGR_KEYBOARD_ACTION_F7,  APPMGR_KEYBOARD_ACTION_F8,  APPMGR_KEYBOARD_ACTION_F9,  APPMGR_KEYBOARD_ACTION_F10,  APPMGR_KEYBOARD_ACTION_F11,
     /*121-130*/APPMGR_KEYBOARD_ACTION_F12,  APPMGR_KEYBOARD_ACTION_INSERT,  0,  0,  0,  0,  0,  0,  0,  0,
     /*131-140*/0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
     /*141-150*/0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
     /*151-160*/0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
     /*161-170*/0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
     /*171-180*/0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
     /*181-190*/0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
     /*190-192*/0,  0,  0},
    /* Caps lock ON table */
    {/*1-10*/   '1','2','3','4','5','6','7','8','9','0',
     /*11-20*/  '-','=',8,  0xD6,0xD5,0xCB,0xE2,0xE1,0xDA,0xD9,
     /*21-30*/  0xE7,0xCE,0xCD,0xCC,0xCF,'\\',0xD4,0xD3,0xEA,0xC8, 
     /*31-40*/  0xE4,0xC7,0xCA,0xE6,0xE5,0xE3,0xD7,0xC6,0xC1,0xC4,
     /*41-50*/  0xD1,0,0xE9,0xC9,0xE8,0xD2,0xD8,'!','@','#',
     /*51-60*/  '$','%','^','&','*',')','(','_','+',0,
     /*61-70*/  0xEE,0xEB,0xEF,0xEC,0,0xC5,0x60,0xF7,0xD7,0xBB,
     /*71-80*/  '<','>','|',0xF0,0xED,']','[',0,0xC3,0xE0,
     /*81-90*/  0xAC,'/',':','"','~',0xF2,'}','{',0,0xC2,
     /*91-100*/ '\'',',','.',0xBF,'@','~','#',0,  0,  APPMGR_KEYBOARD_ACTION_PAGE_UP,
     /*101-110*/APPMGR_KEYBOARD_ACTION_PAGE_DOWN,  APPMGR_KEYBOARD_ACTION_HOME,  APPMGR_KEYBOARD_ACTION_END,  0,  0,  0,  0,  0,  0,  APPMGR_KEYBOARD_ACTION_F1,
     /*111-120*/APPMGR_KEYBOARD_ACTION_F2,  APPMGR_KEYBOARD_ACTION_F3,  APPMGR_KEYBOARD_ACTION_F4,  APPMGR_KEYBOARD_ACTION_F5,  APPMGR_KEYBOARD_ACTION_F6,  APPMGR_KEYBOARD_ACTION_F7,  APPMGR_KEYBOARD_ACTION_F8,  APPMGR_KEYBOARD_ACTION_F9,  APPMGR_KEYBOARD_ACTION_F10,  APPMGR_KEYBOARD_ACTION_F11,
     /*121-130*/APPMGR_KEYBOARD_ACTION_F12,  APPMGR_KEYBOARD_ACTION_INSERT,  0,  0,  0,  0,  0,  0,  0,  0,
     /*131-140*/0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
     /*141-150*/0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
     /*151-160*/0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
     /*161-170*/0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
     /*171-180*/0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
     /*181-190*/0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
     /*190-192*/0,  0,  0},
};

/* keyboard rusians */
static APPMGR_KEYBOARD_MAPPING_TABLE PCKbd_rus = {
    {{'r','u','s'}},
    ' ',
    /* Table entry 0 is char for EV_IR_KEYBOARD_KEY_001, entry 192 is char for EV_IR_KEYBOARD_KEY_193 */
    /* Caps lock OFF table */
    {/*1-10*/   '1','2','3','4','5','6','7','8','9','0',
     /*11-20*/  '-','=',8,  0xD9,0xE6,0xE3,0xDA,0xD5,0xDD,0xD3,
     /*21-30*/  0xE8,0xE9,0xED,0xE5,0xEA,0x5C,0xE4,0xEB,0xD2,0xD0, 
     /*31-40*/  0xDF,0xE0,0xDE,0xDB,0xD4,0xD6,0xED,0xEF,0xE7,0xE1,
     /*41-50*/  0xDC,0xD8,0xE2,0xEC,0xEA,0xEE,0x2E,0x21,0x40,0x23,
     /*51-60*/  0x24,0x25,0x26,0x2F,0x2A,0x29,0x28,0x5F,0x2B,0,
     /*61-70*/  0xB9,0xC6,0xC3,0xBA,0xB5,0xBD,0xB3,0xC8,0xC9,0xCD,
     /*71-80*/  0xC5,0xCA,0x5C,0xC4,0xCB,0xB2,0xB0,0xBF,0xC0,0xBE,
     /*81-90*/  0xBB,0xB4,0xB6,0xCD,0xCF,0xC7,0xC1,0xBC,0xB8,0xC2,
     /*91-100*/ 0xCC,0xCA,0xCE,0x2C,'@','~','#',0,  0,  APPMGR_KEYBOARD_ACTION_PAGE_UP,
     /*101-110*/APPMGR_KEYBOARD_ACTION_PAGE_DOWN,  APPMGR_KEYBOARD_ACTION_HOME,  APPMGR_KEYBOARD_ACTION_END,  0,  0,  0,  0,  0,  0,  APPMGR_KEYBOARD_ACTION_F1,
     /*111-120*/APPMGR_KEYBOARD_ACTION_F2,  APPMGR_KEYBOARD_ACTION_F3,  APPMGR_KEYBOARD_ACTION_F4,  APPMGR_KEYBOARD_ACTION_F5,  APPMGR_KEYBOARD_ACTION_F6,  APPMGR_KEYBOARD_ACTION_F7,  APPMGR_KEYBOARD_ACTION_F8,  APPMGR_KEYBOARD_ACTION_F9,  APPMGR_KEYBOARD_ACTION_F10,  APPMGR_KEYBOARD_ACTION_F11,
     /*121-130*/APPMGR_KEYBOARD_ACTION_F12,  APPMGR_KEYBOARD_ACTION_INSERT,  0,  0,  0,  0,  0,  0,  0,  0,
     /*131-140*/0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
     /*141-150*/0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
     /*151-160*/0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
     /*161-170*/0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
     /*171-180*/0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
     /*181-190*/0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
     /*190-192*/0,  0,  0},
    /* Caps lock ON table */
    {/*1-10*/   '1','2','3','4','5','6','7','8','9','0',
     /*11-20*/  '-','=',8,  0xB9,0xC6,0xC3,0xBA,0xB5,0xBD,0xB3,
     /*21-30*/  0xC8,0xC9,0xCD,0xC5,0xCA,0x5C,0xC4,0xCB,0xB2,0xB0,
     /*31-40*/  0xBF,0xC0,0xBE,0xBB,0xB4,0xB6,0xCD,0xCF,0xC7,0xC1,
     /*41-50*/  0xBC,0xB8,0xC2,0xCC,0xCA,0xCE,0x2E,'!',0xA2,0xA3,
     /*51-60*/  '$','%','^','&','*','(',')','_','+',0,
     /*61-70*/  0xD9,0xE6,0xE3,0xDA,0xD5,0xDD,0xD3,0xE8,0xE9,0xED,
     /*71-80*/  0xE5,0xEA,0x5C,0xE4,0xEB,0xD2,0xD0,0xDF,0xE0,0xDE,
     /*81-90*/  0xDB,0xD4,0xD6,0xED,0xEF,0xE7,0xE1,0xDC,0xD8,0xE2,
     /*91-100*/ 0xEC,0xEA,0xEE,0x2C,'@','~','#',0,  0,  APPMGR_KEYBOARD_ACTION_PAGE_UP,
     /*101-110*/APPMGR_KEYBOARD_ACTION_PAGE_DOWN,  APPMGR_KEYBOARD_ACTION_HOME,  APPMGR_KEYBOARD_ACTION_END,  0,  0,  0,  0,  0,  0,  APPMGR_KEYBOARD_ACTION_F1,
     /*111-120*/APPMGR_KEYBOARD_ACTION_F2,  APPMGR_KEYBOARD_ACTION_F3,  APPMGR_KEYBOARD_ACTION_F4,  APPMGR_KEYBOARD_ACTION_F5,  APPMGR_KEYBOARD_ACTION_F6,  APPMGR_KEYBOARD_ACTION_F7,  APPMGR_KEYBOARD_ACTION_F8,  APPMGR_KEYBOARD_ACTION_F9,  APPMGR_KEYBOARD_ACTION_F10,  APPMGR_KEYBOARD_ACTION_F11,
     /*121-130*/APPMGR_KEYBOARD_ACTION_F12,  APPMGR_KEYBOARD_ACTION_INSERT,  0,  0,  0,  0,  0,  0,  0,  0,
     /*131-140*/0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
     /*141-150*/0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
     /*151-160*/0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
     /*161-170*/0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
     /*171-180*/0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
     /*181-190*/0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
     /*190-192*/0,  0,  0}
};

/* key maps */
static const APPMGR_KEYBOARD_MAPPING_TABLE *PCeng_heb_mappings[] = {&PCKbd_eng, &PCKbd_heb};
static const APPMGR_KEYBOARD_MAPPING_TABLE *PCara_rus_mappings[] = {&PCKbd_ara, &PCKbd_rus};

APPMGR_KEYBOARD PCeng_heb = {
    (const UBYTE *)"keyboard1",
    PCeng_heb_mappings,
    sizeof(PCeng_heb_mappings) / sizeof(APPMGR_KEYBOARD_MAPPING_TABLE *)
};

APPMGR_KEYBOARD PCara_rus = {
    (const UBYTE *)"keyboard2",
    PCara_rus_mappings,
    sizeof(PCeng_heb_mappings) / sizeof(APPMGR_KEYBOARD_MAPPING_TABLE *)
};

