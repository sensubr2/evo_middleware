/*
 * Copyright (c) Synamedia Limited 2024
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

/**
 * ============================
 * compctrl.cpp
 * ============================
 *
 * @Author - Sajith Kumar
 * @Created date - 05-12-2024
 *
 * @brief This file contains the Test case implementation for core_4_0/servmon/code/compctrl.c file.
  it has UNIT test cases for ActionSelectComponent and EnableComponent functions.
 */

#include <gtest/gtest.h>
#include <regex> // For regex validation

#include "compctrlMock.h"

namespace {

class CompCtrlMock
    : public ::testing::NiceMock<Core_4_0_Servmon_CompctrlMock>
{
};
}
class Core_4_0_Servmon_CompctrlTest : public EvoBaseFixture<CompCtrlMock>
{
    public:
       void SetUp(){}
       void TearDown(){}
};
/**************************************************************************************************
* Unit Test functions for Compcontrol.c of servmon in core_4_0 evolution middleware component.
* compcontrol :
*           Handles the control of Audio, Video and subtitle component.
*
*           @return Whether the request succeeded or failed to the caller.
**************************************************************************************************/

/**
* @Test Case Number: 1
* @breif : ActionSelectComponent function validation
*	   To test ctionSelectComponent function to check XCGetCoreConnection returning NOT_OK.
* @param[in]    :  component .
* @return       :  NOT_OK
**/
TEST_F(Core_4_0_Servmon_CompctrlTest, ActionSelectComponent_XCGetCoreConnection_Test_Negative)
{
    SVM_PL_SELECT_COMPONENT component;
    component.xconnection = 0;

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
                XCGetCoreConnection(testing::_,testing::_)).Times(1).WillOnce(Return(NOT_OK));

    EXPECT_EQ(NOT_OK, ActionSelectComponent(&component));
}
/**
* @Test Case Number: 2
* @breif : ActionSelectComponent function validation
*       To test ActionSelectComponent function to check pcc->state set to state XC_PENDING.
*       XCGetCoreConnection returning OK,
*       XCGetDecoderConsumer getting called and returning XC_DECODER_CONSUMER
* @param[in]    :  component .
* @return       :  NOT_OK
**/
TEST_F(Core_4_0_Servmon_CompctrlTest, ActionSelectComponent_XCGetCoreConnection_Test_Positive)
{
    CORE_CONNECTION pcc;
    SVM_PL_SELECT_COMPONENT component;
    XC_DECODER_CONSUMER dec_cons;
    int mod_num=0;

    component.xconnection = 0;
    pcc.state = XC_PENDING;

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
                XCGetCoreConnection(testing::_,testing::_)).Times(1).WillOnce(DoAll(SetArgPointee<1>(&pcc), Return(OK)));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
                XCGetDecoderConsumer(testing::_)).Times(1).WillOnce(Return(&dec_cons));

    EXPECT_EQ(NOT_OK, ActionSelectComponent(&component));
}

/**
* @Test Case Number: 3
* @breif : ActionSelectComponent function validation
*       To test ActionSelectComponent function to check pcc->state set to state XC_CONFIGURED.
*       XCGetCoreConnection returning OK,
*       XCGetDecoderConsumer getting called and returning XC_DECODER_CONSUMER
*       ExtractComponentType getting called and returning NOT_OK
* @param[in]    :  component .
* @return       :  NOT_OK
**/
TEST_F(Core_4_0_Servmon_CompctrlTest, ActionSelectComponent_ExtractComponentType_Test_Negative)
{
    CORE_CONNECTION pcc;
    SVM_PL_SELECT_COMPONENT component;
    XC_DECODER_CONSUMER dec_cons;
    int mod_num=0;

    pcc.state = XC_CONFIGURED;
    component.xconnection = 0;

    dec_cons.modules = (MODULE **)malloc(sizeof(MODULE *) * CT_END);
    for (mod_num = 0; mod_num < CT_END; mod_num++) {
       dec_cons.modules[mod_num] = (MODULE *)malloc(sizeof(MODULE *) * CT_END);
    }

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
                XCGetCoreConnection(testing::_,testing::_)).Times(1).WillOnce(DoAll(SetArgPointee<1>(&pcc), Return(OK)));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
                XCGetDecoderConsumer(testing::_)).Times(1).WillOnce(Return(&dec_cons));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
                ExtractComponentType(testing::_,testing::_,testing::_,testing::_)).Times(1).WillOnce(Return(NOT_OK));

    EXPECT_EQ(NOT_OK, ActionSelectComponent(&component));

    /* Free the allocated memory */
    for (mod_num = 0; mod_num < CT_END; mod_num++) {
       free(dec_cons.modules[mod_num]);
    }
    free(dec_cons.modules);
}

/**
* @Test Case Number: 4
* @breif : ActionSelectComponent function validation
*       To test ActionSelectComponent function to check pcc->state set to state XC_CONFIGURED.
*       XCGetCoreConnection returning OK,
*       XCGetDecoderConsumer getting called and returning XC_DECODER_CONSUMER
*       ExtractComponentType getting called and returning OK
*       CONTEXT_GetContextByXconnection getting called and returning NOT_OK
* @param[in]    :  component .
* @return       :  NOT_OK
**/
TEST_F(Core_4_0_Servmon_CompctrlTest, ActionSelectComponent_GetContextByXconnection_Test_Negative)
{
    CORE_CONNECTION pcc;
    SVM_PL_SELECT_COMPONENT component;
    XC_DECODER_CONSUMER dec_cons;
    int mod_num=0;
    COMPONENT_TYPE component_type=CT_VIDEO;

    pcc.state = XC_CONFIGURED;
    component.xconnection = 0;

    dec_cons.modules = (MODULE **)malloc(sizeof(MODULE *) * CT_END);
    memset(dec_cons.modules,0,sizeof(MODULE*) * CT_END);
    for (mod_num = 0; mod_num < CT_END; mod_num++) {
        dec_cons.modules[mod_num] = (MODULE *)malloc(sizeof(MODULE *) * CT_END);
        memset(dec_cons.modules[mod_num],0,sizeof(MODULE*) * CT_END);
        dec_cons.modules[mod_num]->method = (ModuleMethods*)malloc(sizeof(ModuleMethods));
        memset(dec_cons.modules[mod_num]->method,0,sizeof(ModuleMethods));
        dec_cons.modules[mod_num]->method->update = (UpdateMethods*)malloc(sizeof(UpdateMethods));
    }

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
                XCGetCoreConnection(testing::_,testing::_)).Times(1).WillOnce(DoAll(SetArgPointee<1>(&pcc), Return(OK)));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
                XCGetDecoderConsumer(testing::_)).Times(1).WillOnce(Return(&dec_cons));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
                ExtractComponentType(testing::_,testing::_,testing::_,testing::_)).Times(1).WillOnce(DoAll(SetArgPointee<2>(component_type),Return(OK)));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
                CONTEXT_GetContextByXconnection(testing::_,testing::_)).Times(1).WillOnce(Return(NOT_OK));

    EXPECT_EQ(NOT_OK, ActionSelectComponent(&component));

    /* Free the allocated memory */
    for (mod_num = 0; mod_num < CT_END; mod_num++) {
        free(dec_cons.modules[mod_num]->method->update);
        free(dec_cons.modules[mod_num]->method);
        free(dec_cons.modules[mod_num]);
    }
    free(dec_cons.modules);
}

/**
* @Test Case Number: 5
* @breif : ActionSelectComponent function validation
*       To test ActionSelectComponent function to check pcc->state set to state XC_CONFIGURED.
*       XCGetCoreConnection returning OK,
*       XCGetDecoderConsumer getting called and returning XC_DECODER_CONSUMER
*       ExtractComponentType getting called and returning OK
*       CONTEXT_GetContextByXconnection getting called and returning OK
*       IsModuleEnabled getting called and returning FALSE.
* @param[in]    :  component
* @return       :  OK
**/
TEST_F(Core_4_0_Servmon_CompctrlTest, ActionSelectComponent_IsModuleEnabled_Test_Positive)
{
    CORE_CONNECTION pcc;
    SVM_PL_SELECT_COMPONENT component;
    XC_DECODER_CONSUMER dec_cons;
    int mod_num=0;
    COMPONENT_TYPE component_type=CT_VIDEO;

    pcc.state = XC_CONFIGURED;
    component.xconnection = 0;

    dec_cons.modules = (MODULE **)malloc(sizeof(MODULE *) * CT_END);
    memset(dec_cons.modules,0,sizeof(MODULE*) * CT_END);
    for (mod_num = 0; mod_num < CT_END; mod_num++) {
        dec_cons.modules[mod_num] = (MODULE *)malloc(sizeof(MODULE *) * CT_END);
        memset(dec_cons.modules[mod_num],0,sizeof(MODULE*) * CT_END);
        dec_cons.modules[mod_num]->method = (ModuleMethods*)malloc(sizeof(ModuleMethods));
        memset(dec_cons.modules[mod_num]->method,0,sizeof(ModuleMethods));
        dec_cons.modules[mod_num]->method->update = (UpdateMethods*)malloc(sizeof(UpdateMethods));
    }

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
                XCGetCoreConnection(testing::_,testing::_)).Times(1).WillOnce(DoAll(SetArgPointee<1>(&pcc), Return(OK)));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
                XCGetDecoderConsumer(testing::_)).Times(1).WillOnce(Return(&dec_cons));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
                ExtractComponentType(testing::_,testing::_,testing::_,testing::_)).Times(1).WillOnce(DoAll(SetArgPointee<2>(component_type),Return(OK)));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
                CONTEXT_GetContextByXconnection(testing::_,testing::_)).Times(1).WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
                IsModuleEnabled(testing::_,testing::_)).Times(1).WillOnce(Return(FALSE));

    EXPECT_EQ(OK, ActionSelectComponent(&component));

    /* Free the allocated memory */
    for (mod_num = 0; mod_num < CT_END; mod_num++) {
        free(dec_cons.modules[mod_num]->method->update);
        free(dec_cons.modules[mod_num]->method);
        free(dec_cons.modules[mod_num]);
    }
    free(dec_cons.modules);
}

