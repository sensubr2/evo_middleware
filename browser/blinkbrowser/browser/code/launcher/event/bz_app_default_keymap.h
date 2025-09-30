/**********************************************************************
*
* Copyright (c) Cisco Systems Inc. 2016
*
* P R O P R I E T A R Y  &  C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with any other
* associated intellectual property rights are vested in Cisco Systems and may
* not be used except in accordance with the terms of the license that you have
* entered into with Cisco Systems Inc.. Use of this material without an express
* license from Cisco Systems Inc. shall be an infringement of copyright and any
* other intellectual property rights that may be incorporated with this
* material.
*
***********************************************************************
*
* Project Name     : blink
* Task/Module Name :
* File Name        : bz_app_default_keymap.h
* Author           : Anbalagan Rajagopal
* Description      :
*
***********************************************************************/
#ifndef BROWSER_CODE_LAUNCHER_EVENT_BZ_APP_DEFAULT_KEYMAP_H_
#define BROWSER_CODE_LAUNCHER_EVENT_BZ_APP_DEFAULT_KEYMAP_H_

#ifndef BLAZE_APP_DEFAULT_KEY_MAPPING
#ifdef FEATURE_CMAF_2_0
#define BLAZE_APP_DEFAULT_KEY_MAPPING \
    {HDI_EV_IR_KEY_SELECT,         VKEY_RETURN,         13}, \
    {HDI_EV_IR_KEY_CANCEL,         VKEY_BROWSER_BACK,    0}, \
    {HDI_EV_IR_KEY_UP,             VKEY_UP,              0}, \
    {HDI_EV_IR_KEY_DOWN,           VKEY_DOWN,            0}, \
    {HDI_EV_IR_KEY_LEFT,           VKEY_LEFT,            0}, \
    {HDI_EV_IR_KEY_RIGHT,          VKEY_RIGHT,           0}, \
    {HDI_EV_IR_KEY_ZERO,           VKEY_0,              48}, \
    {HDI_EV_IR_KEY_ONE,            VKEY_1,              49}, \
    {HDI_EV_IR_KEY_TWO,            VKEY_2,              50}, \
    {HDI_EV_IR_KEY_THREE,          VKEY_3,              51}, \
    {HDI_EV_IR_KEY_FOUR,           VKEY_4,              52}, \
    {HDI_EV_IR_KEY_FIVE,           VKEY_5,              53}, \
    {HDI_EV_IR_KEY_SIX,            VKEY_6,              54}, \
    {HDI_EV_IR_KEY_SEVEN,          VKEY_7,              55}, \
    {HDI_EV_IR_KEY_EIGHT,          VKEY_8,              56}, \
    {HDI_EV_IR_KEY_NINE,           VKEY_9,              57}, \
    {HDI_EV_IR_KEY_GUIDE,          VKEY_TV_GUIDE,        0}, \
    {HDI_EV_IR_KEY_RED,            VKEY_TV_RED,          0}, \
    {HDI_EV_IR_KEY_GREEN,          VKEY_TV_GREEN,        0}, \
    {HDI_EV_IR_KEY_YELLOW,         VKEY_TV_YELLOW,       0}, \
    {HDI_EV_IR_KEY_BLUE,           VKEY_TV_BLUE,         0}, \
    {HDI_EV_IR_KEY_PLAY,           VKEY_TV_PLAY,         0}, \
    {HDI_EV_IR_KEY_PAUSE,          VKEY_PAUSE,           0}, \
    {HDI_EV_IR_KEY_STOP,           VKEY_TV_STOP,         0}, \
    {HDI_EV_IR_KEY_RECORD,         VKEY_TV_RECORD,       0}, \
    {HDI_EV_IR_KEY_FASTFORWARD,    VKEY_TV_FAST_FWD,     0}, \
    {HDI_EV_IR_KEY_REWIND,         VKEY_TV_REWIND,       0}, \
    {HDI_EV_IR_KEY_MENU,           VKEY_TV_MENU,         0}, \
    {HDI_EV_IR_KEY_INFO,           VKEY_TV_INFO,         0}, \
    {HDI_EV_IR_KEY_CHAN_UP,        VKEY_TV_CHANNEL_UP,   0}, \
    {HDI_EV_IR_KEY_CHAN_DN,        VKEY_TV_CHANNEL_DOWN, 0}, \
    {HDI_EV_IR_KEY_VOLUME_UP,      VKEY_TV_VOLUME_UP,    0}, \
    {HDI_EV_IR_KEY_VOLUME_DN,      VKEY_TV_VOLUME_DOWN,  0}, \
    {HDI_EV_IR_KEY_MUTE,           VKEY_TV_VOLUME_MUTE,  0}
