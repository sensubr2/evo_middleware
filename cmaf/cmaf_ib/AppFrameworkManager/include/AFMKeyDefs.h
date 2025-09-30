/**
 *  Copyright (c) Synamedia Limited 2020
 *
 *  P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 *  The copyright of this code and related documentation together with
 *  any other associated intellectual property rights are vested in
 *  Synamedia Limited and may not be used except in accordance with the terms
 *  of the licence that you have entered into with Synamedia Limited.
 *  Use of this material without an express license from Synamedia Limited
 *  shall be an infringement of copyright and any other intellectual
 *  property rights that may be incorporated with this material.
 */


#ifndef __AFMKEYDEFINES_H__
#define __AFMKEYDEFINES_H__


#include "type.h"
#include "hditype.h"
#include "hdievent.h"

/*
 *==============
 * AFMKeyDefs.h
 *==============
 * This file defines list of common Enums, Macros & Structures used for Application Keys.
 */
namespace cmaf_appframeworkmgr {

    /*
     **************************************************************************
     * List of common Enums
     **************************************************************************
     */

    /*
     **************************************************************************
     * List of common Macros
     **************************************************************************
     */

    /**
     * @brief AFM_HDI_IR_KEY_TOKEN - Token for HDI IR key
     */
    #define AFM_HDI_IR_KEY_TOKEN                    "HDI_EV_IR_KEY"


    /**
     * @brief AFM_HDI_FP_KEY_TOKEN - Token for HDI Front Panel key
     */
    #define AFM_HDI_FP_KEY_TOKEN                    "HDI_EV_FP_KEY"


    /**
     * @brief AFM_CDI_KEY_TOKEN - Token for CDI key
     */
    #define AFM_CDI_KEY_TOKEN                       "USER_INPUT_KEY"