/**
* @Test Case Number: 6
* @breif : ActionSelectComponent function validation
*       To test ActionSelectComponent function to check pcc->state set to state XC_CONFIGURED
*              and the callback UpdatePid is getting called.
*       XCGetCoreConnection returning OK,
*       XCGetDecoderConsumer getting called and returning XC_DECODER_CONSUMER
*       ExtractComponentType getting called and returning OK
*       CONTEXT_GetContextByXconnection getting called and returning OK
*       IsModuleEnabled getting called and returning TRUE.
*       UpdatePid callback is getting called.
* @param[in]    :  component
* @return       :  OK
**/
TEST_F(Core_4_0_Servmon_CompctrlTest, ActionSelectComponent_IsModuleEnabled_callback_Test_Positive)
{
    CORE_CONNECTION pcc;
    SVM_PL_SELECT_COMPONENT component;
    XC_DECODER_CONSUMER dec_cons;
    int mod_num=0;
    COMPONENT_TYPE component_type=CT_VIDEO;

    pcc.state = XC_CONFIGURED;
    component.xconnection = 0;
    component.service_ref.service_id = 0;

    dec_cons.modules = (MODULE **)malloc(sizeof(MODULE *) * CT_END);
    memset(dec_cons.modules,0,sizeof(MODULE*) * CT_END);
    for (mod_num = 0; mod_num < CT_END; mod_num++) {
        dec_cons.modules[mod_num] = (MODULE *)malloc(sizeof(MODULE *) * CT_END);
        memset(dec_cons.modules[mod_num],0,sizeof(MODULE*) * CT_END);
        dec_cons.modules[mod_num]->method = (ModuleMethods*)malloc(sizeof(ModuleMethods));
        memset(dec_cons.modules[mod_num]->method,0,sizeof(ModuleMethods));
        dec_cons.modules[mod_num]->method->update = (UpdateMethods*)malloc(sizeof(UpdateMethods));
        dec_cons.modules[mod_num]->method->update->Pids = MockUpdatePid;
        dec_cons.modules[mod_num]->pdc = (decoder_consumer*)malloc(sizeof(decoder_consumer));
        dec_cons.modules[mod_num]->pdc->cons.pcc = (core_connection*)malloc(sizeof(core_connection));
        dec_cons.modules[mod_num]->pdc->cons.pcc->xconnection = 0;
    }

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
                XCGetCoreConnection(testing::_,testing::_)).Times(1).WillOnce(DoAll(SetArgPointee<1>(&pcc), Return(OK)));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
                XCGetDecoderConsumer(testing::_)).Times(1).WillOnce(Return(&dec_cons));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
                ExtractComponentType(testing::_,testing::_,testing::_,testing::_)).Times(1).WillOnce(DoAll(SetArgPointee<2>(component_type),Return(OK)));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
                CONTEXT_GetContextByXconnection(testing::_,testing::_)).Times(1).WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
                IsModuleEnabled(testing::_,testing::_)).Times(1).WillOnce(Return(TRUE));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
                UpdatePid(testing::_,testing::_)).Times(1);//No Return Since UpdatePid returns Void

    EXPECT_EQ(OK, ActionSelectComponent(&component));

    /* Free the allocated memory */
    for (mod_num = 0; mod_num < CT_END; mod_num++) {
        free(dec_cons.modules[mod_num]->pdc->cons.pcc);
        free(dec_cons.modules[mod_num]->pdc);
        free(dec_cons.modules[mod_num]->method->update);
        free(dec_cons.modules[mod_num]->method);
        free(dec_cons.modules[mod_num]);
    }
    free(dec_cons.modules);
}


/**
* @Test Case Number: 7
* @breif : EnableComponent function validation
*	   To test EnableComponent function to check XCGetCoreConnection returning NOT_OK.
* @param[in]    :  context and component Type set to CT_END.
* @return       :  Void
**/
TEST_F(Core_4_0_Servmon_CompctrlTest, EnableComponent_XCGetCoreConnection_Test_Negative)
{
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
                XCGetCoreConnection(testing::_,testing::_)).Times(1).WillOnce(Return(NOT_OK));
    CONTEXT context;
    context.xconn=0;
    EnableComponent(&context,CT_END); /* CT_END used So that no Component Type Matches and not relavent */
}

/**
* @Test Case Number: 8
* @breif : EnableComponent function validation
*       To test EnableComponent function to check pcc->state set to state XC_ESTABLISHED.
*       XCGetCoreConnection returning OK
* @param[in]    :  context and component Type set to CT_END.
* @return       :  Void
**/
TEST_F(Core_4_0_Servmon_CompctrlTest, EnableComponent_XCGetCoreConnection_Test_Positive)
{
    CORE_CONNECTION pcc;

    pcc.state = XC_ESTABLISHED;
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
                XCGetCoreConnection(testing::_,testing::_)).Times(1).WillOnce(DoAll(SetArgPointee<1>(&pcc), Return(OK)));
    CONTEXT context;
    context.xconn=0;
    EnableComponent(&context,CT_END); /* CT_END used So that no Component Type Matches and not relavent */
}

/**
* @Test Case Number: 9
* @breif : EnableComponent function validation
*       To test EnableComponent function to check pcc->state set to state XC_RUNNING.
*       XCGetCoreConnection returning OK,
*       GetCurrentServiceId getting called
*       XCGetDecoderConsumer getting called and returning XC_DECODER_CONSUMER
* @param[in]    :  context and component Type set to CT_END.
* @return       :  Void
**/
TEST_F(Core_4_0_Servmon_CompctrlTest, EnableComponent_For_Loop_Test_Positive)
{
    CORE_CONNECTION pcc;
    XC_DECODER_CONSUMER dec_cons;
    int mod_num=0;

    dec_cons.modules = (MODULE **)malloc(sizeof(MODULE *) * CT_END);
    for (mod_num = 0; mod_num < CT_END; mod_num++) {
       dec_cons.modules[mod_num] = (MODULE *)malloc(sizeof(MODULE *) * CT_END);
    }

    pcc.state = XC_RUNNING;
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
                XCGetCoreConnection(testing::_,testing::_)).Times(1).WillOnce(DoAll(SetArgPointee<1>(&pcc), Return(OK)));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
                GetCurrentServiceId(testing::_,testing::_)).Times(1);//No Return Since GetCurrentServiceId returns Void
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
                XCGetDecoderConsumer(testing::_)).Times(1).WillOnce(Return(&dec_cons));
    CONTEXT context;
    context.xconn=0;
    EnableComponent(&context,CT_END); /* CT_END So that no Component Type Matches */

    /* Free the allocated memory */
    for (mod_num = 0; mod_num < CT_END; mod_num++) {
       free(dec_cons.modules[mod_num]);
    }
    free(dec_cons.modules);
}

/**
* @Test Case Number: 10
* @breif : EnableComponent function validation
*       To test EnableComponent function call with CT_VIDEO and pcc->state set to state XC_RUNNING.
*       XCGetCoreConnection returning OK,
*       GetCurrentServiceId getting called.
*       XCGetDecoderConsumer getting called and returning XC_DECODER_CONSUMER.
*       UpdatePid callback getting called.
* @param[in]    :  context and component Type set to CT_VIDEO.
* @return       :  Void
**/
TEST_F(Core_4_0_Servmon_CompctrlTest, EnableComponent_For_Loop_CallBack_Test_Positive)
{
    CORE_CONNECTION pcc;
    XC_DECODER_CONSUMER dec_cons;
    int mod_num=0;
    CONTEXT context;
    context.xconn=0;

    pcc.state = XC_RUNNING;
    dec_cons.modules = (MODULE **)malloc(sizeof(MODULE *) * CT_END);
    memset(dec_cons.modules,0,sizeof(MODULE*) * CT_END);
    for (mod_num = 0; mod_num < CT_END; mod_num++) {
        dec_cons.modules[mod_num] = (MODULE *)malloc(sizeof(MODULE *) * CT_END);
        memset(dec_cons.modules[mod_num],0,sizeof(MODULE*) * CT_END);
        dec_cons.modules[mod_num]->method = (ModuleMethods*)malloc(sizeof(ModuleMethods));
        memset(dec_cons.modules[mod_num]->method,0,sizeof(ModuleMethods));
        dec_cons.modules[mod_num]->method->update = (UpdateMethods*)malloc(sizeof(UpdateMethods));
        dec_cons.modules[mod_num]->method->update->Pids = MockUpdatePid;
    }

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
                XCGetCoreConnection(testing::_,testing::_)).Times(1).WillOnce(DoAll(SetArgPointee<1>(&pcc), Return(OK)));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
                GetCurrentServiceId(testing::_,testing::_)).Times(1);//No Return Since GetCurrentServiceId returns Void
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
                XCGetDecoderConsumer(testing::_)).Times(1).WillOnce(Return(&dec_cons));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
                UpdatePid(testing::_,0)).Times(1);//No Return Since UpdatePid returns Void and serviceId parameter to be 0

    EnableComponent(&context,CT_VIDEO); /* CT_VIDEO So that Video Component Type Matches */

    /* Free the allocated memory */
    for (mod_num = 0; mod_num < CT_END; mod_num++) {
        free(dec_cons.modules[mod_num]->method->update);
        free(dec_cons.modules[mod_num]->method);
        free(dec_cons.modules[mod_num]);
    }
    free(dec_cons.modules);
}