#else
#define BLAZE_APP_DEFAULT_KEY_MAPPING \
    {EV_IR_KEY_SELECT,            VKEY_RETURN,         13}, \
    {EV_IR_KEY_CANCEL,            VKEY_BROWSER_BACK,    0}, \
    {EV_IR_KEY_UP,                VKEY_UP,              0}, \
    {EV_IR_KEY_DOWN,              VKEY_DOWN,            0}, \
    {EV_IR_KEY_LEFT,              VKEY_LEFT,            0}, \
    {EV_IR_KEY_RIGHT,             VKEY_RIGHT,           0}, \
    {EV_IR_KEY_ZERO,              VKEY_0,              48}, \
    {EV_IR_KEY_ONE,               VKEY_1,              49}, \
    {EV_IR_KEY_TWO,               VKEY_2,              50}, \
    {EV_IR_KEY_THREE,             VKEY_3,              51}, \
    {EV_IR_KEY_FOUR,              VKEY_4,              52}, \
    {EV_IR_KEY_FIVE,              VKEY_5,              53}, \
    {EV_IR_KEY_SIX,               VKEY_6,              54}, \
    {EV_IR_KEY_SEVEN,             VKEY_7,              55}, \
    {EV_IR_KEY_EIGHT,             VKEY_8,              56}, \
    {EV_IR_KEY_NINE,              VKEY_9,              57}, \
    {EV_IR_KEY_GUIDE,             VKEY_TV_GUIDE,        0}, \
    {EV_IR_KEY_RED,               VKEY_TV_RED,          0}, \
    {EV_IR_KEY_GREEN,             VKEY_TV_GREEN,        0}, \
    {EV_IR_KEY_YELLOW,            VKEY_TV_YELLOW,       0}, \
    {EV_IR_KEY_BLUE,              VKEY_TV_BLUE,         0}, \
    {EV_IR_KEY_PLAY,              VKEY_TV_PLAY,         0}, \
    {EV_IR_KEY_PAUSE,             VKEY_PAUSE,           0}, \
    {EV_IR_KEY_STOP,              VKEY_TV_STOP,         0}, \
    {EV_IR_KEY_RECORD,            VKEY_TV_RECORD,       0}, \
    {EV_IR_KEY_FASTFORWARD,       VKEY_TV_FAST_FWD,     0}, \
    {EV_IR_KEY_REWIND,            VKEY_TV_REWIND,       0}, \
    {EV_IR_KEY_MENU,              VKEY_TV_MENU,         0}, \
    {EV_IR_KEY_INFO,              VKEY_TV_INFO,         0}, \
    {EV_IR_KEY_CHANNEL_UP,        VKEY_TV_CHANNEL_UP,   0}, \
    {EV_IR_KEY_CHANNEL_DN,        VKEY_TV_CHANNEL_DOWN, 0}, \
    {EV_IR_KEY_VOLUME_UP,         VKEY_TV_VOLUME_UP,    0}, \
    {EV_IR_KEY_VOLUME_DN,         VKEY_TV_VOLUME_DOWN,  0}, \
    {EV_IR_KEY_MUTE,              VKEY_TV_VOLUME_MUTE,  0}
#endif
#endif
#endif  // BROWSER_CODE_LAUNCHER_EVENT_BZ_APP_DEFAULT_KEYMAP_H_

