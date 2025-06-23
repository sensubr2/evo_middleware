/*****************************************************************************
 *  Copyright (c) 2002  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  MHC_ACM
 *  Task/Module Name    :  manifest unit test
 *  File Name           :  manifest_test.c
 *  Author              :  Sarathkumar S
 *  Originated          :
 *
 *  Description         :  unit test for manifest releated functions
 *                      :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:          $$Author:              $$Date:                         $
 *
 ******************************************************************************/
#include <stdio.h>
#include "CUnit.h"
#include "Automated.h"

#include "type.h"
#include "apitype.h"
#include "string.h"
#include "api_cmm.h"

#include "appinfo.h"
#include "manifest.h"

static WebIntent_2_0 f_intent = {"vss.intent.action.VIEW", /*23 + 2*/
                                0, /*4*/
                                NULL, /*0*/
                                "hello",/**6 + 2*/
                                "(?:https?)://\\S+" /* 17 + 2*/
                                };/*total 56 bytes*/

static Manifest_2_0 f_manifest = {"com.cisco.vss.packagelauncher", /**30 + 2*/
                                "2.0", /*4 + 2*/
                                "package.jpg",/*12 + 2*/
                                "2.0",/*4 + 2*/
                                0, /*4*/
                                NULL
                                }; /*Total 62 + 1 = 63*/


static UserInterface_2_0 f_ui = {"Browser", /* 8 + 2*/
                                "package.jpg",/*12 + 2*/
                                "application/vss-html", /*21 + 2*/
                                "http://127.0.0.1:4730/app3.html", /*32 + 2*/
                                0,/*4*/
                                NULL
                                };/*Total = 85*/

static char f_buffer [1024] = {0};


static void Cunit_acm_test_suite_ParamValidate( void );
static void CUT_acm_ParamValid_Manifest_2_0_Parse(void);
static void CUT_acm_ParamValid_Manifest_2_0_Serialize(void);
static void  CUT_acm_ParamValid_Manifest_2_0_DeSerialize(void);
static void  CUT_acm_ParamValid_Manifest_2_0_GetSerializedSize(void);
static void CUT_acm_ParamValid_Manifest_2_0_Clone(void);

static int Cunit_acm_init_suite( void );
static int Cunit_acm_clean_suite( void );
void CUNIT_Test_ACM( void );


void resetStates();

void CUNIT_Test_ACM( void )
{
	/*for console mode*/
	CU_initialize_registry();
	Cunit_acm_test_suite_ParamValidate();
	CU_set_output_filename("manifest");
	CU_automated_run_tests();
	CU_list_tests_to_file();
}


static void Cunit_acm_test_suite_ParamValidate( void )
{
	CU_pSuite   suite_handle = NULL;
	CU_pTest    test_handle = NULL;

	suite_handle = CU_add_suite( "FuncParamValidation", Cunit_acm_init_suite, Cunit_acm_clean_suite );
	test_handle  = CU_add_test(suite_handle, "ParamValid_Manifest_2_0_Parse", CUT_acm_ParamValid_Manifest_2_0_Parse);
	test_handle  = CU_add_test(suite_handle, "ParamValid_Manifest_2_0_Serialize", CUT_acm_ParamValid_Manifest_2_0_Serialize);
	test_handle  = CU_add_test(suite_handle, "ParamValid_Manifest_2_0_DeSerialize", CUT_acm_ParamValid_Manifest_2_0_DeSerialize);
	test_handle  = CU_add_test(suite_handle, "ParamValid_Manifest_2_0_GetSerializedSize", CUT_acm_ParamValid_Manifest_2_0_GetSerializedSize);
	test_handle  = CU_add_test(suite_handle, "ParamValid_Manifest_2_0_Clone", CUT_acm_ParamValid_Manifest_2_0_Clone);
}


static void CUT_acm_ParamValid_Manifest_2_0_Parse(void)
{
	Manifest_2_0 *man = NULL;
	STATUS status = ERROR;
	status = Manifest_2_0_Parse(NULL, &man);
	CU_ASSERT_EQUAL(status, ERROR);
	status = Manifest_2_0_Parse(NULL, NULL);
	CU_ASSERT_EQUAL(status, ERROR);
}


static void CUT_acm_ParamValid_Manifest_2_0_Serialize(void)
{
	Manifest_2_0 *man = &f_manifest;
	UserInterface_2_0 *ui = &f_ui;
	WebIntent_2_0 *intent = &f_intent;
	char *buffer = f_buffer;
	int size = 0;

	resetStates();

	size  = Manifest_2_0_Serialize(NULL, buffer);
	CU_ASSERT_EQUAL(size, 1);

	size = Manifest_2_0_Serialize(man, NULL);
	CU_ASSERT_EQUAL(size, 0);

	size = Manifest_2_0_Serialize(NULL, NULL);
	CU_ASSERT_EQUAL(size, 0);

	size = Manifest_2_0_Serialize(man, buffer);
	CU_ASSERT_EQUAL(size, 63);

	man->user_interfaces = &ui;
	man->n_user_interfaces = 1;
	size = Manifest_2_0_Serialize(man, buffer);
	CU_ASSERT_EQUAL(size, 148);

	man->user_interfaces[0]->n_intents = 1;
	man->user_interfaces[0]->intents = &intent;
	size = Manifest_2_0_Serialize(man, buffer);
	CU_ASSERT_EQUAL(size, 204);
}

