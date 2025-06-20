/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Karakatoa
*  Task/Module Name    :  VM native methods
*  File Name           :  keycodes.h
*  Author              :  James Wilson
*  Originated          :  
*
*  Description         :  Definitions of AWT & HAVi key codes
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   WILSONJ  $$Date:   Apr 08 2002 17:36:12  $
*
******************************************************************************/

#define AWT_KEY_FIRST  400
#define AWT_KEY_LAST  402
#define AWT_KEY_TYPED  KEY_FIRST
#define AWT_KEY_PRESSED  1 + KEY_FIRST
#define AWT_KEY_RELEASED  2 + KEY_FIRST
#define AWT_VK_ENTER  '\n'
#define AWT_VK_BACK_SPACE  '\b'
#define AWT_VK_TAB  '\t'
#define AWT_VK_CANCEL  0x03
#define AWT_VK_CLEAR  0x0C
#define AWT_VK_SHIFT  0x10
#define AWT_VK_CONTROL  0x11
#define AWT_VK_ALT  0x12
#define AWT_VK_PAUSE  0x13
#define AWT_VK_CAPS_LOCK  0x14
#define AWT_VK_ESCAPE  0x1B
#define AWT_VK_SPACE  0x20
#define AWT_VK_PAGE_UP  0x21
#define AWT_VK_PAGE_DOWN  0x22
#define AWT_VK_END  0x23
#define AWT_VK_HOME  0x24
#define AWT_VK_LEFT  0x25
#define AWT_VK_UP  0x26
#define AWT_VK_RIGHT  0x27
#define AWT_VK_DOWN  0x28
#define AWT_VK_COMMA  0x2C
#define AWT_VK_PERIOD  0x2E
#define AWT_VK_SLASH  0x2F
#define AWT_VK_0  0x30
#define AWT_VK_1  0x31
#define AWT_VK_2  0x32
#define AWT_VK_3  0x33
#define AWT_VK_4  0x34
#define AWT_VK_5  0x35
#define AWT_VK_6  0x36
#define AWT_VK_7  0x37
#define AWT_VK_8  0x38
#define AWT_VK_9  0x39
#define AWT_VK_SEMICOLON  0x3B
#define AWT_VK_EQUALS  0x3D
#define AWT_VK_A  0x41
#define AWT_VK_B  0x42
#define AWT_VK_C  0x43
#define AWT_VK_D  0x44
#define AWT_VK_E  0x45
#define AWT_VK_F  0x46
#define AWT_VK_G  0x47
#define AWT_VK_H  0x48
#define AWT_VK_I  0x49
#define AWT_VK_J  0x4A
#define AWT_VK_K  0x4B
#define AWT_VK_L  0x4C
#define AWT_VK_M  0x4D
#define AWT_VK_N  0x4E
#define AWT_VK_O  0x4F
#define AWT_VK_P  0x50
#define AWT_VK_Q  0x51
#define AWT_VK_R  0x52
#define AWT_VK_S  0x53
#define AWT_VK_T  0x54
#define AWT_VK_U  0x55
#define AWT_VK_V  0x56
#define AWT_VK_W  0x57
#define AWT_VK_X  0x58
#define AWT_VK_Y  0x59
#define AWT_VK_Z  0x5A
#define AWT_VK_OPEN_BRACKET  0x5B
#define AWT_VK_BACK_SLASH  0x5C
#define AWT_VK_CLOSE_BRACKET  0x5D
#define AWT_VK_NUMPAD0  0x60
#define AWT_VK_NUMPAD1  0x61
#define AWT_VK_NUMPAD2  0x62
#define AWT_VK_NUMPAD3  0x63
#define AWT_VK_NUMPAD4  0x64
#define AWT_VK_NUMPAD5  0x65
#define AWT_VK_NUMPAD6  0x66
#define AWT_VK_NUMPAD7  0x67
#define AWT_VK_NUMPAD8  0x68
#define AWT_VK_NUMPAD9  0x69
#define AWT_VK_MULTIPLY  0x6A
#define AWT_VK_ADD  0x6B
#define AWT_VK_SEPARATER  0x6C
#define AWT_VK_SUBTRACT  0x6D
#define AWT_VK_DECIMAL  0x6E
#define AWT_VK_DIVIDE  0x6F
#define AWT_VK_F1  0x70
#define AWT_VK_F2  0x71
#define AWT_VK_F3  0x72
#define AWT_VK_F4  0x73
#define AWT_VK_F5  0x74
#define AWT_VK_F6  0x75
#define AWT_VK_F7  0x76
#define AWT_VK_F8  0x77
#define AWT_VK_F9  0x78
#define AWT_VK_F10  0x79
#define AWT_VK_F11  0x7A
#define AWT_VK_F12  0x7B
#define AWT_VK_DELETE  0x7F
#define AWT_VK_NUM_LOCK  0x90
#define AWT_VK_SCROLL_LOCK  0x91
#define AWT_VK_PRINTSCREEN  0x9A
#define AWT_VK_INSERT  0x9B
#define AWT_VK_HELP  0x9C
#define AWT_VK_META  0x9D
#define AWT_VK_BACK_QUOTE  0xC0
#define AWT_VK_QUOTE  0xDE
#define AWT_VK_FINAL  0x18
#define AWT_VK_CONVERT  0x1C
#define AWT_VK_NONCONVERT  0x1D
#define AWT_VK_ACCEPT  0x1E
#define AWT_VK_MODECHANGE  0x1F
#define AWT_VK_KANA  0x15
#define AWT_VK_KANJI  0x19
#define AWT_VK_UNDEFINED  0x0