/**
* @Test Case Number: 11
* @breif : EnableComponent function validation
*       To test EnableComponent function call with CT_END and pcc->state set to state XC_RUNNING.
*       XCGetCoreConnection returning OK,
*       GetCurrentServiceId getting called.
*       XCGetDecoderConsumer getting called and returning XC_DECODER_CONSUMER.
* @param[in]    :  context and component Type set to CT_END.
* @return       :  Void
**/
TEST_F(Core_4_0_Servmon_CompctrlTest, EnableComponent_For_Loop_CT_END_Positive)
{
    CORE_CONNECTION pcc;
    XC_DECODER_CONSUMER dec_cons;
    int mod_num=0;

    CONTEXT context;
    context.xconn=0;

    pcc.state = XC_RUNNING;
    dec_cons.modules = (MODULE **)malloc(sizeof(MODULE *) * CT_END);
    memset(dec_cons.modules,0,sizeof(MODULE*) * CT_END);
    for (mod_num = 0; mod_num < CT_END; mod_num++) {
        dec_cons.modules[mod_num] = (MODULE *)malloc(sizeof(MODULE *) * CT_END);
        memset(dec_cons.modules[mod_num],0,sizeof(MODULE*) * CT_END);
        dec_cons.modules[mod_num]->method = (ModuleMethods*)malloc(sizeof(ModuleMethods));
        memset(dec_cons.modules[mod_num]->method,0,sizeof(ModuleMethods));
        dec_cons.modules[mod_num]->method->update = (UpdateMethods*)malloc(sizeof(UpdateMethods));
        dec_cons.modules[mod_num]->method->update->Pids = MockUpdatePid;
    }

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
                XCGetCoreConnection(testing::_,testing::_)).Times(1).WillOnce(DoAll(SetArgPointee<1>(&pcc), Return(OK)));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
                GetCurrentServiceId(testing::_,testing::_)).Times(1);//No Return Since GetCurrentServiceId returns Void
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
                XCGetDecoderConsumer(testing::_)).Times(1).WillOnce(Return(&dec_cons));

    EnableComponent(&context,CT_END); /* CT_END So that no Component Type Matches */

    /* Free the allocated memory */
    for (mod_num = 0; mod_num < CT_END; mod_num++) {
        free(dec_cons.modules[mod_num]->method->update);
        free(dec_cons.modules[mod_num]->method);
        free(dec_cons.modules[mod_num]);
    }
    free(dec_cons.modules);
}

/**
* @Test Case Number: 12
* @breif : UpdateCaSystem Function Validation
  To test UpdateCaSystem Function to check ActionEnableCaService returning OK
* @param[in]    : None
* @return       : OK
**/
TEST_F(Core_4_0_Servmon_CompctrlTest, UpdateCaSystem_Test_Positive )
{
  XCONNECTION xconnection = 0;
  EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
                ActionEnableCaService(testing::_)).Times(1).WillOnce(testing::Return(OK));
  UpdateCaSystem(xconnection);
}

/**
* @Test Case Number: 13
* @breif : UpdateCaSystem Function Validation
  To test UpdateCaSystem Function to check ActionEnableCaService returning NOT_OK
* @param[in]    :  None
* @return       :  NOT_OK
**/
TEST_F(Core_4_0_Servmon_CompctrlTest, UpdateCaSystem_Test_Negative)
{
  XCONNECTION xconnection = 0;
  EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
                ActionEnableCaService(testing::_)).Times(1).WillOnce(testing::Return(NOT_OK));
  UpdateCaSystem(xconnection);
}

/**
* @Test Case Number: 14
* @breif : DisableCaSystem Function Validation
  To Test the DisableCaSystem function to check OSQEasyPost returning OK
* @param[in]    : None
* @return       : OK
**/
TEST_F(Core_4_0_Servmon_CompctrlTest, DisableCaSystem_Test_Positive)
{
  XCONNECTION xconnection = 0;
  SVM_PL_DISABLE_CA_SERVICE pld_disable_ca;
  EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
                OSQEasyPost(testing::_, sizeof(pld_disable_ca), SVM_EV_QUEUE, SVM_TASK, SVM_TASK, SVM_EV_DISABLE_CA_SERVICE)).Times(1).WillOnce(testing::Return(OK));
  DisableCaSystem(xconnection);
}


/**
* @Test Case Number: 15
* @breif : DisableCaSystem Function Validation
  To Test the DisableCaSystem function to check OSQEasyPost returning NOT_OK
* @param[in]    :  None
* @return       :  NOT_OK
**/
TEST_F(Core_4_0_Servmon_CompctrlTest, DisableCaSystem_Test_Negative)
{
  XCONNECTION xconnection = 0;
  SVM_PL_DISABLE_CA_SERVICE pld_disable_ca;
  EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
                OSQEasyPost(testing::_, sizeof(pld_disable_ca), SVM_EV_QUEUE, SVM_TASK, SVM_TASK, SVM_EV_DISABLE_CA_SERVICE)).Times(1).WillOnce(testing::Return(NOT_OK));
  DisableCaSystem(xconnection);
}

/**
* @Test Case Number: 16
* @breif : EnquireCurrentLanguage function validation
*       To test EnquireCurrentLanguage function for an audio component with no language data.
* @param[in]    :  module, preference, language
* @return       :  NOT_OK
**/
TEST_F(Core_4_0_Servmon_CompctrlTest, EnquireCurrentLanguage_AudioComponent_NoLanguageData) {
    MODULE module;
    LANG_PREF preference;
    ISO639 language;
    struct AudioData audio_data;

    module.type = CT_AUDIO;
    module.running_status = CS_NOT_RUNNING;
    audio_data.language_data = nullptr;
    module.extra_module_data.audio_data = &audio_data;

    EXPECT_EQ(EnquireCurrentLanguage(&module, &preference, &language), NOT_OK);
}

/**
* @Test Case Number: 17
* @breif : EnquireCurrentLanguage function validation
*       To test EnquireCurrentLanguage function for a subtitle component with no language data.
* @param[in]    :  module, preference, language
* @return       :  NOT_OK
**/
TEST_F(Core_4_0_Servmon_CompctrlTest, EnquireCurrentLanguage_SubtitleComponent_NoLanguageData) {
    MODULE module;
    LANG_PREF preference;
    ISO639 language;
    struct SubtitlesData subtitles_data;

    module.type = CT_SUBTITLES;
    module.running_status = CS_NOT_RUNNING;
    subtitles_data.language_data = nullptr;
    module.extra_module_data.subtitles_data = &subtitles_data;

    EXPECT_EQ(EnquireCurrentLanguage(&module, &preference, &language), NOT_OK);
}

/**
* @Test Case Number: 18
* @breif : EnquireCurrentLanguage function validation
*       To test EnquireCurrentLanguage function for an audio component with default language data.
* @param[in]    :  module, preference, language
* @return       :  OK
**/
TEST_F(Core_4_0_Servmon_CompctrlTest, EnquireCurrentLanguage_AudioComponent_DefaultLanguage) {
    MODULE module;
    LANG_PREF preference;
    ISO639 language;
    struct LanguageData language_data;
    struct AudioData audio_data;

    module.type = CT_AUDIO;
    module.running_status = CS_RUNNING;
    audio_data.language_data = &language_data;
    module.extra_module_data.audio_data = &audio_data;

    language_data.current_preference = DEFAULT_LANG;
    language_data.current_language = { 'e', 'n', 'g' };

    EXPECT_EQ(EnquireCurrentLanguage(&module, &preference, &language), OK);
    EXPECT_EQ(preference, DEFAULT_LANG);
    EXPECT_EQ(language.lang[0], 'e');
    EXPECT_EQ(language.lang[1], 'n');
    EXPECT_EQ(language.lang[2], 'g');
}

/**
* @Test Case Number: 19
* @breif : EnquireCurrentLanguage function validation
*       To test EnquireCurrentLanguage function for a subtitle component with default language data.
* @param[in]    :  module, preference, language
* @return       :  OK
**/
TEST_F(Core_4_0_Servmon_CompctrlTest, EnquireCurrentLanguage_SubtitleComponent_DefaultLanguage) {
    MODULE module;
    LANG_PREF preference;
    ISO639 language;
    struct LanguageData language_data;
    struct SubtitlesData subtitles_data;

    module.type = CT_SUBTITLES;
    module.running_status = CS_RUNNING;
    subtitles_data.language_data = &language_data;
    module.extra_module_data.subtitles_data = &subtitles_data;

    language_data.current_preference = DEFAULT_LANG;
    language_data.current_language = { 'f', 'r', 'a' };

    EXPECT_EQ(EnquireCurrentLanguage(&module, &preference, &language), OK);
    EXPECT_EQ(preference, DEFAULT_LANG);
    EXPECT_EQ(language.lang[0], 'f');
    EXPECT_EQ(language.lang[1], 'r');
    EXPECT_EQ(language.lang[2], 'a');
}