    /**
     * @brief AFM_HDI_IR_KEY_MAP, defines Key mapper between HDI key Name & HDI Key Value for IR Remote Keys.
     */
    #define AFM_HDI_IR_KEY_MAP                                                                  \
        {                                                                                       \
            { "HDI_EV_IR_KEY_STANDBY",                  HDI_EV_IR_KEY_STANDBY               },  \
            { "HDI_EV_IR_KEY_TV",                       HDI_EV_IR_KEY_TV                    },  \
            { "HDI_EV_IR_KEY_MENU",                     HDI_EV_IR_KEY_MENU                  },  \
            { "HDI_EV_IR_KEY_INFO",                     HDI_EV_IR_KEY_INFO                  },  \
            { "HDI_EV_IR_KEY_CANCEL",                   HDI_EV_IR_KEY_CANCEL                },  \
            { "HDI_EV_IR_KEY_MOSAIC",                   HDI_EV_IR_KEY_MOSAIC                },  \
            { "HDI_EV_IR_KEY_GUIDE",                    HDI_EV_IR_KEY_GUIDE                 },  \
            { "HDI_EV_IR_KEY_HELP",                     HDI_EV_IR_KEY_HELP                  },  \
            { "HDI_EV_IR_KEY_MUTE",                     HDI_EV_IR_KEY_MUTE                  },  \
            { "HDI_EV_IR_KEY_VOLUME_UP",                HDI_EV_IR_KEY_VOLUME_UP             },  \
            { "HDI_EV_IR_KEY_VOLUME_DN",                HDI_EV_IR_KEY_VOLUME_DN             },  \
            { "HDI_EV_IR_KEY_ZERO",                     HDI_EV_IR_KEY_ZERO                  },  \
            { "HDI_EV_IR_KEY_ONE",                      HDI_EV_IR_KEY_ONE                   },  \
            { "HDI_EV_IR_KEY_TWO",                      HDI_EV_IR_KEY_TWO                   },  \
            { "HDI_EV_IR_KEY_THREE",                    HDI_EV_IR_KEY_THREE                 },  \
            { "HDI_EV_IR_KEY_FOUR",                     HDI_EV_IR_KEY_FOUR                  },  \
            { "HDI_EV_IR_KEY_FIVE",                     HDI_EV_IR_KEY_FIVE                  },  \
            { "HDI_EV_IR_KEY_SIX",                      HDI_EV_IR_KEY_SIX                   },  \
            { "HDI_EV_IR_KEY_SEVEN",                    HDI_EV_IR_KEY_SEVEN                 },  \
            { "HDI_EV_IR_KEY_EIGHT",                    HDI_EV_IR_KEY_EIGHT                 },  \
            { "HDI_EV_IR_KEY_NINE",                     HDI_EV_IR_KEY_NINE                  },  \
            { "HDI_EV_IR_KEY_UP",                       HDI_EV_IR_KEY_UP                    },  \
            { "HDI_EV_IR_KEY_DOWN",                     HDI_EV_IR_KEY_DOWN                  },  \
            { "HDI_EV_IR_KEY_LEFT",                     HDI_EV_IR_KEY_LEFT                  },  \
            { "HDI_EV_IR_KEY_RIGHT",                    HDI_EV_IR_KEY_RIGHT                 },  \
            { "HDI_EV_IR_KEY_SELECT",                   HDI_EV_IR_KEY_SELECT                },  \
            { "HDI_EV_IR_KEY_PLAY",                     HDI_EV_IR_KEY_PLAY                  },  \
            { "HDI_EV_IR_KEY_RECORD",                   HDI_EV_IR_KEY_RECORD                },  \
            { "HDI_EV_IR_KEY_STOP",                     HDI_EV_IR_KEY_STOP                  },  \
            { "HDI_EV_IR_KEY_PAUSE",                    HDI_EV_IR_KEY_PAUSE                 },  \
            { "HDI_EV_IR_KEY_REWIND",                   HDI_EV_IR_KEY_REWIND                },  \
            { "HDI_EV_IR_KEY_FASTFORWARD",              HDI_EV_IR_KEY_FASTFORWARD           },  \
            { "HDI_EV_IR_KEY_SKIP_REWIND",              HDI_EV_IR_KEY_SKIP_REWIND           },  \
            { "HDI_EV_IR_KEY_SKIP_FORWARD",             HDI_EV_IR_KEY_SKIP_FORWARD          },  \
            { "HDI_EV_IR_KEY_FACE_HAPPY",               HDI_EV_IR_KEY_FACE_HAPPY            },  \
            { "HDI_EV_IR_KEY_FACE_SAD",                 HDI_EV_IR_KEY_FACE_SAD              },  \
            { "HDI_EV_IR_KEY_RED",                      HDI_EV_IR_KEY_RED                   },  \
            { "HDI_EV_IR_KEY_GREEN",                    HDI_EV_IR_KEY_GREEN                 },  \
            { "HDI_EV_IR_KEY_YELLOW",                   HDI_EV_IR_KEY_YELLOW                },  \
            { "HDI_EV_IR_KEY_BLUE",                     HDI_EV_IR_KEY_BLUE                  },  \
            { "HDI_EV_IR_KEY_CHAN_UP",                  HDI_EV_IR_KEY_CHAN_UP               },  \
            { "HDI_EV_IR_KEY_CHAN_DN",                  HDI_EV_IR_KEY_CHAN_DN               },  \
            { "HDI_EV_IR_KEY_BOX_OFFICE",               HDI_EV_IR_KEY_BOX_OFFICE            },  \
            { "HDI_EV_IR_KEY_CUST_SERV",                HDI_EV_IR_KEY_CUST_SERV             },  \
            { "HDI_EV_IR_KEY_INTERACTIVE",              HDI_EV_IR_KEY_INTERACTIVE           },  \
            { "HDI_EV_IR_KEY_PARENTAL",                 HDI_EV_IR_KEY_PARENTAL              },  \
            { "HDI_EV_IR_KEY_LIST",                     HDI_EV_IR_KEY_LIST                  },  \
            { "HDI_EV_IR_KEY_ENTER",                    HDI_EV_IR_KEY_ENTER                 },  \
            { "HDI_EV_IR_KEY_DASH",                     HDI_EV_IR_KEY_DASH                  },  \
            { "HDI_EV_IR_KEY_LOW_BATTERY",              HDI_EV_IR_KEY_LOW_BATTERY           },  \
            { "HDI_EV_IR_KEY_PREV_CHAN",                HDI_EV_IR_KEY_PREV_CHAN             },  \
            { "HDI_EV_IR_TV_UNI_ONLY_KEY",              HDI_EV_IR_TV_UNI_ONLY_KEY           },  \
            { "HDI_EV_IR_AV1_UNI_ONLY_KEY",             HDI_EV_IR_AV1_UNI_ONLY_KEY          },  \
            { "HDI_EV_IR_AV2_UNI_ONLY_KEY",             HDI_EV_IR_AV2_UNI_ONLY_KEY          },  \
            { "HDI_EV_IR_TVAV_UNI_ONLY_KEY",            HDI_EV_IR_TVAV_UNI_ONLY_KEY         },  \
            { "HDI_EV_IR_SAT_TV_NOT_PROGRAMMED",        HDI_EV_IR_SAT_TV_NOT_PROGRAMMED     },  \
            { "HDI_EV_IR_TVAV_TV_NOT_PROGRAMMED",       HDI_EV_IR_TVAV_TV_NOT_PROGRAMMED    },  \
            { "HDI_EV_IR_TV_SAT_ONLY_KEY",              HDI_EV_IR_TV_SAT_ONLY_KEY           },  \
            { "HDI_EV_IR_AV1_SAT_ONLY_KEY",             HDI_EV_IR_AV1_SAT_ONLY_KEY          },  \
            { "HDI_EV_IR_AV2_SAT_ONLY_KEY",             HDI_EV_IR_AV2_SAT_ONLY_KEY          },  \
            { "HDI_EV_IR_KEY_PRIVATE_000",              HDI_EV_IR_KEY_PRIVATE_000           },  \
            { "HDI_EV_IR_KEY_PRIVATE_001",              HDI_EV_IR_KEY_PRIVATE_001           },  \
            { "HDI_EV_IR_KEY_PRIVATE_002",              HDI_EV_IR_KEY_PRIVATE_002           },  \
            { "HDI_EV_IR_KEY_PRIVATE_003",              HDI_EV_IR_KEY_PRIVATE_003           },  \
            { "HDI_EV_IR_KEY_PRIVATE_004",              HDI_EV_IR_KEY_PRIVATE_004           },  \
            { "HDI_EV_IR_KEY_PRIVATE_005",              HDI_EV_IR_KEY_PRIVATE_005           },  \
            { "HDI_EV_IR_KEY_PRIVATE_006",              HDI_EV_IR_KEY_PRIVATE_006           },  \
            { "HDI_EV_IR_KEY_PRIVATE_007",              HDI_EV_IR_KEY_PRIVATE_007           },  \
            { "HDI_EV_IR_KEY_PRIVATE_008",              HDI_EV_IR_KEY_PRIVATE_008           },  \
            { "HDI_EV_IR_KEY_PRIVATE_009",              HDI_EV_IR_KEY_PRIVATE_009           },  \
            { "HDI_EV_IR_KEY_PRIVATE_010",              HDI_EV_IR_KEY_PRIVATE_010           },  \
            { "HDI_EV_IR_KEY_PRIVATE_011",              HDI_EV_IR_KEY_PRIVATE_011           },  \
            { "HDI_EV_IR_KEY_PRIVATE_012",              HDI_EV_IR_KEY_PRIVATE_012           },  \
            { "HDI_EV_IR_KEY_PRIVATE_013",              HDI_EV_IR_KEY_PRIVATE_013           },  \
            { "HDI_EV_IR_KEY_PRIVATE_014",              HDI_EV_IR_KEY_PRIVATE_014           },  \
            { "HDI_EV_IR_KEY_PRIVATE_015",              HDI_EV_IR_KEY_PRIVATE_015           },  \
            { "HDI_EV_IR_KEY_PRIVATE_016",              HDI_EV_IR_KEY_PRIVATE_016           },  \
            { "HDI_EV_IR_KEY_PRIVATE_017",              HDI_EV_IR_KEY_PRIVATE_017           },  \
            { "HDI_EV_IR_KEY_PRIVATE_018",              HDI_EV_IR_KEY_PRIVATE_018           },  \
            { "HDI_EV_IR_KEY_PRIVATE_019",              HDI_EV_IR_KEY_PRIVATE_019           },  \
            { "HDI_EV_IR_KEY_PRIVATE_020",              HDI_EV_IR_KEY_PRIVATE_020           },  \
            { "HDI_EV_IR_KEY_PRIVATE_021",              HDI_EV_IR_KEY_PRIVATE_021           },  \
            { "HDI_EV_IR_KEY_PRIVATE_022",              HDI_EV_IR_KEY_PRIVATE_022           },  \
            { "HDI_EV_IR_KEY_PRIVATE_023",              HDI_EV_IR_KEY_PRIVATE_023           },  \
            { "HDI_EV_IR_KEY_PRIVATE_024",              HDI_EV_IR_KEY_PRIVATE_024           },  \
            { "HDI_EV_IR_KEY_PRIVATE_025",              HDI_EV_IR_KEY_PRIVATE_025           },  \
            { "HDI_EV_IR_KEY_PRIVATE_026",              HDI_EV_IR_KEY_PRIVATE_026           },  \
            { "HDI_EV_IR_KEY_PRIVATE_027",              HDI_EV_IR_KEY_PRIVATE_027           },  \
            { "HDI_EV_IR_KEY_PRIVATE_028",              HDI_EV_IR_KEY_PRIVATE_028           },  \
            { "HDI_EV_IR_KEY_PRIVATE_029",              HDI_EV_IR_KEY_PRIVATE_029           },  \
            { "HDI_EV_IR_KEY_PRIVATE_030",              HDI_EV_IR_KEY_PRIVATE_030           },  \
            { "HDI_EV_IR_KEY_PRIVATE_031",              HDI_EV_IR_KEY_PRIVATE_031           },  \
            { "HDI_EV_IR_KEY_PRIVATE_032",              HDI_EV_IR_KEY_PRIVATE_032           },  \
            { "HDI_EV_IR_KEY_PRIVATE_033",              HDI_EV_IR_KEY_PRIVATE_033           },  \
            { "HDI_EV_IR_KEY_PRIVATE_034",              HDI_EV_IR_KEY_PRIVATE_034           },  \
            { "HDI_EV_IR_KEY_PRIVATE_035",              HDI_EV_IR_KEY_PRIVATE_035           },  \
            { "HDI_EV_IR_KEY_PRIVATE_036",              HDI_EV_IR_KEY_PRIVATE_036           },  \
            { "HDI_EV_IR_KEY_PRIVATE_037",              HDI_EV_IR_KEY_PRIVATE_037           },  \
            { "HDI_EV_IR_KEY_PRIVATE_038",              HDI_EV_IR_KEY_PRIVATE_038           },  \
            { "HDI_EV_IR_KEY_PRIVATE_039",              HDI_EV_IR_KEY_PRIVATE_039           },  \
            { "HDI_EV_IR_KEY_PRIVATE_040",              HDI_EV_IR_KEY_PRIVATE_040           }   \
        };


