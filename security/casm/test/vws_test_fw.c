/*****************************************************************************
*  Copyright (c) 2010       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :VWS_TEST_FW
*  Task/Module Name    :VWS_TEST_FW VWSS query based test Implementation
*  File Name           :vws_test_fw.c
*  Author              :msuthanan
*  Originated          :25/09/2017
*
*  Description         :This file contains test function implementation for VWSS test queries
*
******************************************************************************/

/* General includes */
#include <string.h>
#include <stdio.h>
#include "type.h"

/* API includes */
#include "apicagen.h"
#include "apicaprv.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "coredbg.h"

#define FPTESTCASE_DISPLAYFP           "FPDISPLAY"

#define SET_BIT(value, i)           (value |= (1 << i))
#define CLEAR_BIT(value, i)         (value &= ~(1 << i))
#define IS_BIT_SET(num, pos)        (num >> pos) & 1
#define EOK                         0

static void CASM_TEST_DisplayFingerPrint(UBYTE *test_data);

static void setshort (char *buffer, int shirt_integer, int from, int to){
    int byteoffset;
    int bitoffset;
    int sourceoffset=(to-from);
    int index;
    int loopsize = (1+to-from);

    for(index=0;index<loopsize;index++){
        byteoffset = from / 8;
        bitoffset = 7-(from % 8);
        if(IS_BIT_SET(shirt_integer, sourceoffset)){
            SET_BIT(buffer[byteoffset], bitoffset);
        } else {
            CLEAR_BIT(buffer[byteoffset], bitoffset);
        }
        sourceoffset--;
        from = from+1;
    }

}

/******************************************************************************
 *  Function Name : CASM_RunTest
 *****************************************************************************/
 /*!
 *  \brief          This function routes finger print display test cases
 *
 *  \param[IN]      SP_VWSS_REQUEST_PARAMS
 *
 *  \param[OUT]     None
 *
 *  \return         None
 *
 *  \pre            None.
 *
 *  \post           JSON Response.
 *
 *****************************************************************************/
void CASM_RunTest(UBYTE *test_name, UBYTE *test_data)
{
    int str_operation_ret_status = EOK;

    if((strcmp_s((char*)test_name, strlen(FPTESTCASE_DISPLAYFP),
        (const char *) FPTESTCASE_DISPLAYFP, &str_operation_ret_status)==EOK) && (!str_operation_ret_status)){
        CASM_TEST_DisplayFingerPrint(test_data);
    }
}


/******************************************************************************
 *  Function Name : CASM_TEST_DisplayFingerPrint
 *****************************************************************************/
 /*!
 *  \brief          This function constructs dummy test data for finger print display information
 *
 *  \param[IN]      SP_VWSS_REQUEST_PARAMS
 *
 *  \param[OUT]     None
 *
 *  \return         None
 *
 *  \pre            None.
 *
 *  \post           JSON Response.
 *
*****************************************************************************/

static void CASM_TEST_DisplayFingerPrint(UBYTE *test_data)
{
    char fp_params[]={128,132,4,176,0,97,1,1,128,24,0,9,48,48,56,51,70,65,53,48,0,0};
    int arg_count;
    unsigned short x,y,fg_color,bg_color,flag;

    sscanf(
        (const char *)test_data,
        "%hu%hu%hu%hu%hu",
        &flag,
        &x,
        &y,
        &fg_color,
        &bg_color);


    if(flag==0)
    {
#ifndef ENABLE_NEW_FINGER_PRINT_HANDLING
        CancelFingerprint();
#endif
    }
    else
    {
        setshort(fp_params,x,37,46);
        setshort(fp_params,y,47,56);
        setshort(fp_params,fg_color,1,8);
        setshort(fp_params,bg_color, 29,36);
#ifndef ENABLE_NEW_FINGER_PRINT_HANDLING
        DisplayFingerprint(0,(unsigned char *)fp_params);
#endif
    }
}