/**
* @Test Case Number: 20
* @breif : EnquireCurrentLanguage function validation
*       To test EnquireCurrentLanguage function for an audio component with empty language data.
* @param[in]    :  module, preference, language
* @return       :  OK
**/
TEST_F(Core_4_0_Servmon_CompctrlTest, EnquireCurrentLanguage_AudioComponent_EmptyLanguage) {
    MODULE module;
    LANG_PREF preference;
    ISO639 language;
    struct LanguageData language_data;
    struct AudioData audio_data;

    module.type = CT_AUDIO;
    module.running_status = CS_RUNNING;
    audio_data.language_data = &language_data;
    module.extra_module_data.audio_data = &audio_data;

    language_data.current_preference = OVERRIDE_LANG;
    language_data.current_language = { 0, 0, 0 };

    EXPECT_EQ(EnquireCurrentLanguage(&module, &preference, &language), OK);
    EXPECT_EQ(preference, OVERRIDE_LANG);
    EXPECT_EQ(language.lang[0], 0);
    EXPECT_EQ(language.lang[1], 0);
    EXPECT_EQ(language.lang[2], 0);
}

/**
* @Test Case Number: 21
* @breif : EnquireCurrentLanguage function validation
*       To test EnquireCurrentLanguage function for a subtitle component with empty language data.
* @param[in]    :  module, preference, language
* @return       :  OK
**/
TEST_F(Core_4_0_Servmon_CompctrlTest, EnquireCurrentLanguage_SubtitleComponent_EmptyLanguage) {
    MODULE module;
    LANG_PREF preference;
    ISO639 language;
    struct LanguageData language_data;
    struct SubtitlesData subtitles_data;

    module.type = CT_SUBTITLES;
    module.running_status = CS_RUNNING;
    subtitles_data.language_data = &language_data;
    module.extra_module_data.subtitles_data = &subtitles_data;

    language_data.current_preference = OVERRIDE_LANG;
    language_data.current_language = { 0, 0, 0 };

    EXPECT_EQ(EnquireCurrentLanguage(&module, &preference, &language), OK);
    EXPECT_EQ(preference, OVERRIDE_LANG);
    EXPECT_EQ(language.lang[0], 0);
    EXPECT_EQ(language.lang[1], 0);
    EXPECT_EQ(language.lang[2], 0);
}

/**
* @Test Case Number: 22
* @breif : EnquireCurrentLanguage function validation
*       To test EnquireCurrentLanguage function for an audio component with specific language data.
* @param[in]    :  module, preference, language
* @return       :  OK
**/
TEST_F(Core_4_0_Servmon_CompctrlTest, EnquireCurrentLanguage_AudioComponent_SpecificLanguage) {
    MODULE module;
    LANG_PREF preference;
    ISO639 language;
    struct LanguageData language_data;
    struct AudioData audio_data;

    module.type = CT_AUDIO;
    module.running_status = CS_RUNNING;
    audio_data.language_data = &language_data;
    module.extra_module_data.audio_data = &audio_data;

    language_data.current_preference = PREF1_LANG;
    language_data.current_language = { 'i', 't', 'a' };

    EXPECT_EQ(EnquireCurrentLanguage(&module, &preference, &language), OK);
    EXPECT_EQ(preference, PREF1_LANG);
    EXPECT_EQ(language.lang[0], 'i');
    EXPECT_EQ(language.lang[1], 't');
    EXPECT_EQ(language.lang[2], 'a');
}

/**
* @Test Case Number: 23
* @breif : EnquireCurrentLanguage function validation
*       To test EnquireCurrentLanguage function for a subtitle component with specific language data.
* @param[in]    :  module, preference, language
* @return       :  OK
**/
TEST_F(Core_4_0_Servmon_CompctrlTest, EnquireCurrentLanguage_SubtitleComponent_SpecificLanguage) {
    MODULE module;
    LANG_PREF preference;
    ISO639 language;
    struct LanguageData language_data;
    struct SubtitlesData subtitles_data;

    module.type = CT_SUBTITLES;
    module.running_status = CS_RUNNING;
    subtitles_data.language_data = &language_data;
    module.extra_module_data.subtitles_data = &subtitles_data;

    language_data.current_preference = PREF2_LANG;
    language_data.current_language = { 'j', 'p', 'n' };

    EXPECT_EQ(EnquireCurrentLanguage(&module, &preference, &language), OK);
    EXPECT_EQ(preference, PREF2_LANG);
    EXPECT_EQ(language.lang[0], 'j');
    EXPECT_EQ(language.lang[1], 'p');
    EXPECT_EQ(language.lang[2], 'n');
}

/**
* @Test Case Number: 24
* @brief : EnquireCurrentAudioType function validation
*          To test EnquireCurrentAudioType function to check SearchPmtForCurrentAudioInfo returning NOT_OK.
* @param[in]    :  xconn, self, audio_type, service_id.
* @return       :  NOT_OK
**/
TEST_F(Core_4_0_Servmon_CompctrlTest, EnquireCurrentAudioType_SearchPmtForCurrentAudioInfo_Test_Negative)
{
    XCONNECTION xconn = 0;
    MODULE self;
    AUDIO_COMPONENT_TYPE audio_type;
    struct AudioData audio_data;// This was added explicitly missed by CoPilot
    self.extra_module_data.audio_data = &audio_data;// This was added explicitly missed by CoPilot
    USHORT service_id = 0;

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), SearchPmtForCurrentAudioInfo(_, _, _, _, _))
        .WillOnce(Return(NOT_OK));

    self.running_status = CS_RUNNING;

    EXPECT_EQ(EnquireCurrentAudioType(xconn, &self, &audio_type, service_id), NOT_OK);
}

/**
* @Test Case Number: 25
* @brief : EnquireCurrentAudioType function validation
*          To test EnquireCurrentAudioType function to check SearchPmtForCurrentAudioInfo returning OK.
*          Validate audio_type parameter.
* @param[in]    :  xconn, self, audio_type, service_id.
* @return       :  OK
**/
TEST_F(Core_4_0_Servmon_CompctrlTest, EnquireCurrentAudioType_SearchPmtForCurrentAudioInfo_Test_Positive)
{
    XCONNECTION xconn = 0;
    MODULE self;
    AUDIO_COMPONENT_TYPE audio_type;// This was added explicitly missed by CoPilot
    USHORT service_id = 0;
    CURRENT_AUDIO_INFO audio_info;
    struct AudioData audio_data;
    self.extra_module_data.audio_data = &audio_data;// This was added explicitly missed by CoPilot
    audio_info.type = MPEG_ONE_AUDIO;

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), SearchPmtForCurrentAudioInfo(_, _, _, _, _))
        .WillOnce(DoAll(SetArgPointee<3>(audio_info), Return(OK)));

    self.running_status = CS_RUNNING;

    EXPECT_EQ(EnquireCurrentAudioType(xconn, &self, &audio_type, service_id), OK);
    EXPECT_EQ(audio_type, MPEG_ONE_AUDIO);
}

/**
* @Test Case Number: 26
* @brief : EnquireCurrentAudioType function validation
*          To test EnquireCurrentAudioType function to check self.running_status set to CS_NOT_RUNNING.
*          Validate audio_type parameter.
* @param[in]    :  xconn, self, audio_type, service_id.
* @return       :  NOT_OK
**/
TEST_F(Core_4_0_Servmon_CompctrlTest, EnquireCurrentAudioType_SelfNotRunning_Test_Negative)
{
    XCONNECTION xconn = 0;
    MODULE self;
    AUDIO_COMPONENT_TYPE audio_type;// This was added explicitly missed by CoPilot
    USHORT service_id = 0;
    struct AudioData audio_data;
    self.extra_module_data.audio_data = &audio_data;// This was added explicitly missed by CoPilot

    self.running_status = CS_NOT_RUNNING;
    EXPECT_EQ(EnquireCurrentAudioType(xconn, &self, &audio_type, service_id), NOT_OK);
}