    /**
     * @brief AFM_HDI_FP_KEY_MAP, defines Key mapper between HDI key Name & HDI Key Value for FP Remote Keys.
     */
    #define AFM_HDI_FP_KEY_MAP                                                                  \
        {                                                                                       \
            { "HDI_EV_FP_KEY_STANDBY",                  HDI_EV_FP_KEY_STANDBY               },  \
            { "HDI_EV_FP_KEY_TV",                       HDI_EV_FP_KEY_TV                    },  \
            { "HDI_EV_FP_KEY_MENU",                     HDI_EV_FP_KEY_MENU                  },  \
            { "HDI_EV_FP_KEY_INFO",                     HDI_EV_FP_KEY_INFO                  },  \
            { "HDI_EV_FP_KEY_CANCEL",                   HDI_EV_FP_KEY_CANCEL                },  \
            { "HDI_EV_FP_KEY_SELECT",                   HDI_EV_FP_KEY_SELECT                },  \
            { "HDI_EV_FP_KEY_MOSAIC",                   HDI_EV_FP_KEY_MOSAIC                },  \
            { "HDI_EV_FP_KEY_GUIDE",                    HDI_EV_FP_KEY_GUIDE                 },  \
            { "HDI_EV_FP_KEY_HELP",                     HDI_EV_FP_KEY_HELP                  },  \
            { "HDI_EV_FP_KEY_MUTE",                     HDI_EV_FP_KEY_MUTE                  },  \
            { "HDI_EV_FP_KEY_VOLUME_UP",                HDI_EV_FP_KEY_VOLUME_UP             },  \
            { "HDI_EV_FP_KEY_VOLUME_DN",                HDI_EV_FP_KEY_VOLUME_DN             },  \
            { "HDI_EV_FP_KEY_ZERO",                     HDI_EV_FP_KEY_ZERO                  },  \
            { "HDI_EV_FP_KEY_ONE",                      HDI_EV_FP_KEY_ONE                   },  \
            { "HDI_EV_FP_KEY_TWO",                      HDI_EV_FP_KEY_TWO                   },  \
            { "HDI_EV_FP_KEY_THREE",                    HDI_EV_FP_KEY_THREE                 },  \
            { "HDI_EV_FP_KEY_FOUR",                     HDI_EV_FP_KEY_FOUR                  },  \
            { "HDI_EV_FP_KEY_FIVE",                     HDI_EV_FP_KEY_FIVE                  },  \
            { "HDI_EV_FP_KEY_SIX",                      HDI_EV_FP_KEY_SIX                   },  \
            { "HDI_EV_FP_KEY_SEVEN",                    HDI_EV_FP_KEY_SEVEN                 },  \
            { "HDI_EV_FP_KEY_EIGHT",                    HDI_EV_FP_KEY_EIGHT                 },  \
            { "HDI_EV_FP_KEY_NINE",                     HDI_EV_FP_KEY_NINE                  },  \
            { "HDI_EV_FP_KEY_UP",                       HDI_EV_FP_KEY_UP                    },  \
            { "HDI_EV_FP_KEY_DOWN",                     HDI_EV_FP_KEY_DOWN                  },  \
            { "HDI_EV_FP_KEY_LEFT",                     HDI_EV_FP_KEY_LEFT                  },  \
            { "HDI_EV_FP_KEY_RIGHT",                    HDI_EV_FP_KEY_RIGHT                 },  \
            { "HDI_EV_FP_KEY_RED",                      HDI_EV_FP_KEY_RED                   },  \
            { "HDI_EV_FP_KEY_GREEN",                    HDI_EV_FP_KEY_GREEN                 },  \
            { "HDI_EV_FP_KEY_YELLOW",                   HDI_EV_FP_KEY_YELLOW                },  \
            { "HDI_EV_FP_KEY_BLUE",                     HDI_EV_FP_KEY_BLUE                  },  \
            { "HDI_EV_FP_KEY_PLAY",                     HDI_EV_FP_KEY_PLAY                  },  \
            { "HDI_EV_FP_KEY_RECORD",                   HDI_EV_FP_KEY_RECORD                },  \
            { "HDI_EV_FP_KEY_STOP",                     HDI_EV_FP_KEY_STOP                  },  \
            { "HDI_EV_FP_KEY_PAUSE",                    HDI_EV_FP_KEY_PAUSE                 },  \
            { "HDI_EV_FP_KEY_REWIND",                   HDI_EV_FP_KEY_REWIND                },  \
            { "HDI_EV_FP_KEY_FASTFORWARD",              HDI_EV_FP_KEY_FASTFORWARD           },  \
            { "HDI_EV_FP_KEY_SKIP_REWIND",              HDI_EV_FP_KEY_SKIP_REWIND           },  \
            { "HDI_EV_FP_KEY_SKIP_FORWARD",             HDI_EV_FP_KEY_SKIP_FORWARD          },  \
            { "HDI_EV_FP_KEY_FACE_HAPPY",               HDI_EV_FP_KEY_FACE_HAPPY            },  \
            { "HDI_EV_FP_KEY_FACE_SAD",                 HDI_EV_FP_KEY_FACE_SAD              },  \
            { "HDI_EV_FP_KEY_CHAN_UP",                  HDI_EV_FP_KEY_CHAN_UP               },  \
            { "HDI_EV_FP_KEY_CHAN_DN",                  HDI_EV_FP_KEY_CHAN_DN               },  \
            { "HDI_EV_FP_KEY_BOX_OFFICE",               HDI_EV_FP_KEY_BOX_OFFICE            },  \
            { "HDI_EV_FP_KEY_CUST_SERV",                HDI_EV_FP_KEY_CUST_SERV             },  \
            { "HDI_EV_FP_KEY_INTERACTIVE",              HDI_EV_FP_KEY_INTERACTIVE           },  \
            { "HDI_EV_FP_KEY_PARENTAL",                 HDI_EV_FP_KEY_PARENTAL              },  \
            { "HDI_EV_FP_KEY_PRIVATE_000",              HDI_EV_FP_KEY_PRIVATE_000           },  \
            { "HDI_EV_FP_KEY_PRIVATE_001",              HDI_EV_FP_KEY_PRIVATE_001           },  \
            { "HDI_EV_FP_KEY_PRIVATE_002",              HDI_EV_FP_KEY_PRIVATE_002           },  \
            { "HDI_EV_FP_KEY_PRIVATE_003",              HDI_EV_FP_KEY_PRIVATE_003           },  \
            { "HDI_EV_FP_KEY_PRIVATE_004",              HDI_EV_FP_KEY_PRIVATE_004           },  \
            { "HDI_EV_FP_KEY_PRIVATE_005",              HDI_EV_FP_KEY_PRIVATE_005           },  \
            { "HDI_EV_FP_KEY_PRIVATE_006",              HDI_EV_FP_KEY_PRIVATE_006           },  \
            { "HDI_EV_FP_KEY_PRIVATE_007",              HDI_EV_FP_KEY_PRIVATE_007           },  \
            { "HDI_EV_FP_KEY_PRIVATE_008",              HDI_EV_FP_KEY_PRIVATE_008           },  \
            { "HDI_EV_FP_KEY_PRIVATE_009",              HDI_EV_FP_KEY_PRIVATE_009           },  \
            { "HDI_EV_FP_KEY_PRIVATE_010",              HDI_EV_FP_KEY_PRIVATE_010           },  \
            { "HDI_EV_FP_KEY_PRIVATE_011",              HDI_EV_FP_KEY_PRIVATE_011           },  \
            { "HDI_EV_FP_KEY_PRIVATE_012",              HDI_EV_FP_KEY_PRIVATE_012           },  \
            { "HDI_EV_FP_KEY_PRIVATE_013",              HDI_EV_FP_KEY_PRIVATE_013           },  \
            { "HDI_EV_FP_KEY_PRIVATE_014",              HDI_EV_FP_KEY_PRIVATE_014           },  \
            { "HDI_EV_FP_KEY_PRIVATE_015",              HDI_EV_FP_KEY_PRIVATE_015           },  \
            { "HDI_EV_FP_KEY_PRIVATE_016",              HDI_EV_FP_KEY_PRIVATE_016           },  \
            { "HDI_EV_FP_KEY_PRIVATE_017",              HDI_EV_FP_KEY_PRIVATE_017           },  \
            { "HDI_EV_FP_KEY_PRIVATE_018",              HDI_EV_FP_KEY_PRIVATE_018           },  \
            { "HDI_EV_FP_KEY_PRIVATE_019",              HDI_EV_FP_KEY_PRIVATE_019           },  \
            { "HDI_EV_FP_KEY_PRIVATE_020",              HDI_EV_FP_KEY_PRIVATE_020           },  \
            { "HDI_EV_FP_KEY_PRIVATE_021",              HDI_EV_FP_KEY_PRIVATE_021           },  \
            { "HDI_EV_FP_KEY_PRIVATE_022",              HDI_EV_FP_KEY_PRIVATE_022           },  \
            { "HDI_EV_FP_KEY_PRIVATE_023",              HDI_EV_FP_KEY_PRIVATE_023           },  \
            { "HDI_EV_FP_KEY_PRIVATE_024",              HDI_EV_FP_KEY_PRIVATE_024           },  \
            { "HDI_EV_FP_KEY_PRIVATE_025",              HDI_EV_FP_KEY_PRIVATE_025           },  \
            { "HDI_EV_FP_KEY_PRIVATE_026",              HDI_EV_FP_KEY_PRIVATE_026           },  \
            { "HDI_EV_FP_KEY_PRIVATE_027",              HDI_EV_FP_KEY_PRIVATE_027           },  \
            { "HDI_EV_FP_KEY_PRIVATE_028",              HDI_EV_FP_KEY_PRIVATE_028           },  \
            { "HDI_EV_FP_KEY_PRIVATE_029",              HDI_EV_FP_KEY_PRIVATE_029           },  \
            { "HDI_EV_FP_KEY_PRIVATE_030",              HDI_EV_FP_KEY_PRIVATE_030           },  \
            { "HDI_EV_FP_KEY_PRIVATE_031",              HDI_EV_FP_KEY_PRIVATE_031           },  \
            { "HDI_EV_FP_KEY_PRIVATE_032",              HDI_EV_FP_KEY_PRIVATE_032           },  \
            { "HDI_EV_FP_KEY_PRIVATE_033",              HDI_EV_FP_KEY_PRIVATE_033           },  \
            { "HDI_EV_FP_KEY_PRIVATE_034",              HDI_EV_FP_KEY_PRIVATE_034           },  \
            { "HDI_EV_FP_KEY_PRIVATE_035",              HDI_EV_FP_KEY_PRIVATE_035           },  \
            { "HDI_EV_FP_KEY_PRIVATE_036",              HDI_EV_FP_KEY_PRIVATE_036           },  \
            { "HDI_EV_FP_KEY_PRIVATE_037",              HDI_EV_FP_KEY_PRIVATE_037           },  \
            { "HDI_EV_FP_KEY_PRIVATE_038",              HDI_EV_FP_KEY_PRIVATE_038           },  \
            { "HDI_EV_FP_KEY_PRIVATE_039",              HDI_EV_FP_KEY_PRIVATE_039           },  \
            { "HDI_EV_FP_KEY_PRIVATE_040",              HDI_EV_FP_KEY_PRIVATE_040           }   \
        };

