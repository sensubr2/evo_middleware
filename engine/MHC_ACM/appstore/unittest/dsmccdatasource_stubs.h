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
*  Task/Module Name    :  dsmcc datasource unit test
*  File Name           :  dsmccdatasource_stubs.h
*  Author              :  Anil Chatty
*  Originated          :
*
*  Description         :  definitions internal to dsmcc datasource unit test.
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:          $$Author:              $$Date:                         $
*
******************************************************************************/
typedef enum {
	TestID_None,
	TestID_Create,
	TestID_Open,
	TestID_Destroy,
	TestID_Size,
	TestID_Read,
	TestID_DelayAcquisitionStatus,
	TestID_HandleDSMCCTimeout,
	TestID_shutdown,
	TestID_HandleSALReply
} TestID;

typedef struct {
	TestID testID;
	BOOLEAN failMalloc;
	BOOLEAN srgStatus;
	BOOLEAN isPaitStored;
	BOOLEAN failGetElementAtIndex;
	ListError filterElementsStatus;
}StubsCount;

typedef ULONG       OBJ_TAG;

/*re-defining structure*/
typedef struct _dataSourceNode{
	DSMCCDataSource* source;
	ULONG numRecordsToReturn;
	struct _dataSourceNode* next;
}DataSourceNode;

typedef DataSourceNode DataSourceList;

void resetAllCounts(StubsCount* stubsCount);
DataSourceList** Test_getDataSourceOpenQueue(void);
DSMCCDataSource** Test_getOpenDataSource(void);