/**
* @Test Case Number: 27
* @brief : EnquireCurrentAudioType function validation
*          To test EnquireCurrentAudioType function to check self.running_status set to CS_RUNNING.
*          Validate audio_type parameter.
* @param[in]    :  xconn, self, audio_type, service_id.
* @return       :  OK
**/
TEST_F(Core_4_0_Servmon_CompctrlTest, EnquireCurrentAudioType_SelfRunning_Test_Positive)
{
    XCONNECTION xconn = 0;
    MODULE self;
    AUDIO_COMPONENT_TYPE audio_type;// This was added explicitly missed by CoPilot
    USHORT service_id = 0;
    CURRENT_AUDIO_INFO audio_info;
    struct AudioData audio_data;
    self.extra_module_data.audio_data = &audio_data;// This was added explicitly missed by CoPilot
    audio_info.type = MPEG_TWO_AUDIO;

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), SearchPmtForCurrentAudioInfo(_, _, _, _, _))
        .WillOnce(DoAll(SetArgPointee<3>(audio_info), Return(OK)));

    self.running_status = CS_RUNNING;

    EXPECT_EQ(EnquireCurrentAudioType(xconn, &self, &audio_type, service_id), OK);
    EXPECT_EQ(audio_type, MPEG_TWO_AUDIO);
}
extern SVM_TIMER svm_timers_array[MAX_TIMERS_SVM];// This was added explicitly missed by CoPilot
/**
* @Test Case Number: 28
* @brief : ActionControlTimeout function validation
*          To test ActionControlTimeout function to check if the timer ID is not found.
*          **** This Test is added Manualy for not found timer ID XCGetCoreConnection should not be called.
* @param[in]    :  payload .
* @return       :  NOT_OK
**/
TEST_F(Core_4_0_Servmon_CompctrlTest, ActionControlTimeout_TimerIdNotFound_Test_Negative)
{
    EV_PL_TIMER_TIMEOUT payload;
    payload.TimerId = 1234; // Some random timer ID

    EXPECT_EQ(ActionControlTimeout(&payload), NOT_OK);
}
/**
* @Test Case Number: 29
* @brief : ActionControlTimeout function validation
*          To test ActionControlTimeout function to check if the timer ID is not found.
* @param[in]    :  payload .
* @return       :  NOT_OK
**/
TEST_F(Core_4_0_Servmon_CompctrlTest, ActionControlTimeout_TimerIdFound_Test_Negative)
{
    EV_PL_TIMER_TIMEOUT payload;
    payload.TimerId = 1234; // Some random timer ID

    //This is required becuase no Timer will be set and the function for loop will loop through without any entry
    svm_timers_array[CT_VIDEO].timer_id= payload.TimerId;// This was added explicitly missed by CoPilot
    svm_timers_array[CT_VIDEO].in_use = TRUE;// This was added explicitly missed by CoPilot

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), XCGetCoreConnection(_, _)).Times(1).WillOnce(Return(NOT_OK));

    EXPECT_EQ(ActionControlTimeout(&payload), NOT_OK);
}

/**
* @Test Case Number: 30
* @brief : ActionControlTimeout function validation
*          To test ActionControlTimeout function to check if the core connection is not OK.
* @param[in]    :  payload .
* @return       :  NOT_OK
**/
TEST_F(Core_4_0_Servmon_CompctrlTest, ActionControlTimeout_CoreConnectionNotOK_Test_Negative)
{
    EV_PL_TIMER_TIMEOUT payload;
    payload.TimerId = svm_timers_array[CT_VIDEO].timer_id; // Assuming this is a valid timer ID

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), XCGetCoreConnection(_, _)).WillOnce(Return(NOT_OK));

    EXPECT_EQ(ActionControlTimeout(&payload), NOT_OK);
}

/**
* @Test Case Number: 31
* @brief : ActionControlTimeout function validation
*          To test ActionControlTimeout function to check if the component state is CS_WAITING_RUNNING.
* @param[in]    :  payload .
* @return       :  OK
**/
TEST_F(Core_4_0_Servmon_CompctrlTest, ActionControlTimeout_ComponentStateWaitingRunning_Test_Positive)
{
    EV_PL_TIMER_TIMEOUT payload;
    payload.TimerId = svm_timers_array[CT_VIDEO].timer_id; // Assuming this is a valid timer ID
    struct decoder_consumer pdc;

    CORE_CONNECTION pcc;
    XC_DECODER_CONSUMER dec_cons;
    int mod_num=0;
    pdc.cons.pcc = &pcc;

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), XCGetCoreConnection(_, _)).WillOnce(DoAll(SetArgPointee<1>(&pcc), Return(OK)));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), XCGetDecoderConsumer(_)).WillOnce(Return(&dec_cons));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), XCGetLock()).Times(2);
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), XCFreeLock()).Times(2);


    dec_cons.modules = (MODULE **)malloc(sizeof(MODULE *) * CT_END);
    for (mod_num = CT_VIDEO; mod_num < CT_END; mod_num++) {
       dec_cons.modules[mod_num] = (MODULE *)malloc(sizeof(MODULE *) * CT_END);
       dec_cons.modules[mod_num]->pdc = &pdc;
    }
    dec_cons.modules[CT_VIDEO]->timer_id = payload.TimerId;
    dec_cons.modules[CT_VIDEO]->running_status = CS_WAITING_RUNNING;


    EXPECT_EQ(ActionControlTimeout(&payload), OK);
    EXPECT_EQ(dec_cons.modules[CT_VIDEO]->running_status, CS_RUNNING_TIMEOUT);
    EXPECT_EQ(dec_cons.modules[CT_VIDEO]->timer_id, NULL_TIMER);
    EXPECT_EQ(svm_timers_array[CT_VIDEO].in_use, FALSE);

    /* Free the allocated memory */
    for (mod_num = CT_VIDEO; mod_num < CT_END; mod_num++) {
       free(dec_cons.modules[mod_num]);
    }
    free(dec_cons.modules);
}

/**
* @Test Case Number: 32
* @brief : ActionControlTimeout function validation
*          To test ActionControlTimeout function to check if the component state is not CS_WAITING_RUNNING.
* @param[in]    :  payload .
* @return       :  OK
**/
TEST_F(Core_4_0_Servmon_CompctrlTest, ActionControlTimeout_ComponentStateNotWaitingRunning_Test_Positive)
{
    EV_PL_TIMER_TIMEOUT payload;
    payload.TimerId = svm_timers_array[0].timer_id; // Assuming this is a valid timer ID

    CORE_CONNECTION pcc;
    XC_DECODER_CONSUMER dec_cons;
    MODULE module;
    module.timer_id = payload.TimerId;
    module.running_status = CS_RUNNING;

    EXPECT_EQ(ActionControlTimeout(&payload), NOT_OK);

    EXPECT_EQ(module.running_status, CS_RUNNING);
}

/**
* @Test Case Number: 33
* @brief : Combined test for ActionAudioResourceRelease and ActionAudioResourceReacquire functions
*          ActionAudioResourceRelease - Component is disabled successfully.
*          ActionAudioResourceReacquire - Component is enabled successfully.
*          Tests the DisableComponent function to ensure it correctly disables a component when all conditions are met.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(Core_4_0_Servmon_CompctrlTest, ActionAudioResourceReleaseAndReacquire_DisableAndEnableComponentTestPositive) {
    CORE_CONNECTION pcc;
    XC_DECODER_CONSUMER dec_cons;
    MODULE *module = (MODULE*)malloc(sizeof(MODULE));
    ModuleMethods module_methods;
    UpdateMethods update_methods;
    int mod_num=0;
    CONTEXT context;
    context.xconn=1;
    XCONNTYPE xconn_type = XCONNTYPE_LIVE_VIEWING;

    pcc.state = XC_RUNNING;

    module->type = CT_VIDEO;
    module->running_status = CS_RUNNING;
    module->method = &module_methods;
    module->method->update = &update_methods;
    update_methods.Pids = MockUpdatePid;
    module->method->Disable = MockDisablePid;

    dec_cons.modules = (MODULE **)malloc(sizeof(MODULE *) * CT_END);
    memset(dec_cons.modules, 0, sizeof(MODULE*) * CT_END);
    for (mod_num = 0; mod_num < CT_END; mod_num++) {
        if (mod_num != CT_VIDEO) {
            dec_cons.modules[mod_num] = (MODULE *)malloc(sizeof(MODULE));
            memset(dec_cons.modules[mod_num], 0, sizeof(MODULE));
            dec_cons.modules[mod_num]->method = (ModuleMethods*)malloc(sizeof(ModuleMethods));
            memset(dec_cons.modules[mod_num]->method, 0, sizeof(ModuleMethods));
            dec_cons.modules[mod_num]->method->update = (UpdateMethods*)malloc(sizeof(UpdateMethods));
            dec_cons.modules[mod_num]->method->update->Pids = MockUpdatePid;
            dec_cons.modules[mod_num]->method->Disable = MockDisablePid;
            dec_cons.modules[mod_num]->running_status = CS_RUNNING;
            dec_cons.modules[mod_num]->type = CT_AUDIO;
        } else {
            dec_cons.modules[mod_num] = module;
        }
    }
    dec_cons.modules[CT_VIDEO] = module;

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), IsAllMediaDevicesClosed())
        .Times(1)
        .WillOnce(Return(FALSE));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), XCGetAudioDecoderXconnection())
        .Times(1)
        .WillOnce(Return(1));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         CONTEXT_GetContextByXconnection(testing::_, testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<1>(&context), Return(OK)));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         XCGetCoreConnection(context.xconn, testing::_))
        .Times(2)
        .WillRepeatedly(DoAll(SetArgPointee<1>(&pcc), Return(OK)));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         XCGetDecoderConsumer(testing::_))
        .Times(1)
        .WillOnce(Return(&dec_cons));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         DisablePid(testing::_))
        .Times(1);

    EXPECT_EQ(ActionAudioResourceRelease(), OK);

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), IsAllMediaDevicesClosed())
        .Times(1)
        .WillOnce(Return(FALSE));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), XCGetAudioDecoderXconnection())
        .Times(1)
        .WillOnce(Return(1));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         CONTEXT_GetContextByXconnection(testing::_, testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<1>(&context), Return(OK)));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         HDIReaquireAudioResources(testing::_, testing::_))
        .Times(1)
        .WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         XCGetXconnType(testing::_, testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<1>(xconn_type), Return(OK)));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         XCGetCoreConnection(testing::_,testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<1>(&pcc), Return(OK)));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         GetCurrentServiceId(testing::_,testing::_))
        .Times(1);
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         XCGetDecoderConsumer(testing::_))
        .Times(1)
        .WillOnce(Return(&dec_cons));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         UpdatePid(testing::_, testing::_))
        .Times(1);
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         ActionEnableCaService(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    EXPECT_EQ(ActionAudioResourceReacquire(),OK);

    /*Free the allocated memory*/
    for (mod_num = 0; mod_num < CT_END; mod_num++) {
        if (mod_num != CT_VIDEO) {
            free(dec_cons.modules[mod_num]->method->update);
            free(dec_cons.modules[mod_num]->method);
            free(dec_cons.modules[mod_num]);
        }
    }
    free(dec_cons.modules);
    free(module);
}