    /**
     * @brief AFM_CDI_KEY_MAP, defines Key mapper between CDI key Name & CDI Key Value.
     */
    #define AFM_CDI_KEY_MAP                                                                 \
        {                                                                                   \
            { "USER_INPUT_KEY_STANDBY",             USER_INPUT_KEY_STANDBY              },  \
            { "USER_INPUT_KEY_SELECT",              USER_INPUT_KEY_SELECT               },  \
            { "USER_INPUT_KEY_BACK",                USER_INPUT_KEY_BACK                 },  \
            { "USER_INPUT_KEY_VOLUME_UP",           USER_INPUT_KEY_VOLUME_UP            },  \
            { "USER_INPUT_KEY_VOLUME_DOWN",         USER_INPUT_KEY_VOLUME_DOWN          },  \
            { "USER_INPUT_KEY_MUTE",                USER_INPUT_KEY_MUTE                 },  \
            { "USER_INPUT_KEY_CHANNEL_UP",          USER_INPUT_KEY_CHANNEL_UP           },  \
            { "USER_INPUT_KEY_CHANNEL_DOWN",        USER_INPUT_KEY_CHANNEL_DOWN         },  \
            { "USER_INPUT_KEY_INTERACTIVE",         USER_INPUT_KEY_INTERACTIVE          },  \
            { "USER_INPUT_KEY_HELP",                USER_INPUT_KEY_HELP                 },  \
            { "USER_INPUT_KEY_SERVICES",            USER_INPUT_KEY_SERVICES             },  \
            { "USER_INPUT_KEY_GUIDE",               USER_INPUT_KEY_GUIDE                },  \
            { "USER_INPUT_KEY_MOSAIC",              USER_INPUT_KEY_MOSAIC               },  \
            { "USER_INPUT_KEY_CANCEL",              USER_INPUT_KEY_CANCEL               },  \
            { "USER_INPUT_KEY_INFO",                USER_INPUT_KEY_INFO                 },  \
            { "USER_INPUT_KEY_TEXT",                USER_INPUT_KEY_TEXT                 },  \
            { "USER_INPUT_KEY_TV",                  USER_INPUT_KEY_TV                   },  \
            { "USER_INPUT_KEY_RCH_UNPROGRAMMED",    USER_INPUT_KEY_RCH_UNPROGRAMMED     },  \
            { "USER_INPUT_KEY_REMOTE_BATTERY_LOW",  USER_INPUT_KEY_REMOTE_BATTERY_LOW   },  \
            { "USER_INPUT_KEY_HOME",                USER_INPUT_KEY_HOME                 },  \
            { "USER_INPUT_KEY_UP",                  USER_INPUT_KEY_UP                   },  \
            { "USER_INPUT_KEY_DOWN",                USER_INPUT_KEY_DOWN                 },  \
            { "USER_INPUT_KEY_LEFT",                USER_INPUT_KEY_LEFT                 },  \
            { "USER_INPUT_KEY_RIGHT",               USER_INPUT_KEY_RIGHT                },  \
            { "USER_INPUT_KEY_RED",                 USER_INPUT_KEY_RED                  },  \
            { "USER_INPUT_KEY_GREEN",               USER_INPUT_KEY_GREEN                },  \
            { "USER_INPUT_KEY_YELLOW",              USER_INPUT_KEY_YELLOW               },  \
            { "USER_INPUT_KEY_BLUE",                USER_INPUT_KEY_BLUE                 },  \
            { "USER_INPUT_KEY_NUMERIC_ZERO",        USER_INPUT_KEY_NUMERIC_ZERO         },  \
            { "USER_INPUT_KEY_NUMERIC_ONE",         USER_INPUT_KEY_NUMERIC_ONE          },  \
            { "USER_INPUT_KEY_NUMERIC_TWO",         USER_INPUT_KEY_NUMERIC_TWO          },  \
            { "USER_INPUT_KEY_NUMERIC_THREE",       USER_INPUT_KEY_NUMERIC_THREE        },  \
            { "USER_INPUT_KEY_NUMERIC_FOUR",        USER_INPUT_KEY_NUMERIC_FOUR         },  \
            { "USER_INPUT_KEY_NUMERIC_FIVE",        USER_INPUT_KEY_NUMERIC_FIVE         },  \
            { "USER_INPUT_KEY_NUMERIC_SIX",         USER_INPUT_KEY_NUMERIC_SIX          },  \
            { "USER_INPUT_KEY_NUMERIC_SEVEN",       USER_INPUT_KEY_NUMERIC_SEVEN        },  \
            { "USER_INPUT_KEY_NUMERIC_EIGHT",       USER_INPUT_KEY_NUMERIC_EIGHT        },  \
            { "USER_INPUT_KEY_NUMERIC_NINE",        USER_INPUT_KEY_NUMERIC_NINE         },  \
            { "USER_INPUT_KEY_PLAY",                USER_INPUT_KEY_PLAY                 },  \
            { "USER_INPUT_KEY_PAUSE",               USER_INPUT_KEY_PAUSE                },  \
            { "USER_INPUT_KEY_PLAY_PAUSE",          USER_INPUT_KEY_PLAY_PAUSE           },  \
            { "USER_INPUT_KEY_STOP",                USER_INPUT_KEY_STOP                 },  \
            { "USER_INPUT_KEY_RECORD",              USER_INPUT_KEY_RECORD               },  \
            { "USER_INPUT_KEY_FORWARD",             USER_INPUT_KEY_FORWARD              },  \
            { "USER_INPUT_KEY_FAST_FORWARD",        USER_INPUT_KEY_FAST_FORWARD         },  \
            { "USER_INPUT_KEY_REVERSE",             USER_INPUT_KEY_REVERSE              },  \
            { "USER_INPUT_KEY_FAST_REVERSE",        USER_INPUT_KEY_FAST_REVERSE         },  \
            { "USER_INPUT_KEY_STEP_FORWARD",        USER_INPUT_KEY_STEP_FORWARD         },  \
            { "USER_INPUT_KEY_STEP_BACKWARD",       USER_INPUT_KEY_STEP_BACKWARD        },  \
            { "USER_INPUT_KEY_PRIVATE_000",         USER_INPUT_KEY_PRIVATE_000          },  \
            { "USER_INPUT_KEY_PRIVATE_001",         USER_INPUT_KEY_PRIVATE_001          },  \
            { "USER_INPUT_KEY_PRIVATE_002",         USER_INPUT_KEY_PRIVATE_002          },  \
            { "USER_INPUT_KEY_PRIVATE_003",         USER_INPUT_KEY_PRIVATE_003          },  \
            { "USER_INPUT_KEY_PRIVATE_004",         USER_INPUT_KEY_PRIVATE_004          },  \
            { "USER_INPUT_KEY_PRIVATE_005",         USER_INPUT_KEY_PRIVATE_005          },  \
            { "USER_INPUT_KEY_PRIVATE_006",         USER_INPUT_KEY_PRIVATE_006          },  \
            { "USER_INPUT_KEY_PRIVATE_007",         USER_INPUT_KEY_PRIVATE_007          },  \
            { "USER_INPUT_KEY_PRIVATE_008",         USER_INPUT_KEY_PRIVATE_008          },  \
            { "USER_INPUT_KEY_PRIVATE_009",         USER_INPUT_KEY_PRIVATE_009          },  \
            { "USER_INPUT_KEY_PRIVATE_010",         USER_INPUT_KEY_PRIVATE_010          },  \
            { "USER_INPUT_KEY_PRIVATE_011",         USER_INPUT_KEY_PRIVATE_011          },  \
            { "USER_INPUT_KEY_PRIVATE_012",         USER_INPUT_KEY_PRIVATE_012          },  \
            { "USER_INPUT_KEY_PRIVATE_013",         USER_INPUT_KEY_PRIVATE_013          },  \
            { "USER_INPUT_KEY_PRIVATE_014",         USER_INPUT_KEY_PRIVATE_014          },  \
            { "USER_INPUT_KEY_PRIVATE_015",         USER_INPUT_KEY_PRIVATE_015          },  \
            { "USER_INPUT_KEY_PRIVATE_016",         USER_INPUT_KEY_PRIVATE_016          },  \
            { "USER_INPUT_KEY_PRIVATE_017",         USER_INPUT_KEY_PRIVATE_017          },  \
            { "USER_INPUT_KEY_PRIVATE_018",         USER_INPUT_KEY_PRIVATE_018          },  \
            { "USER_INPUT_KEY_PRIVATE_019",         USER_INPUT_KEY_PRIVATE_019          },  \
            { "USER_INPUT_KEY_PRIVATE_020",         USER_INPUT_KEY_PRIVATE_020          },  \
            { "USER_INPUT_KEY_PRIVATE_021",         USER_INPUT_KEY_PRIVATE_021          },  \
            { "USER_INPUT_KEY_PRIVATE_022",         USER_INPUT_KEY_PRIVATE_022          },  \
            { "USER_INPUT_KEY_PRIVATE_023",         USER_INPUT_KEY_PRIVATE_023          },  \
            { "USER_INPUT_KEY_PRIVATE_024",         USER_INPUT_KEY_PRIVATE_024          },  \
            { "USER_INPUT_KEY_PRIVATE_025",         USER_INPUT_KEY_PRIVATE_025          },  \
            { "USER_INPUT_KEY_PRIVATE_026",         USER_INPUT_KEY_PRIVATE_026          },  \
            { "USER_INPUT_KEY_PRIVATE_027",         USER_INPUT_KEY_PRIVATE_027          },  \
            { "USER_INPUT_KEY_PRIVATE_028",         USER_INPUT_KEY_PRIVATE_028          },  \
            { "USER_INPUT_KEY_PRIVATE_029",         USER_INPUT_KEY_PRIVATE_029          },  \
            { "USER_INPUT_KEY_PRIVATE_030",         USER_INPUT_KEY_PRIVATE_030          },  \
            { "USER_INPUT_KEY_PRIVATE_031",         USER_INPUT_KEY_PRIVATE_031          },  \
            { "USER_INPUT_KEY_PRIVATE_032",         USER_INPUT_KEY_PRIVATE_032          },  \
            { "USER_INPUT_KEY_PRIVATE_033",         USER_INPUT_KEY_PRIVATE_033          },  \
            { "USER_INPUT_KEY_PRIVATE_034",         USER_INPUT_KEY_PRIVATE_034          },  \
            { "USER_INPUT_KEY_PRIVATE_035",         USER_INPUT_KEY_PRIVATE_035          },  \
            { "USER_INPUT_KEY_PRIVATE_036",         USER_INPUT_KEY_PRIVATE_036          },  \
            { "USER_INPUT_KEY_PRIVATE_037",         USER_INPUT_KEY_PRIVATE_037          },  \
            { "USER_INPUT_KEY_PRIVATE_038",         USER_INPUT_KEY_PRIVATE_038          },  \
            { "USER_INPUT_KEY_PRIVATE_039",         USER_INPUT_KEY_PRIVATE_039          },  \
            { "USER_INPUT_KEY_PRIVATE_040",         USER_INPUT_KEY_PRIVATE_040          }   \
        };