#define HAVI_RC_FIRST AWT_KEY_FIRST
#define HAVI_VK_COLORED_KEY_0 AWT_KEY_LAST + 1
#define HAVI_VK_COLORED_KEY_1 HAVI_VK_COLORED_KEY_0 + 1
#define HAVI_VK_COLORED_KEY_2 HAVI_VK_COLORED_KEY_1 + 1
#define HAVI_VK_COLORED_KEY_3 HAVI_VK_COLORED_KEY_2 + 1
#define HAVI_VK_COLORED_KEY_4 HAVI_VK_COLORED_KEY_3 + 1
#define HAVI_VK_COLORED_KEY_5 HAVI_VK_COLORED_KEY_4 + 1
#define HAVI_VK_POWER HAVI_VK_COLORED_KEY_5 + 1
#define HAVI_VK_DIMMER HAVI_VK_POWER + 1
#define HAVI_VK_WINK HAVI_VK_DIMMER + 1
#define HAVI_VK_REWIND HAVI_VK_WINK + 1
#define HAVI_VK_STOP HAVI_VK_REWIND + 1
#define HAVI_VK_PAUSE HAVI_VK_STOP + 1
#define HAVI_VK_EJECT_TOGGLE HAVI_VK_PAUSE + 1
#define HAVI_VK_PLAY HAVI_VK_EJECT_TOGGLE + 1
#define HAVI_VK_RECORD HAVI_VK_PLAY + 1
#define HAVI_VK_FAST_FWD HAVI_VK_RECORD + 1          
#define HAVI_VK_PLAY_SPEED_UP HAVI_VK_FAST_FWD + 1
#define HAVI_VK_PLAY_SPEED_DOWN HAVI_VK_PLAY_SPEED_UP + 1
#define HAVI_VK_PLAY_SPEED_RESET HAVI_VK_PLAY_SPEED_DOWN + 1
#define HAVI_VK_RECORD_SPEED_NEXT HAVI_VK_PLAY_SPEED_RESET + 1
#define HAVI_VK_GO_TO_START HAVI_VK_RECORD_SPEED_NEXT + 1
#define HAVI_VK_GO_TO_END HAVI_VK_GO_TO_START + 1
#define HAVI_VK_TRACK_PREV HAVI_VK_GO_TO_END + 1
#define HAVI_VK_TRACK_NEXT HAVI_VK_TRACK_PREV + 1
#define HAVI_VK_RANDOM_TOGGLE HAVI_VK_TRACK_NEXT + 1
#define HAVI_VK_CHANNEL_UP HAVI_VK_RANDOM_TOGGLE + 1
#define HAVI_VK_CHANNEL_DOWN HAVI_VK_CHANNEL_UP + 1
#define HAVI_VK_STORE_FAVORITE_0 HAVI_VK_CHANNEL_DOWN + 1
#define HAVI_VK_STORE_FAVORITE_1 HAVI_VK_STORE_FAVORITE_0 + 1
#define HAVI_VK_STORE_FAVORITE_2 HAVI_VK_STORE_FAVORITE_1 + 1
#define HAVI_VK_STORE_FAVORITE_3 HAVI_VK_STORE_FAVORITE_2 + 1
#define HAVI_VK_RECALL_FAVORITE_0 HAVI_VK_STORE_FAVORITE_3 + 1
#define HAVI_VK_RECALL_FAVORITE_1 HAVI_VK_RECALL_FAVORITE_0 + 1
#define HAVI_VK_RECALL_FAVORITE_2 HAVI_VK_RECALL_FAVORITE_1 + 1
#define HAVI_VK_RECALL_FAVORITE_3 HAVI_VK_RECALL_FAVORITE_2 + 1
#define HAVI_VK_CLEAR_FAVORITE_0 HAVI_VK_RECALL_FAVORITE_3 + 1
#define HAVI_VK_CLEAR_FAVORITE_1 HAVI_VK_CLEAR_FAVORITE_0 + 1
#define HAVI_VK_CLEAR_FAVORITE_2 HAVI_VK_CLEAR_FAVORITE_1 + 1
#define HAVI_VK_CLEAR_FAVORITE_3 HAVI_VK_CLEAR_FAVORITE_2 + 1
#define HAVI_VK_SCAN_CHANNELS_TOGGLE HAVI_VK_CLEAR_FAVORITE_3 + 1
#define HAVI_VK_PINP_TOGGLE HAVI_VK_SCAN_CHANNELS_TOGGLE + 1
#define HAVI_VK_SPLIT_SCREEN_TOGGLE HAVI_VK_PINP_TOGGLE + 1
#define HAVI_VK_DISPLAY_SWAP HAVI_VK_SPLIT_SCREEN_TOGGLE + 1
#define HAVI_VK_SCREEN_MODE_NEXT HAVI_VK_DISPLAY_SWAP + 1
#define HAVI_VK_VIDEO_MODE_NEXT HAVI_VK_SCREEN_MODE_NEXT + 1
#define HAVI_VK_VOLUME_UP HAVI_VK_VIDEO_MODE_NEXT + 1
#define HAVI_VK_VOLUME_DOWN HAVI_VK_VOLUME_UP + 1
#define HAVI_VK_MUTE HAVI_VK_VOLUME_DOWN + 1
#define HAVI_VK_SURROUND_MODE_NEXT HAVI_VK_MUTE + 1
#define HAVI_VK_BALANCE_RIGHT HAVI_VK_SURROUND_MODE_NEXT + 1
#define HAVI_VK_BALANCE_LEFT HAVI_VK_BALANCE_RIGHT + 1
#define HAVI_VK_FADER_FRONT HAVI_VK_BALANCE_LEFT + 1
#define HAVI_VK_FADER_REAR HAVI_VK_FADER_FRONT + 1
#define HAVI_VK_BASS_BOOST_UP HAVI_VK_FADER_REAR + 1
#define HAVI_VK_BASS_BOOST_DOWN HAVI_VK_BASS_BOOST_UP + 1
#define HAVI_VK_HELP HAVI_VK_BASS_BOOST_DOWN + 1
#define HAVI_VK_INFO HAVI_VK_HELP + 1
#define HAVI_VK_GUIDE HAVI_VK_INFO + 1
#define HAVI_VK_TELETEXT HAVI_VK_GUIDE + 1
#define HAVI_VK_SUBTITLE HAVI_VK_TELETEXT + 1
#define HAVI_RC_LAST HAVI_VK_SUBTITLE
