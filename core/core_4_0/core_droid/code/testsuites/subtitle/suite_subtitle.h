/****************************Copyright (c) 2010  : NDS******************** 
*
* P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*************************************************************************
*
*  Project Name        : DROID
*  Task/Module Name    : Core_TestSuites
*  File Name           : suite_subtitle.h
*  Author              : Daniel Rex
*  Originated          : 23/06/2010
*
*  Description         : function prototype and macros defined
*                           
*                          
*
**************************************************************************/

#ifndef _SUITE1_SUBTITLE_H_
#define _SUITE1_SUBTITLE_H_

#define SUBTITLE_TESTCASE_1 20001  /* Test case ID for Test case 1 */
#define SUBTITLE_TESTCASE_2 20002  /* Test case ID for Test case 2 */
#define SUBTITLE_TESTCASE_3 20003  /* Test case ID for Test case 3 */
#define SUBTITLE_TESTCASE_4 20004  /* Test case ID for Test case 4 */
#define SUBTITLE_TESTCASE_5 20005  /* Test case ID for Test case 5 */
#define SUBTITLE_TESTCASE_6 20006  /* Test case ID for Test case 6 */
#define SUBTITLE_TESTCASE_7 20007  /* Test case ID for Test case 7 */
#define SUBTITLE_TESTCASE_8 20008  /* Test case ID for Test case 8 */

STATUS TestSuite_Subtitle(ULONG testcase_id);

/****************************************************************************
*
*  Function Name : Subtitle_TestCase_1
*
******************************************************************************/
/*!
*  \brief       This function calls the corresponding Core Test Case which
*               enables subtitle in service with no subtitle data.
*
*  \param[]     testcase_id
*  \return      STATUS
*                             OK, NOT_OK
* 
******************************************************************************/
STATUS Subtitle_TestCase_1(ULONG testcase_id);

/******************************************************************************
*
*  Function Name : Subtitle_TestCase_2
*
******************************************************************************/
/*!
*  \brief       This function calls the corresponding Core Test Case which
*               enables subtitle in service with subtitle data.
*
*  \param[]     testcase_id
*  \return      STATUS
*                             OK, NOT_OK, 10000(wait time for the droid 
*                             framework to get the result)
*                               
******************************************************************************/
STATUS Subtitle_TestCase_2(ULONG testcase_id);

/******************************************************************************
*
*  Function Name : Subtitle_TestCase_3
*
******************************************************************************/
/*!
*  \brief       This function calls the corresponding Core Test Case which
*               Tests the functionality of APINumSubtitleLangs and
*               APISubtitleLang in service with subtitle data.
*
*  \param[]     testcase_id
*  \return      STATUS
*                             OK, NOT_OK
*                               
******************************************************************************/
STATUS Subtitle_TestCase_3(ULONG testcase_id);

/******************************************************************************
*
*  Function Name : Subtitle_TestCase_4
*
******************************************************************************/
/*!
*  \brief       This function calls the corresponding Core Test Case which
*               Tests the functionality of APINumSubtitleLangs in service 
*               without subtitle data.
*
*  \param[]     testcase_id
*  \return      STATUS
*                             OK, NOT_OK
*                               
******************************************************************************/
STATUS Subtitle_TestCase_4(ULONG testcase_id);

/******************************************************************************
*
*  Function Name : Subtitle_TestCase_5
*
******************************************************************************/
/*!
*  \brief       This function calls the corresponding Core Test Case which
*               Tests the functionality of APIEnquireCurrentSubtitleLanguage 
*               in service with subtitle data.
*
*  \param[]     testcase_id
*  \return      STATUS
*                             OK, NOT_OK
*                               
******************************************************************************/
STATUS Subtitle_TestCase_5(ULONG testcase_id);

/******************************************************************************
*
*  Function Name : Subtitle_TestCase_6
*
******************************************************************************/
/*!
*  \brief       This function calls the corresponding Core Test Case which
*               Tests the functionality of APIEnquireCurrentSubtitleLanguage in 
*               service with no subtitle data.
*
*  \param[]     testcase_id
*  \return      STATUS
*                             OK, NOT_OK
*                               
******************************************************************************/
STATUS Subtitle_TestCase_6(ULONG testcase_id);

/******************************************************************************
*
*  Function Name : Subtitle_TestCase_7
*
******************************************************************************/
/*!
*  \brief       This function calls the corresponding Core Test Case which
*               Tests the functionality of APISetSubtitlePreferenceLanguage
*               in service with subtitle data.
*
*  \param[]     testcase_id
*  \return      STATUS
*                             OK, NOT_OK
*                               
******************************************************************************/
STATUS Subtitle_TestCase_7(ULONG testcase_id);

/******************************************************************************
*
*  Function Name : Subtitle_TestCase_8
*
******************************************************************************/
/*!
*  \brief       This function calls the corresponding Core Test Case which
*               tests enabling of subtitle in service with subtitle 
*               data where the subtitle is already enabled.
*
*  \param[]     testcase_id
*  \return      STATUS
*                             OK, NOT_OK
*                               
******************************************************************************/
STATUS Subtitle_TestCase_8(ULONG testcase_id);


#endif /* _SUITE1_SUBTITLE_H_ */