static void  CUT_acm_ParamValid_Manifest_2_0_DeSerialize(void)
{
	Manifest_2_0 *man = &f_manifest;
	UserInterface_2_0 *ui = &f_ui;
	WebIntent_2_0 *intent = &f_intent;
	char *buffer = f_buffer;
	int size = 0;
	
	Manifest_2_0 *new_man = NULL;
	UserInterface_2_0 *new_ui = NULL;
	WebIntent_2_0 *new_intent = NULL;

	resetStates();

	size = Manifest_2_0_DeSerialize(NULL, buffer);
	CU_ASSERT_EQUAL(size, 0);
	
	size = Manifest_2_0_DeSerialize(&new_man, NULL);
	CU_ASSERT_EQUAL(size, 0);

	size = Manifest_2_0_DeSerialize(NULL, NULL);
	CU_ASSERT_EQUAL(size, 0);

	Manifest_2_0_Serialize(man, buffer);
	size = Manifest_2_0_DeSerialize(&new_man, buffer);
	CU_ASSERT_EQUAL(size, 63);
	Manifest_2_0_Delete(new_man);

	man->user_interfaces = &ui;
	man->n_user_interfaces = 1;
	Manifest_2_0_Serialize(man, buffer);
	size = Manifest_2_0_DeSerialize(&new_man, buffer);
	CU_ASSERT_EQUAL(size, 148);
	Manifest_2_0_Delete(new_man);

	man->user_interfaces[0]->n_intents = 1;
	man->user_interfaces[0]->intents = &intent;
	Manifest_2_0_Serialize(man, buffer);
	size = Manifest_2_0_DeSerialize(&new_man, buffer);
	CU_ASSERT_EQUAL(size, 204);
	Manifest_2_0_Delete(new_man);
}

static void  CUT_acm_ParamValid_Manifest_2_0_GetSerializedSize(void)
{
	STATUS status = ERROR;
	Manifest_2_0 *man = &f_manifest;
	UserInterface_2_0 *ui = &f_ui;
	WebIntent_2_0 *intent = &f_intent;
	char *buffer = f_buffer;
	int size =0;

	resetStates();

	CU_ASSERT_EQUAL(Manifest_2_0_GetSerializedSize(NULL), 1);

	size = Manifest_2_0_GetSerializedSize(man);
	CU_ASSERT_EQUAL(size, 63);

	man->user_interfaces = &ui;
	man->n_user_interfaces = 1;
	size = Manifest_2_0_GetSerializedSize(man);
	CU_ASSERT_EQUAL(size, 148);

	man->user_interfaces[0]->n_intents = 1;
	man->user_interfaces[0]->intents = &intent;
	size = Manifest_2_0_GetSerializedSize(man);
	CU_ASSERT_EQUAL(size, 204);

}
static void CUT_acm_ParamValid_Manifest_2_0_Clone(void)
{
	Manifest_2_0 *man = &f_manifest;
	UserInterface_2_0 *ui = &f_ui;
	WebIntent_2_0 *intent = &f_intent;
	char *buffer = f_buffer;
	int size1= 0;
	int size2= 0;
	
	Manifest_2_0 *new_man = NULL;
	UserInterface_2_0 *new_ui = NULL;
	WebIntent_2_0 *new_intent = NULL;

	resetStates();

	Manifest_2_0_Clone(man, &new_man);
	size1 = Manifest_2_0_GetSerializedSize(man);
	size2 = Manifest_2_0_GetSerializedSize(new_man);
	CU_ASSERT_EQUAL(size1, size2);

	man->user_interfaces = &ui;
	man->n_user_interfaces = 1;
	Manifest_2_0_Clone(man, &new_man);
	size1 = Manifest_2_0_GetSerializedSize(man);
	size2 = Manifest_2_0_GetSerializedSize(new_man);
	CU_ASSERT_EQUAL(size1, size2);

	man->user_interfaces[0]->n_intents = 1;
	man->user_interfaces[0]->intents = &intent;
	Manifest_2_0_Clone(man, &new_man);
	size1 = Manifest_2_0_GetSerializedSize(man);
	size2 = Manifest_2_0_GetSerializedSize(new_man);
	CU_ASSERT_EQUAL(size1, size2);
}

void resetStates()
{
        f_manifest.n_user_interfaces = 0;
        f_manifest.user_interfaces = NULL;
        f_ui.n_intents = 0;
        f_ui.intents = NULL;
}


static int Cunit_acm_init_suite( void )
{
	return ( 0 );
}



static int Cunit_acm_clean_suite( void )
{
	return ( 0 );
}



