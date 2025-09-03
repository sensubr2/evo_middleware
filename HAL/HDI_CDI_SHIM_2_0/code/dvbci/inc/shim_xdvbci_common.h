/*****************************************************************************
*  Copyright (c) 2007  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MOR
*  Task/Module Name    :  DVB-CI implementation
*  File Name           :  xdvbci_common.h
*  Author              :  Babu Shanmugam
*  Originated          :  26, Nov, 2007
*
*  Description         :  Definitions macros used in common
*
******************************************************************************
*
*  Modification History  (Ref. CVS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
/*ULive00686932:CLONE of 667364: [Old Smit CAm with CI+] STB crashes while accessing CAM Info-v1.33*/
/*CQ=>ULive00760544 - Modifications needed to support STBS platform - v1.59 */
/*CQ=>ULive00877694 -Non Irdeto CAM are not displaying MMI messaged v1.83*/
/*Removed inline for STBS v2.52 */


typedef enum {
    CI_STATUS_OK=0,
    CI_STATUS_NOT_OK
}CI_STATUS;


#define DVBCI_DEVICE_PATH "/dev/nds/dvbci"
#define DVBCI_CONTROLLER_PATH "/dev/nds/dvbcicontroller"
#define MAX_NUMBER_SLOTS 1

#define XDVBCI_TASK_PRIORITY (99)

#ifndef XDVBCI_LIB_TASK_PRIORITY
#define XDVBCI_LIB_TASK_PRIORITY (97)
#endif

/* PARSE_i_BIT(X, N) --> X is the BYTE
                         N is the position
           of the least significant bit*/

#define PARSE_1_BIT(res, x, n) \
    do { \
        res = (((x) & ((0x1) << (n))) >> (n)); \
    }while(0);


#define PARSE_2_BIT(res, x, n) \
    do { \
        res = (((x) & ((0x3) << (n))) >> (n)); \
    }while(0);


#define PARSE_3_BIT(res, x, n) \
    do { \
        res = (((x) & ((0x7) << (n))) >> (n)); \
    }while(0);


#define PARSE_4_BIT(res, x, n) \
    do { \
        res = (((x) & ((0xF) << (n))) >> (n)); \
    }while(0);


#define PARSE_5_BIT(res, x, n) \
    do { \
        res = (((x) & ((0x1F) << (n))) >> (n)); \
    }while(0);


#define PARSE_6_BIT(res, x, n) \
    do { \
        res = (((x) & ((0x3F) << (n))) >> (n)); \
    }while(0);


#define PARSE_7_BIT(res, x, n) \
    do { \
        res = (((x) & ((0x7F) << (n))) >> (n)); \
    }while(0);

#define CI_RSRCE        CI_DBG
#define CI_SESSN        CI_DBG
#define CI_TRSPT        CI_DBG


static inline int code_length_field(size_t      length,
                                    uint8_t*    length_field) {
    int retval = 0;

    /*calculate the lenght as mentioned by EN50221*/
    if (length < 127) {
        *(length_field + 0) = ((0 << 7) | length);
        retval = 1;
    } else {
        if (length < 256) {
            *(length_field + 0) = ((1 << 7) | (0x1));
            *(length_field + 1) = length;
            retval = 2;
        } else {
            *(length_field + 0) = ((1 << 7) | (0x2));
            *(length_field + 1) = ((length & 0xff00) >> 8);
            *(length_field + 2) = ((length & 0x00ff));
            retval = 3;
        }
    }

    return retval;
}


static inline int length_field(uint8_t *pData,int *length_feild_offset) {
    uint8_t *temp = pData;
    uint8_t sizeIndicator = 0;
    int		length_value = 0;
    int		finalLoopVal = 0;

    PARSE_1_BIT(sizeIndicator, *temp, 7);

    if (!sizeIndicator) {
        PARSE_7_BIT(length_value, *temp, 0);
        *length_feild_offset=1;/*in this case length feild is encoded using 1 byte, As per the spec EN50221 section 7.0*/
    } else {
        /*
         * Dont know for sure this implementation is
         * correct. As mentioned in EN50211, this has been
         * implemented. EN50221 says with three bytes the
         * length value can be coded upto 65535, so
         * by this the least 7 bits of the *pData will be
         * 2 max
         *
         */
        int i = 0;
        PARSE_7_BIT(finalLoopVal, *temp, 0);
        do {
            /*concatenate the bytes*/
            length_value |= ((*(temp + (i+1))) << (finalLoopVal - (i + 1))*8);
            i++;
        } while (i < finalLoopVal);
        *length_feild_offset=i+1;/*As per the spec EN50221 section 7.0 and for some CAM's A single byte of data may be coded using 2 bytes 
                                    in such cases we need to increment twice, +1 is added to handled these kind of scenarios*/
    }

    return length_value;
}