    /**
     * @brief AFM_KEY_ACTION_MAP, defines Key mapper between HDI Key Value & Key Action for IR/FP Remote Keys.
     */
    #define AFM_KEY_ACTION_MAP                                                  \
        {                                                                       \
            { HDI_EV_IR_KEY_STANDBY,                "STANDBY_KEY"           },  \
            { HDI_EV_FP_KEY_STANDBY,                "STANDBY_KEY"           },  \
            { HDI_EV_IR_KEY_TV,                     "SET_TV"                },  \
            { HDI_EV_FP_KEY_TV,                     "SET_TV"                },  \
            { HDI_EV_IR_KEY_MENU,                   "MENU_KEY"              },  \
            { HDI_EV_FP_KEY_MENU,                   "MENU_KEY"              },  \
            { HDI_EV_IR_KEY_INFO,                   "INFO"                  },  \
            { HDI_EV_FP_KEY_INFO,                   "INFO"                  },  \
            { HDI_EV_IR_KEY_CANCEL,                 "BACK_KEY"              },  \
            { HDI_EV_FP_KEY_CANCEL,                 "BACK_KEY"              },  \
            { HDI_EV_IR_KEY_GUIDE,                  "GUIDE_KEY"             },  \
            { HDI_EV_FP_KEY_GUIDE,                  "GUIDE_KEY"             },  \
            { HDI_EV_IR_KEY_ZERO,                   "NUMBER_KEY"            },  \
            { HDI_EV_IR_KEY_ONE,                    "NUMBER_KEY"            },  \
            { HDI_EV_IR_KEY_TWO,                    "NUMBER_KEY"            },  \
            { HDI_EV_IR_KEY_THREE,                  "NUMBER_KEY"            },  \
            { HDI_EV_IR_KEY_FOUR,                   "NUMBER_KEY"            },  \
            { HDI_EV_IR_KEY_FIVE,                   "NUMBER_KEY"            },  \
            { HDI_EV_IR_KEY_SIX,                    "NUMBER_KEY"            },  \
            { HDI_EV_IR_KEY_SEVEN,                  "NUMBER_KEY"            },  \
            { HDI_EV_IR_KEY_EIGHT,                  "NUMBER_KEY"            },  \
            { HDI_EV_IR_KEY_NINE,                   "NUMBER_KEY"            },  \
            { HDI_EV_IR_KEY_UP,                     "UP"                    },  \
            { HDI_EV_FP_KEY_UP,                     "UP"                    },  \
            { HDI_EV_IR_KEY_DOWN,                   "DOWN"                  },  \
            { HDI_EV_FP_KEY_DOWN,                   "DOWN"                  },  \
            { HDI_EV_IR_KEY_LEFT,                   "LEFT"                  },  \
            { HDI_EV_FP_KEY_LEFT,                   "LEFT"                  },  \
            { HDI_EV_IR_KEY_RIGHT,                  "RIGHT"                 },  \
            { HDI_EV_FP_KEY_RIGHT,                  "RIGHT"                 },  \
            { HDI_EV_IR_KEY_SELECT,                 "SELECT"                },  \
            { HDI_EV_FP_KEY_SELECT,                 "SELECT"                },  \
            { HDI_EV_IR_KEY_PLAY,                   "PLAY"                  },  \
            { HDI_EV_FP_KEY_PLAY,                   "PLAY"                  },  \
            { HDI_EV_IR_KEY_RECORD,                 "RECORD"                },  \
            { HDI_EV_FP_KEY_RECORD,                 "RECORD"                },  \
            { HDI_EV_IR_KEY_STOP,                   "STOP"                  },  \
            { HDI_EV_FP_KEY_STOP,                   "STOP"                  },  \
            { HDI_EV_IR_KEY_PAUSE,                  "PAUSE"                 },  \
            { HDI_EV_FP_KEY_PAUSE,                  "PAUSE"                 },  \
            { HDI_EV_IR_KEY_REWIND,                 "REWIND"                },  \
            { HDI_EV_FP_KEY_REWIND,                 "REWIND"                },  \
            { HDI_EV_IR_KEY_FASTFORWARD,            "FAST_FORWARD"          },  \
            { HDI_EV_FP_KEY_FASTFORWARD,            "FAST_FORWARD"          },  \
            { HDI_EV_IR_KEY_SKIP_REWIND,            "SKIP_REWIND"           },  \
            { HDI_EV_FP_KEY_SKIP_REWIND,            "SKIP_REWIND"           },  \
            { HDI_EV_IR_KEY_SKIP_FORWARD,           "SKIP_FORWARD"          },  \
            { HDI_EV_FP_KEY_SKIP_FORWARD,           "SKIP_FORWARD"          },  \
            { HDI_EV_IR_KEY_RED,                    "RED"                   },  \
            { HDI_EV_FP_KEY_RED,                    "RED"                   },  \
            { HDI_EV_IR_KEY_GREEN,                  "GREEN"                 },  \
            { HDI_EV_FP_KEY_GREEN,                  "GREEN"                 },  \
            { HDI_EV_IR_KEY_YELLOW,                 "YELLOW"                },  \
            { HDI_EV_FP_KEY_YELLOW,                 "YELLOW"                },  \
            { HDI_EV_IR_KEY_BLUE,                   "BLUE"                  },  \
            { HDI_EV_FP_KEY_BLUE,                   "BLUE"                  },  \
            { HDI_EV_IR_KEY_CHAN_UP,                "CHANNEL_UP"            },  \
            { HDI_EV_FP_KEY_CHAN_UP,                "CHANNEL_UP"            },  \
            { HDI_EV_IR_KEY_CHAN_DN,                "CHANNEL_DOWN"          },  \
            { HDI_EV_FP_KEY_CHAN_DN,                "CHANNEL_DOWN"          },  \
            { HDI_EV_IR_KEY_BOX_OFFICE,             "RADIO"                 },  \
            { HDI_EV_FP_KEY_BOX_OFFICE,             "RADIO"                 },  \
            { HDI_EV_IR_KEY_INTERACTIVE,            "APPS"                  },  \
            { HDI_EV_IR_KEY_PRIVATE_011,            "XSTREAM_KEY"           },  \
            { HDI_EV_IR_KEY_PRIVATE_013,            "SPORTS"                },  \
            { HDI_EV_IR_KEY_PRIVATE_014,            "MOVIES"                },  \
            { HDI_EV_IR_KEY_PRIVATE_002,            "LANGUAGE"              },  \
            { HDI_EV_IR_KEY_PRIVATE_003,            "RADIO"                 },  \
            { HDI_EV_IR_KEY_PRIVATE_004,            "VIDEO_RESOLUTION"      },  \
            { HDI_EV_IR_KEY_PRIVATE_005,            "SET_TV"                },  \
            { HDI_EV_IR_KEY_PRIVATE_006,            "VOD"                   },  \
            { HDI_EV_IR_KEY_PRIVATE_007,            "LIBRARY"               },  \
            { HDI_EV_IR_KEY_PRIVATE_008,            "SEARCH"                },  \
            { HDI_EV_IR_KEY_PRIVATE_010,            "EXIT_KEY"              },  \
            { HDI_EV_IR_KEY_PRIVATE_012,            "STORE"                 },  \
            { HDI_EV_IR_KEY_PRIVATE_021,            "BEFLIX_KEY"            },  \
            { HDI_EV_IR_KEY_PRIVATE_030,            "AMAZONPRIME_KEY"       },  \
            { HDI_EV_IR_KEY_PRIVATE_031,            "NETFLIX_KEY"           },  \
            { HDI_EV_IR_KEY_PRIVATE_032,            "YOUTUBE_KEY"           }   \
        };

