/*****************************************************************************
*  Project Name        :  EPG 2.1
*  File Name           :  keycode.h
*  Author              :  Alex Ousherovich@NDR
*  Originated          :  November 1997
*  Description         :  7.0 BSKYB RC 6 Code table
******************************************************************************
*	Last Modification  (Ref. PVCS for Modification History)
*	-------------------------------------------------------
*	$Revision:   1.0  $$Author:   nel-al  $$Date:   May 24 2004 14:51:16  $
******************************************************************************/
#ifndef	__KEYCODE_H__
#define	__KEYCODE_H__

#define KEY_ZERO                       0x0030
#define KEY_ONE                        0x0031
#define KEY_TWO                        0x0032
#define KEY_THREE                      0x0033
#define KEY_FOUR                       0x0034
#define KEY_FIVE                       0x0035
#define KEY_SIX                        0x0036
#define KEY_SEVEN                      0x0037
#define KEY_EIGHT                      0x0038
#define KEY_NINE                       0x0039
#define KEY_PREVIOUS_PROGRAM           0x0502
#define KEY_POWER                      0x0100
#define KEY_CHANNEL_UP                 0x0501
#define KEY_CHANNEL_DOWN               0x0500
#define KEY_RSVD_01                    0x0082
#define KEY_RSVD_02                    0x0083
#define KEY_RSVD_03                    0x0084
#define KEY_RSVD_04                    0x0085
#define KEY_RSVD_05                    0x0086
#define KEY_RSVD_06                    0x0087
#define KEY_RSVD_07                    0x0088
#define KEY_RSVD_08                    0x0089
#define KEY_RSVD_09                    0x008a
#define KEY_RSVD_10                    0x008b
#define KEY_RSVD_11                    0x0900
#define KEY_RSVD_12                    0x0901
#define KEY_RSVD_13                    0x0902
#define KEY_RSVD_14                    0x0903
#define KEY_RSVD_15                    0x0904
#define KEY_TXT_ONOFF                  0x001b
#define KEY_BATTERY_LOW                0x0080
#define KEY_STEP_UP                    0x000b		 /* KEY_UP_ARROW_CODE      */
#define KEY_STEP_DOWN                  0x000a		 /* KEY_DOWN_ARROW_CODE    */
#define KEY_STEP_LEFT                  0x0008		 /* KEY_LEFT_ARROW_CODE    */
#define KEY_STEP_RIGHT                 0x0009		 /* KEY_RIGHT_ARROW_CODE   */
#define KEY_SELECT                     0x000d		 /* KEY_ENTER_CODE         */
#define KEY_RED                        0x001c
#define KEY_GREEN                      0x001d
#define KEY_YELLOW                     0x001f
#define KEY_BLUE                       0x001e
#define KEY_BOX_OFFICE                 0x0700
#define KEY_CUSTOMER_SERVICES          0x0702
#define KEY_PARENT_CONTROL             0x0604
#define KEY_SAT                        0x0108
#define KEY_HELP                       0x0001
#define KEY_BACKUP                     0x000e
#define KEY_TV                         0x0900
#define KEY_INSERT                     0x0016
#define KEY_HOME                       0x0004
#define KEY_DELETE                     0x0014
#define KEY_END                        0x0007
#define KEY_PAGE_UP                    0x0005
#define KEY_PAGE_DOWN                  0x0006
#define KEY_ESC                        0x000c
#define KEY_TAB                        0x0098
#define KEY_RETURN                     0x009a
#define KEY_BACKSPACE                  0x0099
#define KEY_SPACE                      0x0020
#define KEY_LC_A                       0x0061
#define KEY_LC_B                       0x0062
#define KEY_LC_C                       0x0063
#define KEY_LC_D                       0x0064
#define KEY_LC_E                       0x0065
#define KEY_LC_F                       0x0066
#define KEY_LC_G                       0x0067
#define KEY_LC_H                       0x0068
#define KEY_LC_I                       0x0069
#define KEY_LC_J                       0x006a
#define KEY_LC_K                       0x006b
#define KEY_LC_L                       0x006c
#define KEY_LC_M                       0x006d
#define KEY_LC_N                       0x006e
#define KEY_LC_O                       0x006f
#define KEY_LC_P                       0x0070
#define KEY_LC_Q                       0x0071
#define KEY_LC_R                       0x0072
#define KEY_LC_S                       0x0073
#define KEY_LC_T                       0x0074
#define KEY_LC_U                       0x0075
#define KEY_LC_V                       0x0076
#define KEY_LC_W                       0x0077
#define KEY_LC_X                       0x0078
#define KEY_LC_Y                       0x0079
#define KEY_LC_Z                       0x007a
#define KEY_UC_A                       0x0041
#define KEY_UC_B                       0x0042
#define KEY_UC_C                       0x0043
#define KEY_UC_D                       0x0044
#define KEY_UC_E                       0x0045
#define KEY_UC_F                       0x0046
#define KEY_UC_G                       0x0047
#define KEY_UC_H                       0x0048
#define KEY_UC_I                       0x0049
#define KEY_UC_J                       0x004a
#define KEY_UC_K                       0x004b
#define KEY_UC_L                       0x004c
#define KEY_UC_M                       0x004d
#define KEY_UC_N                       0x004e
#define KEY_UC_O                       0x004f
#define KEY_UC_P                       0x0050
#define KEY_UC_Q                       0x0051
#define KEY_UC_R                       0x0052
#define KEY_UC_S                       0x0053
#define KEY_UC_T                       0x0054
#define KEY_UC_U                       0x0055
#define KEY_UC_V                       0x0056
#define KEY_UC_W                       0x0057
#define KEY_UC_X                       0x0058
#define KEY_UC_Y                       0x0059
#define KEY_UC_Z                       0x005a
#define KEY_INFO                       0x0002
#define KEY_MORE                       KEY_INFO
#define KEY_TV_GUIDE                   0x0600
#define KEY_EURO                       0x0081
#define KEY_EXCLAMATION_MARK           0x0021
#define KEY_DOUBLE_QUOTE               0x0022
#define KEY_POUND                      0x0023
#define KEY_DOLLAR                     0x0024
#define KEY_PERCENT                    0x0025
#define KEY_CARET                      0x005e
#define KEY_AMPERSAND                  0x0026
#define KEY_ASTERISK                   0x002a
#define KEY_OPEN_BRACKET               0x0028
#define KEY_CLOSE_BRACKET              0x0029
#define KEY_UNDERSCORE                 0x005f
#define KEY_MINUS                      0x002d
#define KEY_PLUS                       0x002b
#define KEY_EQUALS                     0x003d
#define KEY_OPEN_CURLY_BRACKET         0x007b
#define KEY_CLOSE_CURLY_BRACKET        0x007d
#define KEY_OPEN_SQUARE_BRACKET        0x005b
#define KEY_CLOSE_SQUARE_BRACKET       0x005d
#define KEY_COLON                      0x003a
#define KEY_SEMICOLON                  0x003b
#define KEY_AT                         0x0040
#define KEY_SINGLE_QUOTE               0x0027
#define KEY_TILDE                      0x007e
#define KEY_HASH                       0x0023
#define KEY_LESS_THAN                  0x003c
#define KEY_GREATER_THAN               0x003e
#define KEY_COMMA                      0x002c
#define KEY_DOT                        0x002e
#define KEY_QUESTION                   0x003f
#define KEY_FORWARD_SLASH              0x002f
#define KEY_BACK_SLASH                 0x005c
#define KEY_PIPE                       0x007c
#define KEY_BACK_TICK                  0x0060
#define KEY_SERVICE                    0x0802
#define KEY_INTERACTIVE                KEY_SERVICE
#define KEY_UNUSED                     0x0000

/* temp - TODO: - change to the right codes when the final remote and related information is available */
#define KEY_PAUSE                      0x0012
#define KEY_RECORD                     0x0013
#define KEY_PLAY                       0x0011
#define KEY_STOP                       0x0010
#define KEY_REWIND                     0x009f
#define KEY_FAST_FORWARD               0x009e

/*}}}  */

#endif											 /* __KEYCODE_H__ */
