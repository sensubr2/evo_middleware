#ifndef XCATALOG_MOCK_HPP
#define XCATALOG_MOCK_HPP

typedef struct PROGRAM_DETAILS_ {

	unsigned long prog_id;
	unsigned short prog_handle; 
}PROGRAM_DETAILS;

#if 0
unsigned short XCATALOG_Lock(void *cat_handle);
unsigned short XCATALOG_FindById(void *cat_handle, unsigned short *prog_handle, unsigned long prog_id);
unsigned short XCATALOG_GetPropNumber(void *cat_handle,
									  unsigned short prog_handle,
									  int property,
									  unsigned long *prop_value);
unsigned short XCATALOG_GetPropBool(void *cat_handle,
									unsigned short prog_handle,
									int property,
									XBOOL *prop_value);
unsigned short XCATALOG_Unlock(void *cat_handle);
unsigned short XCATALOG_SetPropNumber(void *cat_handle,
									  unsigned short prog_handle,
									  int property,
									  unsigned long prop_value);
unsigned short XCATALOG_SetPropBool(void *cat_handle,
									unsigned short prog_handle,
									int property,
									XBOOL prop_value);


unsigned short XCATALOG_FindAllTranscodeBookings(void *cat_handle,
												 unsigned short *prog_handle,
												 int *num_of_items,
												 unsigned short *pProg_handle);

#endif

void SetBMockExpectations_XCatalog_TestCase1();
void SetBMockExpectations_XCatalog_TestCase2();
void SetBMockExpectations_XCatalog_TestCase3();
void SetBMockExpectations_XCatalog_TestCase4();
void SetBMockExpectations_XCatalog_TestCase5();
void SetBMockExpectations_XCatalog_TestCase6();
void SetBMockExpectations_XCatalog_TestCase7();
void SetBMockExpectations_XCatalog_TestCase_CAViewedIgnore();
void SetBMockExpectations_XCatalog_TestCase_PartialRecorded();
void SetBMockExpectations_XCatalog_TestCase8();
void SetBMockExpectations_XCatalog_TestCase9();
void SetBMockExpectations_XCatalog_TestCase10();
void SetBMockExpectations_XCatalog_TestCase11();
void SetBMockExpectations_XCatalog_TestCase12();
void SetBMockExpectations_XCatalog_TestCase13();
void SetBMockExpectations_XCatalog_TestCase_CAViewedIgnore_PDLASset();
void SetBMockExpectations_XCatalog_TestCase14();
void SetBMockExpectations_TestCase_DestroyActiveSession();
void SetBMockExpectations_TestCase_DestroyQueuedSession();
void SetBMockExpectations_TestCase_DestroyQueuedSession_RemoveHistory();
void SetBMockExpectations_TestCase_HandleSessionStoppedNotification_UP();
void SetBMockExpectations_TestCase_HandleSessionStoppedEvent_UP();
void SetBMockExpectations_XCatalog_TestCase_DiskUnavailableError();
void SetBMockExpectations_XCatalog_TestCase_DiskUnavailableNotification();
void SetBMockExpectations_XCatalog_TestCase_Reboot();
void SetBMockExpectations_XCatalog_TestCase_ConfirmDeleteCB_Test1();
void SetBMockExpectations_XCatalog_ConfirmDeleteCB_Test2a();
void SetBMockExpectations_XCatalog_TestCase2b();
void SetBMockExpectations_XCatalog_TestCase_QueueSession();
void SetBMockExpectations_XCatalog_ConfirmDeleteCB_Test3a();
void SetBMockExpectations_XCatalog_TestCase3b();
void SetBMockExpectations_XCatalogPropertyUpdate_RecordComplete();
void SetBMockExpectations_XCatalogPropertyUpdate_RecordOutOfRB();
void SetBMockExpectations_XCatalogPropertyUpdate_RecordIPPVCAViewed();
void SetBMockExpectations_XCatalogPropertyUpdate_RecordOPPVCAViewed();
void SetBMockExpectations_XCatalogPropertyUpdate_PDLIPPVCAViewed();
void SetBMockExpectations_XCatalogPropertyUpdate_PDLOPPVCAViewed();
void SetBMockExpectations_XCatalogPropertyUpdate_DownloadComplete();
void SetBMockExpectations_XCatalogPropertyUpdate_RecordFailed();
void PrepareCreateSessionParams(SESSION_INIT_INFO *session_init_info);
void PrepareCreateSessionParams_2(SESSION_INIT_INFO *session_init_info);
void PrepareCreateSessionParamsEx(unsigned long src_prog_id,
								  unsigned long dest_prog_id,
								  SESSION_INIT_INFO *session_init_info);
void CreateXCatalogMocks(void);
void SetBMockExpectations_XCatalogPropertyUpdate_RecordComplete_SourceInRB();
void SetBMockExpectations_XCatalogPropertyUpdate_RecordOutOfRB_IPPVNotCAViewed();
void SetBMockExpectations_XCatalogPropertyUpdate_RecordOutOfRB_OPPVNotCAViewed();
void SetBMockExpectations_XCatalogPropertyUpdate_DownloadComplete_IPPVCANotViewed();
void SetBMockExpectations_XCatalogPropertyUpdate_DownloadComplete_OPPVCANotViewed();
void SetBMockExpectations_XCatalogPropertyUpdate_ProgramDeleted();
void SetBMockExpectations_XCatalog_TestCase_SetupQueuedSession(PROGRAM_DETAILS src_prog_details,
															   PROGRAM_DETAILS transform_prog_details,
															   ULONG list_posn,
															   int numOfSessions,
															   unsigned short *prog_handles);
void SetBMockExpectations_XCatalog_TestCase_SetupScheduledSession(PROGRAM_DETAILS src_prog_details,
															   PROGRAM_DETAILS transform_prog_details,
															   ULONG list_posn,
															   int numOfSessions,
															   unsigned short *prog_handles);
void SetBMockExpectations_XCatalog_TestCase_SetupActiveSession(PROGRAM_DETAILS src_prog_details,
														PROGRAM_DETAILS transform_prog_details,
														ULONG list_posn,
														int numOfSessions,
														unsigned short *prog_handles);

/* Transfer */

void PrepareTransferCreateSessionParams(SESSION_INIT_INFO *session_init_info);

void SetBMockExpectations_XCatalog_CardNotReady();

/* Reorder transcode sessions */
void SetBMockExpectations_XCatalog_TestCaseReorderSessions_1();
void SetBMockExpectations_XCatalog_TestCaseReorderSessions_2();
void SetBMockExpectations_XCatalog_TestCaseReorderSessions_3();
void SetBMockExpectations_XCatalog_TestCaseReorderSessions_4();
void SetBMockExpectations_XCatalog_TestCase_ReorderSession_5();
void SetBMockExpectations_XCatalog_TestCase_ReorderSession_6();
void SetBMockExpectations_XCatalog_TestCase_ReorderSession_7();
void SetBMockExpectations_TestCase_ActiveOnTop();
void SetBMockExpectations_XCatalog_TestCase_Transfer();
void SetBMockExpectations_XCatalog_BringActiveOnTop(int numOfSessions,
													unsigned short *prog_handles);
void SetBMockExpectations_TestCase_ReorderSession_ToNegativePosition();
void SetBMockExpectations_TestCase_ReorderSession_PositionOutOfList();
void SetBMockExpectations_XCatalog_TestCase_ReorderSession_ScheduleToQueued();

void SetBMockExpectations_TestCase_HandleSessionStoppedEvent_OnSmartCardRemoval();
#endif