/**
 * @Test Case Number: 34
 * @brief : Combined test for ActionAudioResourceRelease and ActionAudioResourceReacquire functions.
 *          Test when audio resources are released and reacquired successfully.
 * @param[in]    :  None
 * @return       :  OK
 */
TEST_F(Core_4_0_Servmon_CompctrlTest, ActionAudioResourceReleaseAndReacquire_TestPositive) {
    CONTEXT context;
    context.xconn=0;
    CORE_CONNECTION pcc;
    pcc.conn_type = XCONNTYPE_PLAYBACK;
    XCONNTYPE xconn_type = XCONNTYPE_LIVE_VIEWING;
    DIGITAL_AUDIO_PORT_INFO audio_hdmi_info;
    DIGITAL_AUDIO_PORT_INFO audio_spdif_info;

    audio_hdmi_info.source_result.audio_result = UNDECODED_AC3;
    audio_spdif_info.source_result.audio_result = TRANSCODED_AC3;

    XC_DECODER_CONSUMER dec_cons;
    int mod_num=0;

    dec_cons.modules = (MODULE **)malloc(sizeof(MODULE *) * CT_END);
    for (mod_num = 0; mod_num < CT_END; mod_num++) {
       dec_cons.modules[mod_num] = (MODULE *)malloc(sizeof(MODULE *) * CT_END);
    }

    pcc.state = XC_RUNNING;

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), IsAllMediaDevicesClosed())
        .Times(1)
        .WillOnce(Return(FALSE));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), XCGetAudioDecoderXconnection())
        .Times(1)
        .WillOnce(Return(1));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         CONTEXT_GetContextByXconnection(testing::_, testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<1>(&context), Return(OK)));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         XCGetCoreConnection(testing::_, testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<1>(&pcc), Return(OK)));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         GetAudioPortInfo(testing::_, testing::_))
        .Times(2)
        .WillOnce(DoAll(SetArgPointee<1>(audio_hdmi_info)))
        .WillOnce(DoAll(SetArgPointee<1>(audio_spdif_info)));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         HDIReleaseAudioResources(testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_EQ(ActionAudioResourceRelease(), OK);

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), IsAllMediaDevicesClosed())
        .Times(1)
        .WillOnce(Return(FALSE));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), XCGetAudioDecoderXconnection())
        .Times(1)
        .WillOnce(Return(1));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         CONTEXT_GetContextByXconnection(testing::_, testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<1>(&context), Return(OK)));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         GetAudioPortInfo(testing::_, testing::_))
        .Times(2)
        .WillOnce(DoAll(SetArgPointee<1>(audio_hdmi_info)))
        .WillOnce(DoAll(SetArgPointee<1>(audio_spdif_info)));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         HDIReaquireAudioResources(testing::_, testing::_))
        .Times(1)
        .WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         XCGetXconnType(testing::_, testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<1>(xconn_type), Return(OK)));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         XCGetCoreConnection(testing::_,testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<1>(&pcc), Return(OK)));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         GetCurrentServiceId(testing::_,testing::_))
        .Times(1);
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), XCGetDecoderConsumer(testing::_))
        .Times(1)
        .WillOnce(Return(&dec_cons));

    EXPECT_EQ(ActionAudioResourceReacquire(), OK);

    /* Free the allocated memory */
    for (mod_num = 0; mod_num < CT_END; mod_num++) {
       free(dec_cons.modules[mod_num]);
    }
    free(dec_cons.modules);
}

/**
 * @Test Case Number: 35
 * @brief : Combined test for ActionAudioResourceRelease and ActionAudioResourceReacquire functions.
 *          Test when audio resources are released but reacquire fails.
 * @param[in]    :  None
 * @return       :  NOT_OK
 */
TEST_F(Core_4_0_Servmon_CompctrlTest, ActionAudioResourceReleaseAndReacquire_ReacquireFailedTestNegative) {
    CONTEXT context;
    context.xconn=0;
    CORE_CONNECTION pcc;
    pcc.conn_type = XCONNTYPE_PLAYBACK;

    DIGITAL_AUDIO_PORT_INFO audio_hdmi_info;
    DIGITAL_AUDIO_PORT_INFO audio_spdif_info;

    audio_hdmi_info.source_result.audio_result = UNDECODED_AC3;
    audio_spdif_info.source_result.audio_result = TRANSCODED_AC3;

    XC_DECODER_CONSUMER dec_cons;
    int mod_num=0;

    dec_cons.modules = (MODULE **)malloc(sizeof(MODULE *) * CT_END);
    for (mod_num = 0; mod_num < CT_END; mod_num++) {
       dec_cons.modules[mod_num] = (MODULE *)malloc(sizeof(MODULE *) * CT_END);
    }

    pcc.state = XC_RUNNING;

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), IsAllMediaDevicesClosed())
        .Times(1)
        .WillOnce(Return(FALSE));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), XCGetAudioDecoderXconnection())
        .Times(1)
        .WillOnce(Return(1));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         CONTEXT_GetContextByXconnection(testing::_, testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<1>(&context), Return(OK)));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         XCGetCoreConnection(testing::_, testing::_))
        .Times(1)
         .WillOnce(DoAll(SetArgPointee<1>(&pcc), Return(OK)));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         HDIReleaseAudioResources(testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         GetAudioPortInfo(testing::_, testing::_))
        .Times(2)
        .WillOnce(DoAll(SetArgPointee<1>(audio_hdmi_info)))
        .WillOnce(DoAll(SetArgPointee<1>(audio_spdif_info)));

    EXPECT_EQ(ActionAudioResourceRelease(), OK);

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), GetAudioPortInfo(testing::_, testing::_))
        .Times(2)
        .WillOnce(DoAll(SetArgPointee<1>(audio_hdmi_info)))
        .WillOnce(DoAll(SetArgPointee<1>(audio_spdif_info)));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), IsAllMediaDevicesClosed())
        .Times(1)
        .WillOnce(Return(FALSE));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), XCGetAudioDecoderXconnection())
        .Times(1)
        .WillOnce(Return(1));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         CONTEXT_GetContextByXconnection(testing::_, testing::_))
        .Times(1)
         .WillOnce(DoAll(SetArgPointee<1>(&context), Return(OK)));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         HDIReaquireAudioResources(testing::_, testing::_))
        .Times(1)
        .WillOnce(Return(NOT_OK));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         XCGetCoreConnection(testing::_,testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<1>(&pcc), Return(OK)));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         GetCurrentServiceId(testing::_,testing::_))
        .Times(1);
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         XCGetDecoderConsumer(testing::_))
        .Times(1)
        .WillOnce(Return(&dec_cons));

    EXPECT_EQ(ActionAudioResourceReacquire(), NOT_OK);

    /* Free the allocated memory */
    for (mod_num = 0; mod_num < CT_END; mod_num++) {
       free(dec_cons.modules[mod_num]);
    }
    free(dec_cons.modules);
}

/**
 * @Test Case Number: 36
 * @brief : Combined test for ActionAudioResourceRelease and ActionAudioResourceReacquire functions.
 *          Test when audio resources are released and reacquired with audio output change.
 * @param[in]    :  None
 * @return       :  OK
 */