    /**
     * @brief AFM_ACTION_LIST, defines list of valid action present now.
     * "Action" in "KeyAction" config of AFMConfig.json gets validated against this list.
     */
    #define AFM_ACTION_LIST         \
        {                           \
            "STANDBY_KEY",          \
            "SET_TV",               \
            "MENU_KEY",             \
            "INFO",                 \
            "BACK_KEY",             \
            "GUIDE_KEY",            \
            "NUMBER_KEY",           \
            "UP",                   \
            "DOWN",                 \
            "LEFT",                 \
            "RIGHT",                \
            "SELECT",               \
            "PLAY",                 \
            "RECORD",               \
            "STOP",                 \
            "PAUSE",                \
            "REWIND",               \
            "FAST_FORWARD",         \
            "SKIP_REWIND",          \
            "SKIP_FORWARD",         \
            "RED",                  \
            "GREEN",                \
            "YELLOW",               \
            "BLUE",                 \
            "CHANNEL_UP",           \
            "CHANNEL_DOWN",         \
            "RADIO",                \
            "APPS",                 \
            "SPORTS",               \
            "MOVIES",               \
            "LANGUAGE",             \
            "VIDEO_RESOLUTION",     \
            "VOD",                  \
            "LIBRARY",              \
            "SEARCH",               \
            "EXIT_KEY",             \
            "STORE",                \
            "BEFLIX_KEY",           \
            "AMAZONPRIME_KEY",      \
            "NETFLIX_KEY",          \
            "YOUTUBE_KEY",          \
            "XSTREAM_KEY"           \
        };

    /*
     **************************************************************************
     * List of common Structures
     **************************************************************************
     */


    /**
     * @brief tAFM_HDIKeyMap, defines HDI Key Info Structure.
     */
    typedef struct _AFM_HDIKeyMap {
       QString      m_keyHDIName;
       uint32_t     m_keyHDIValue;
    } tAFM_HDIKeyMap;


    /**
     * @brief tAFM_CDIKeyMap, defines CDI Key Info Structure.
     */
    typedef struct _AFM_CDIKeyMap {
       QString      m_keyCDIName;
       uint32_t     m_keyCDIValue;
    } tAFM_CDIKeyMap;


    /**
     * @brief tAFM_KeyActionMap, defines HDI Key and its Key Action Structure.
     */
    typedef struct _AFM_KeyActionMap {
       uint32_t     m_keyHDIValue;
       QString      m_keyAction;
    } tAFM_KeyActionMap;

};


#endif /* _AFMKEYDEFINES_H__ */