TEST_F(Core_4_0_Servmon_CompctrlTest, ActionAudioResourceReleaseAndReacquire_AudioOutputChangeTestPositive) {
    CONTEXT context;
    context.xconn=0;
    CORE_CONNECTION pcc;
    pcc.conn_type = XCONNTYPE_PLAYBACK;
    DIGITAL_AUDIO_PORT_INFO audio_hdmi_info;
    DIGITAL_AUDIO_PORT_INFO audio_spdif_info;
    audio_hdmi_info.source_result.audio_result = UNDECODED_AC3;
    audio_spdif_info.source_result.audio_result = DECODED_PCM;

    XC_DECODER_CONSUMER dec_cons;
    int mod_num=0;

    dec_cons.modules = (MODULE **)malloc(sizeof(MODULE *) * CT_END);
    for (mod_num = 0; mod_num < CT_END; mod_num++) {
       dec_cons.modules[mod_num] = (MODULE *)malloc(sizeof(MODULE *) * CT_END);
    }

    pcc.state = XC_RUNNING;

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), IsAllMediaDevicesClosed())
        .Times(1)
        .WillOnce(Return(FALSE));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), XCGetAudioDecoderXconnection())
        .Times(1)
        .WillOnce(Return(1));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         CONTEXT_GetContextByXconnection(testing::_, testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<1>(&context), Return(OK)));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         XCGetCoreConnection(testing::_, testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<1>(&pcc), Return(OK)));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         HDIReleaseAudioResources(testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         GetAudioPortInfo(testing::_, testing::_))
        .Times(2)
        .WillOnce(DoAll(SetArgPointee<1>(audio_hdmi_info)))
        .WillOnce(DoAll(SetArgPointee<1>(audio_spdif_info)));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         HDISetDigitalAudioSourceXt(testing::_, testing::Eq(HDMI_OUTPUT), testing::_))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_EQ(ActionAudioResourceRelease(), OK);

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), IsAllMediaDevicesClosed())
        .Times(1)
        .WillOnce(Return(FALSE));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), XCGetAudioDecoderXconnection())
        .Times(1)
        .WillOnce(Return(1));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         CONTEXT_GetContextByXconnection(testing::_, testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<1>(&context), Return(OK)));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         HDIReaquireAudioResources(testing::_, testing::_))
        .Times(1)
        .WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         GetAudioPortInfo(testing::_, testing::_))
        .Times(2)
        .WillOnce(DoAll(SetArgPointee<1>(audio_hdmi_info)))
        .WillOnce(DoAll(SetArgPointee<1>(audio_spdif_info)));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         HDISetDigitalAudioSourceXt(testing::_, testing::Eq(HDMI_OUTPUT), testing::_))
        .Times(1)
        .WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         XCGetCoreConnection(testing::_,testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<1>(&pcc), Return(OK)));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         GetCurrentServiceId(testing::_,testing::_))
        .Times(1);
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), XCGetDecoderConsumer(testing::_))
        .Times(1)
        .WillOnce(Return(&dec_cons));

    EXPECT_EQ(ActionAudioResourceReacquire(), OK);

    /* Free the allocated memory */
    for (mod_num = 0; mod_num < CT_END; mod_num++) {
       free(dec_cons.modules[mod_num]);
    }
    free(dec_cons.modules);
}

/**
 * @Test Case Number: 37
 * @brief : Combined test for ActionAudioResourceRelease and ActionAudioResourceReacquire functions.
 *          Test when audio resource release fails to retrieve the context.
 *          Scenario: ActionAudioResourceRelease fails to retrieve the context.
 *          Verify that ActionAudioResourceRelease returns NOT_OK, and ActionAudioResourceReacquire is not called.
 * @param[in]    :  None
 * @return       :  NOT_OK
 */
TEST_F(Core_4_0_Servmon_CompctrlTest, ActionAudioResourceRelease_ContextRetrievalTestNegative) {

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), IsAllMediaDevicesClosed())
        .Times(1)
        .WillOnce(Return(FALSE));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), XCGetAudioDecoderXconnection())
        .Times(1)
        .WillOnce(Return(1));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         CONTEXT_GetContextByXconnection(testing::_, testing::_))
        .Times(1)
        .WillOnce(Return(NOT_OK));

    EXPECT_EQ(ActionAudioResourceRelease(), NOT_OK);

    /* Verify that ActionAudioResourceReacquire is not called */
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         HDIReaquireAudioResources(testing::_, testing::_))
        .Times(0);
}

/**
 * @Test Case Number: 38
 * @brief : Combined test for ActionAudioResourceRelease and ActionAudioResourceReacquire functions.
 *          Test when audio resource release fails.
 *          ActionAudioResourceRelease fails (HDIReleaseAudioResources returns NOT_OK).
 *          Verify that ActionAudioResourceRelease returns NOT_OK, and ActionAudioResourceReacquire is not called.
 * @param[in]    :  None
 * @return       :  NOT_OK
 */
TEST_F(Core_4_0_Servmon_CompctrlTest, ActionAudioResourceRelease_TestNegative) {
    CONTEXT context;
    CORE_CONNECTION pcc;
    pcc.conn_type = XCONNTYPE_PLAYBACK;

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), IsAllMediaDevicesClosed())
        .Times(1)
        .WillOnce(Return(FALSE));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), XCGetAudioDecoderXconnection())
        .Times(1)
        .WillOnce(Return(1));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         CONTEXT_GetContextByXconnection(testing::_, testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<1>(&context), Return(OK)));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         XCGetCoreConnection(testing::_, testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<1>(&pcc), Return(OK)));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         HDIReleaseAudioResources(testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(Return(NOT_OK));

    EXPECT_EQ(ActionAudioResourceRelease(), NOT_OK);

    /* Verify that ActionAudioResourceReacquire is not called */
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), IsAllMediaDevicesClosed())
        .Times(0);
}

/**
 * @Test Case Number: 39
 * @brief : Combined test for ActionAudioResourceRelease and ActionAudioResourceReacquire functions.
 *          Test when audio resource reacquire fails to retrieve the context.
 *          Scenario: ActionAudioResourceReacquire fails to retrieve the context.
 *          Verify that ActionAudioResourceRelease returns OK, but ActionAudioResourceReacquire returns NOT_OK.
 * @param[in]    :  None
 * @return       :  NOT_OK
 */
TEST_F(Core_4_0_Servmon_CompctrlTest, ActionAudioResourceReacquire_ContextRetrievalTestNegative) {

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), IsAllMediaDevicesClosed())
        .Times(1)
        .WillOnce(Return(FALSE));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), XCGetAudioDecoderXconnection())
        .Times(1)
        .WillOnce(Return(1));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         CONTEXT_GetContextByXconnection(testing::_, testing::_))
        .Times(1)
        .WillOnce(Return(NOT_OK));

    EXPECT_EQ(ActionAudioResourceReacquire(), NOT_OK);
}

/**
 * @Test Case Number: 40
 * @brief : Combined test for ActionAudioResourceRelease and ActionAudioResourceReacquire functions.
 *          Test when audio resource release fails to retrieve the core connection.
 *          Scenario: ActionAudioResourceRelease fails to retrieve the core connection.
 *          Verify that ActionAudioResourceRelease returns NOT_OK, and ActionAudioResourceReacquire is not called.
 * @param[in]    :  None
 * @return       :  NOT_OK
 */
TEST_F(Core_4_0_Servmon_CompctrlTest, ActionAudioResourceRelease_CoreConnectionTestNegative) {
    CONTEXT context;

    /* Calling ActionAudioResourceReacquire to set f_is_audio_resource_released value to 'FALSE' */
    EXPECT_EQ(ActionAudioResourceReacquire(), OK);

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), IsAllMediaDevicesClosed())
        .Times(1)
        .WillOnce(Return(FALSE));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), XCGetAudioDecoderXconnection())
        .Times(1)
        .WillOnce(Return(1));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         CONTEXT_GetContextByXconnection(testing::_, testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<1>(&context), Return(OK)));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         XCGetCoreConnection(testing::_, testing::_))
        .Times(1)
        .WillOnce(Return(NOT_OK));

    EXPECT_EQ(ActionAudioResourceRelease(), NOT_OK);

    /* Verify that ActionAudioResourceReacquire is not called */
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         HDIReaquireAudioResources(testing::_, testing::_))
        .Times(0);
}

/**
 * @Test Case Number: 41
 * @brief : Combined test for ActionAudioResourceRelease and ActionAudioResourceReacquire functions.
 *          Test when audio resource reacquire encounters an invalid audio decoder connection.
 *          ActionAudioResourceReacquire encounters an invalid audio decoder connection.
 *          ActionAudioResourceRelease returns OK, XCGetAudioDecoderXconnection is XCONNECTION_INVALID but ActionAudioResourceReacquire returns OK.
 * @param[in]    :  None
 * @return       :  NOT_OK
 */
TEST_F(Core_4_0_Servmon_CompctrlTest, ActionAudioResourceReacquire_AudioDecoderConnectionTestNegative) {
    CONTEXT context;
    CORE_CONNECTION pcc;
    pcc.conn_type = XCONNTYPE_PLAYBACK;

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), IsAllMediaDevicesClosed())
        .Times(1)
        .WillOnce(Return(FALSE));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), XCGetAudioDecoderXconnection())
        .Times(1)
        .WillOnce(Return(1));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         CONTEXT_GetContextByXconnection(testing::_, testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<1>(&context), Return(OK)));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         XCGetCoreConnection(testing::_, testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<1>(&pcc), Return(OK)));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         HDIReleaseAudioResources(testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_EQ(ActionAudioResourceRelease(), OK);

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), IsAllMediaDevicesClosed())
        .Times(1)
        .WillOnce(Return(FALSE));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), XCGetAudioDecoderXconnection())
        .Times(1)
        .WillOnce(Return(XCONNECTION_INVALID));

    EXPECT_EQ(ActionAudioResourceReacquire(), OK);
}

/**
 * @Test Case Number: 42
 * @brief : Combined test for ActionAudioResourceRelease and ActionAudioResourceReacquire functions.
 *          Test when audio resource reacquire fails to retrieve the core connection.
 *          ActionAudioResourceReacquire fails to retrieve the core connection.
 *          ActionAudioResourceRelease returns OK, XCGetCoreConnection is NOT_OK in ActionAudioResourceReacquire but returns OK.
 * @param[in]    :  None
 * @return       :  OK
 */
TEST_F(Core_4_0_Servmon_CompctrlTest, ActionAudioResourceReleaseAndReacquire_CoreConnectionFailTestNegative) {
    CONTEXT context;
    context.xconn = 0;
    CORE_CONNECTION pcc;
    pcc.conn_type = XCONNTYPE_PLAYBACK;
    DIGITAL_AUDIO_PORT_INFO audio_hdmi_info;
    DIGITAL_AUDIO_PORT_INFO audio_spdif_info;

    audio_hdmi_info.source_result.audio_result = UNDECODED_AC3;
    audio_spdif_info.source_result.audio_result = TRANSCODED_AC3;

    XC_DECODER_CONSUMER dec_cons;
    int mod_num = 0;

    dec_cons.modules = (MODULE **)malloc(sizeof(MODULE *) * CT_END);
    for (mod_num = 0; mod_num < CT_END; mod_num++) {
       dec_cons.modules[mod_num] = (MODULE *)malloc(sizeof(MODULE *) * CT_END);
       memset(dec_cons.modules[mod_num], 0, sizeof(MODULE));
       dec_cons.modules[mod_num]->method = (ModuleMethods*)malloc(sizeof(ModuleMethods));
       memset(dec_cons.modules[mod_num]->method, 0, sizeof(ModuleMethods));
       dec_cons.modules[mod_num]->method->update = (UpdateMethods*)malloc(sizeof(UpdateMethods));
       dec_cons.modules[mod_num]->method->update->Pids = MockUpdatePid;
    }

    pcc.state = XC_RUNNING;

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), IsAllMediaDevicesClosed())
        .Times(2)
        .WillRepeatedly(Return(FALSE));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), XCGetAudioDecoderXconnection())
        .Times(1)
        .WillOnce(Return(1));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         CONTEXT_GetContextByXconnection(testing::_, testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<1>(&context), Return(OK)));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         XCGetCoreConnection(testing::_, testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<1>(&pcc), Return(OK)));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         HDIReleaseAudioResources(testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_EQ(ActionAudioResourceRelease(), OK);

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), XCGetAudioDecoderXconnection())
        .Times(1)
        .WillOnce(Return(1));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         CONTEXT_GetContextByXconnection(testing::_, testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<1>(&context), Return(OK)));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         XCGetCoreConnection(testing::_, testing::_))
        .Times(1)
        .WillOnce(Return(NOT_OK));
    /*Flow wise getting status OK, however reacquisition really not happened. That is ensured with UpdatePid callback.*/
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         UpdatePid(testing::_, testing::_))
        .Times(0);

    EXPECT_EQ(ActionAudioResourceReacquire(), OK);

    /* Free the allocated memory */
    for (mod_num = 0; mod_num < CT_END; mod_num++) {
       free(dec_cons.modules[mod_num]->method->update);
       free(dec_cons.modules[mod_num]->method);
       free(dec_cons.modules[mod_num]);
    }
    free(dec_cons.modules);
}

/**
 * @Test Case Number: 43
 * @brief : Test for ActionAudioResourceRelease function.
 *          Test when all media devices are closed.
 *          Scenario: ActionAudioResourceRelease finds that all media devices are closed.
 *          Verify that ActionAudioResourceRelease returns OK.
 * @param[in]    :  None
 * @return       :  OK
 */
TEST_F(Core_4_0_Servmon_CompctrlTest, ActionAudioResourceRelease_AllMediaDevicesClosedTestPositive) {

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), IsAllMediaDevicesClosed())
        .Times(1)
        .WillOnce(Return(TRUE));
    /* Verify that HDIReleaseAudioResources is not called */
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         HDIReleaseAudioResources(testing::_, testing::_, testing::_))
        .Times(0);

    EXPECT_EQ(ActionAudioResourceRelease(), OK);
}

/**
 * @Test Case Number: 44
 * @brief : Test for ActionAudioResourceRelease and ActionAudioResourceReacquire functions.
 *          Test when all media devices are closed during reacquire.
 *          Scenario: ActionAudioResourceReacquire finds that all media devices are closed.
 *          Verify that ActionAudioResourceRelease returns OK, and ActionAudioResourceReacquire returns OK.
 * @param[in]    :  None
 * @return       :  OK
 */
TEST_F(Core_4_0_Servmon_CompctrlTest, ActionAudioResourceReacquire_AllMediaDevicesClosedTestPositive) {
    CONTEXT context;
    context.xconn = 0;
    CORE_CONNECTION pcc;
    pcc.conn_type = XCONNTYPE_PLAYBACK;

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), IsAllMediaDevicesClosed())
        .Times(1)
        .WillOnce(Return(FALSE));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         XCGetAudioDecoderXconnection())
        .Times(1)
        .WillOnce(Return(1));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         CONTEXT_GetContextByXconnection(testing::_, testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<1>(&context), Return(OK)));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         XCGetCoreConnection(testing::_, testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<1>(&pcc), Return(OK)));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         HDIReleaseAudioResources(testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_EQ(ActionAudioResourceRelease(), OK);

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), IsAllMediaDevicesClosed())
        .Times(1)
        .WillOnce(Return(TRUE));
    /* Verify that HDIReaquireAudioResources is not called */
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         HDIReaquireAudioResources(testing::_, testing::_))
        .Times(0);

    EXPECT_EQ(ActionAudioResourceReacquire(), OK);
}

/**
 * @Test Case Number: 45
 * @brief : Test for ActionAudioResourceReacquire function.
 *          Test when XCGetXconnType condition fails.
 *          Scenario: XCGetXconnType returns OK, and audio decoding is not enabled.
 * @param[in]    :  None
 * @return       :  OK
 */
TEST_F(Core_4_0_Servmon_CompctrlTest, ActionAudioResourceReacquire_XCGetXconnTypeFailureTestPositive) {
    CONTEXT context;

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), IsAllMediaDevicesClosed())
        .Times(1)
        .WillOnce(Return(FALSE));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         XCGetAudioDecoderXconnection())
        .Times(1)
        .WillOnce(Return(1));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         CONTEXT_GetContextByXconnection(testing::_, testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<1>(&context), Return(OK)));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         HDIReaquireAudioResources(testing::_, testing::_))
        .Times(1)
        .WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         XCGetXconnType(testing::_, testing::_))
        .Times(1)
        .WillOnce(Return(NOT_OK));
    /* Verify that EnableComponent is not called */
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         XCGetCoreConnection(testing::_,testing::_))
        .Times(0);

    EXPECT_EQ(ActionAudioResourceReacquire(), OK);
}

/**
 * @Test Case Number: 46
 * @brief : ActionAudioResourceReacquire function validation
 *          Test when XCGetXconnType returns OK and xconn_type is XCONNTYPE_NETWORK_FILE_PLAYBACK.
 * @param[in]    :  None
 * @return       :  OK
 */
TEST_F(Core_4_0_Servmon_CompctrlTest, ActionAudioResourceReacquire_XconnTypeNetworkFilePlaybackTestPositive) {
    CONTEXT context;
    XCONNTYPE xconn_type = XCONNTYPE_NETWORK_FILE_PLAYBACK;

    /* Calling ActionAudioResourceRelease to set f_is_audio_resource_released value to 'TRUE' */
    EXPECT_EQ(ActionAudioResourceRelease(), OK);

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), IsAllMediaDevicesClosed())
        .Times(1)
        .WillOnce(Return(FALSE));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         XCGetAudioDecoderXconnection())
        .Times(1)
        .WillOnce(Return(1));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         CONTEXT_GetContextByXconnection(testing::_, testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<1>(&context), Return(OK)));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         HDIReaquireAudioResources(testing::_, testing::_))
        .Times(1)
        .WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         XCGetXconnType(testing::_, testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<1>(xconn_type), Return(OK)));
    /* Verify that EnableComponent is not called */
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         XCGetCoreConnection(testing::_,testing::_))
        .Times(0);

    EXPECT_EQ(ActionAudioResourceReacquire(), OK);
}

/**
 * @Test Case Number: 47
 * @brief : Test for ActionAudioResourceRelease function.
 *          Test when XCGetAudioDecoderXconnection returns XCONNECTION_INVALID.
 *          Scenario: ActionAudioResourceRelease should handle the invalid connection gracefully,
 *          release audio resources, and return OK.
 * @param[in]    : None
 * @return       : OK
 */
TEST_F(Core_4_0_Servmon_CompctrlTest, ActionAudioResourceRelease_XCGetAudioDecoderXconnInvalidTestPositive) {

    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(), IsAllMediaDevicesClosed())
        .Times(1)
        .WillOnce(Return(FALSE));
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         XCGetAudioDecoderXconnection())
        .Times(1)
        .WillOnce(Return(XCONNECTION_INVALID));
    /* Verify that HDIReleaseAudioResources is called with XCONNECTION_INVALID */
    EXPECT_CALL(GetInstance<Core_4_0_Servmon_CompctrlMock>(),
         HDIReleaseAudioResources(XCONNECTION_INVALID, testing::_, testing::_))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_EQ(ActionAudioResourceRelease(), OK);
}
