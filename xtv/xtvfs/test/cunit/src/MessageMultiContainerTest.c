/*****************************************************************************\
 /*****************************************************************************\
   Copyright (C) 2003  : NDS Ltd.
 
   P R O P R I E T A R Y		C O N F I D E N T I A L
 
   The copyright of this document is vested in NDS Ltd. without whose prior
   written permission its contents must not be published,adapted
   or reproduced in any form or disclosed or issued to any third party.
 
   ===========================================================================
   \Implementation details: Coding standards C file template
 
   ===========================================================================
   VSS file:	$Workfile: DevelopmentTest.c $	  $Revision: 1 $
   VSS last change:    $Author: Anonymous $    $Date: 1/01/01 17:42 $	 
 
 \*****************************************************************************/

 
 /*****************************************************************************\
   \Include files
 \*****************************************************************************/
 /* system include files */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef CUNIT_INSTALLED
#include <CUnit/CUnit.h> 
#include <CUnit/Automated.h>
#else
#include "CUnit.h"
#include "Automated.h"
#endif
 
 /* procounterClusterPairsect include files */
#include "xtvtypes.h"
#include "xtvfsapi.h"
#include "xtvhd.h"
#include "TestXtvfs.h"
#include "XtvfsMessageMultiContainer.h"
#include "xporting.h"
#include "xtvfstask.h"

 
 XDEBUG_DEFINE_FILE("MessageMultiContainerTest.c", XFS)
 /*****************************************************************************\
   \Definitions
 \*****************************************************************************/

 /*****************************************************************************\
   \Variables
 \*****************************************************************************/
 static int 	s_bContinueTestRunning;
 static int 	s_message_sended=0;
 static void*   s_main_sem;
 static void*   s_del_task_sem;
 static int		s_can_start_the_test = 0;
 
 /*****************************************************************************\
   \Functions bodies
 \*****************************************************************************/
 static void containerInitTest()
 {
	 XTVFSSTATUS x_stat;
	 x_stat= XtvfsMessageMultiContainerInit (0);
	 CU_ASSERT(!x_stat);
 }

 	 /*check if get message failed when the stack is empty*/
 static void getFromEmptyStackTest()
 {
	int id;
	char message[XTVFS_TASK_MESSAGE_DATA_SIZE];
	XTVFSSTATUS x_stat;

	for(id = 0; id < MAX_NUM_DISKS; id++){
		 x_stat = XtvfsMessageGet(id, &message, sizeof(XTVFS_TASK_MESSAGE_DATA_SIZE));
		 CU_ASSERT(x_stat==XTVFS_W_NO_OP);
	}
 }
 
 /*check if send message failed when the stack is full:
 first, full the stack, and then then try send message*/
 static void sendToFullStackTest()
 {
	 char message[XTVFS_TASK_MESSAGE_DATA_SIZE];
	 XTVFS_TASK_MESSAGE msg; 
	 int i,id;
	 XTVFSSTATUS x_stat;

	 for(i=0;i<XTVFS_CONTAINER_SIZE;i++){
	 	for(id = 0; id < MAX_NUM_DISKS; id++){
			 x_stat= XtvfsMessageSend (id, &msg, sizeof(XTVFS_TASK_MESSAGE_DATA_SIZE));
			 CU_ASSERT(!x_stat);
		 }
	 }
	 for(id = 0; id < MAX_NUM_DISKS; id++){
		 x_stat= XtvfsMessageSend (id, &msg, sizeof(XTVFS_TASK_MESSAGE_DATA_SIZE));
		 CU_ASSERT(x_stat);
	 }
	 
	 /*empting the stack*/
	 for(i=0;i<XTVFS_CONTAINER_SIZE;i++){
		 x_stat = XtvfsMessageWait(MAX_NUM_DISKS);
		 CU_ASSERT(!x_stat);
		 for(id = 0; id < MAX_NUM_DISKS; id++){
			 x_stat = XtvfsMessageGet(id, &message, sizeof(XTVFS_TASK_MESSAGE_DATA_SIZE)); 
			 CU_ASSERT(!x_stat);
		 }
 
	 }
 }


 	 /*check if we succeed get message from external disk when the internal disk is empty*/
 static void getFromExternalTest()
 {
	 int id;
	 char message[XTVFS_TASK_MESSAGE_DATA_SIZE];
	 XTVFS_TASK_MESSAGE msg; 
	 int i;
	 XTVFSSTATUS x_stat;

	 for(i=0;i<3;i++){
		 x_stat= XtvfsMessageSend (1, &msg, sizeof(XTVFS_TASK_MESSAGE_DATA_SIZE));
		 CU_ASSERT(!x_stat);
	 }
	 for(i=0;i<3;i++){
		 for(id = 0; id < MAX_NUM_DISKS; id++){
			 x_stat = XtvfsMessageGet(id, &message, sizeof(XTVFS_TASK_MESSAGE_DATA_SIZE)); 
			 CU_ASSERT((id==1) == (XTVFS_SUCCEED ==  x_stat));
		 }
		 x_stat = XtvfsMessageWait(1);
		 CU_ASSERT(!x_stat);
	 }
 
 
 }

 	 /* Check that correct messages are gotten when different number in containers. */
 static void getFromInternalTest()
 {
 	 unsigned char data[XTVFS_TASK_MESSAGE_DATA_SIZE];
	 unsigned int size=2;
	 int id;
	 XTVFS_TASK_MESSAGE msg,message; 
	 int i,count=0;
	 XTVFSSTATUS x_stat;

	 data[0]='1';
	 memcpy((void *)(msg.data), data, size);
	 for(i=0;i<3;i++){
		 x_stat= XtvfsMessageSend (1, &msg, sizeof(XTVFS_TASK_MESSAGE));
		 CU_ASSERT(!x_stat);
	 }
	 data[0]='0';
	 memcpy((void *)(msg.data), data, size);
	 x_stat= XtvfsMessageSend (0, &msg, sizeof(XTVFS_TASK_MESSAGE));
	 CU_ASSERT(!x_stat);
	 data[0]='1';
	 memcpy((void *)(msg.data), data, size);
	 for(i=0;i<3;i++){
		 x_stat= XtvfsMessageSend (1, &msg, sizeof(XTVFS_TASK_MESSAGE));
		 CU_ASSERT(!x_stat);
	 }
	 for(i=0;i<6;i++){
		 for(id = 0; id < MAX_NUM_DISKS; id++){
			 x_stat = XtvfsMessageGet(id, &message, sizeof(XTVFS_TASK_MESSAGE)); 
			 if(XTVFS_SUCCEED ==  x_stat){
			 	CU_ASSERT((id == 0) == (message.data[0]=='0'));
				CU_ASSERT((id == 1) == (message.data[0]=='1'));
				count++;
			 }
			 /* only the first message (i = 0) should be from internal disc (id == 0) */
			 if(i==0){
				CU_ASSERT(XTVFS_SUCCEED ==	x_stat);	
			 }
			 else {
				CU_ASSERT((id==1) == (XTVFS_SUCCEED ==	x_stat));
			 }
		 }
	 }
	 x_stat = XtvfsMessageWait(count);
	 CU_ASSERT(!x_stat);
 
 }
 

 /*send messages to the stack */
 static void sendMessageTest()
 {
	 unsigned char data[XTVFS_TASK_MESSAGE_DATA_SIZE]="";
	 XTVFSSTATUS x_stat;
	 XTVFS_TASK_MESSAGE msg; 
	 int i=0;
	 unsigned int size=2;
	 for (i=0; !s_bContinueTestRunning;i++){
	 	 /* Prepare a message to be sent to the task, and send it */
		 data[0]='0';
		 memcpy((void *)(msg.data), data, size);
		 sleep(2);
		 s_message_sended=1;
		 /*send messages to internal disk */
		 x_stat= XtvfsMessageSend (0, &msg, sizeof(XTVFS_TASK_MESSAGE));
		 /*if send less than XTVFS_CONTAINER_SIZE the send will succeed */
		 if (i<XTVFS_CONTAINER_SIZE){
			 CU_ASSERT(!x_stat);
		 }
		 /* Prepare a message to be sent to the task, and send it */
		 data[0]='1';
		 memcpy((void *)(msg.data), data, size);
		 /*send messages to external disk */
		 s_message_sended=1;
		 x_stat= XtvfsMessageSend (1, &msg, sizeof(XTVFS_TASK_MESSAGE));
		 /*if send less than XTVFS_CONTAINER_SIZE the send will succeed */
		 if (i<XTVFS_CONTAINER_SIZE){
			 CU_ASSERT(!x_stat);
		 }
	 }

	 /* Inform the test that his thread finished */
  	 X_NDS_OS_ReleaseSemaphore(s_main_sem);
	
 }


 /*check if the get succeed while have messages in the stack.*/
 static void WaitMessageTest()
 {
 	XDEBUG_DEFINE_FUNC(WaitMessageTest)
	 char			 buf[16];
	 int			 res;
	 unsigned long	 thandle1;
	 XTVFS_TASK_MESSAGE message;
	 int id,i;
	 XTVFSSTATUS x_stat;
	 int count=1;
	
	 /*create process for get messages*/
	 res = X_NDS_OS_CreateProcess(buf, sendMessageTest , 4, XTVFS_CONTAINER_SIZE*sizeof(XTVFS_TASK_MESSAGE), XTVFS_CONTAINER_SIZE, sizeof(XTVFS_TASK_MESSAGE), &thandle1);
	 CU_ASSERT(!res);
	 XDEBUG_API_1(0u,"res= %d",res);

	 for(i=0;i<5;i++){	 
		 x_stat = XtvfsMessageWait(count);
		 CU_ASSERT(!x_stat);
		 CU_ASSERT(s_message_sended==1);
		 s_message_sended=0;
		 count=0;
		 for(id = 0; id < MAX_NUM_DISKS; id++){
			 x_stat = XtvfsMessageGet(id, &message, sizeof(XTVFS_TASK_MESSAGE)); 
			 if(XTVFS_SUCCEED ==  x_stat){
				 count++;
				 CU_ASSERT((id == 0) == (message.data[0]=='0'));
			 	 CU_ASSERT((id == 1) == (message.data[0]=='1'));
			 }
		 }
	 }
 
	 /*variable that help to synchronize. only when it is changed, the other processes stop*/
	 s_bContinueTestRunning = 1;

	 /*wait sendMessageTest finish*/
 	 res = X_NDS_OS_RequestSemaphore(s_main_sem);
	 CU_ASSERT(!res);

	 /* Ensure the container is empty. This can happen if sendMessageTest sent messages before 
	 	we set s_bContinueTestRunning = 1 */
	 count=1;
	 while (count != 0){
		 count=0;
		 for(id = 0; id < MAX_NUM_DISKS; id++){
			 x_stat = XtvfsMessageGet(id, &message, sizeof(XTVFS_TASK_MESSAGE)); 
			 if(XTVFS_SUCCEED ==  x_stat){
				 count++;
			 }
	 	}
	 }

	 
 }
 
 static void DeletionTaskCallback(void)
 {
 	int res;

	printf ("DeletionTaskCallback(): s_can_start_the_test=%d\n",s_can_start_the_test); 
	s_can_start_the_test = 1;
	res = X_NDS_OS_RequestSemaphore(s_del_task_sem);
	CU_ASSERT(!res);
 }

 /*
	While the test is running, we want to lock the deletion task to avoid
	it from getting the test messages from the container
 */
 static void LockDeletionTask(void)
 {
	XTVFSSTATUS stat ;  
	XTVFS_TASK_MESSAGE msg; 

	CU_ASSERT(X_NDS_OS_CreateSemaphore(&s_del_task_sem, 0)==NDS_OS_STATUS_OK);

	/* First wait for deletion task to end  */
	while (XTVFS_TASK_AccelerateDeletionTask() != XTVFS_SUCCEED);
	
	/* Now send a message to enable deletion task to get locked in the callback */
	msg.callBackFunc =  DeletionTaskCallback;
	stat = XtvfsMessageSend (0, &msg, sizeof(XTVFS_TASK_MESSAGE_DATA_SIZE));
	CU_ASSERT( XTVFS_SUCCEED == stat ) ;
	  
	/* Wait for deletion task to get the message we sent */
	while (!s_can_start_the_test){
		printf("s_can_start_the_test=%d. waiting...\n",s_can_start_the_test);
		X_NDS_OS_Time_Delay(10*X_NDS_OS_Time_Tick_Per_Sec()/1000);
	}

 }

static void UnlockDeletionTask(void)
{
	/* Let deletion task to return from the callback and keep running.*/
	X_NDS_OS_ReleaseSemaphore(s_del_task_sem);
}

 /*===========================================================================*/
 /**
 @brief  Testing of 2 queues for the deleteion task.
 @return  Always 1
 @ingroup General_Tests
*/
  int MessageMultiContainerTest(void)
 /*	The testing procedure :
	1. containerInitTest - check the function XtvfsPriorityMessageContainerInit
	2. getFromEmptyStackTest - check if get message failed when the stack is empty
	3. getFromExternalTest - check if we succeed get message from external disk when the internal disk is empty
	4. sendToFullStackTest - check if send message failed when the stack is full
	5. task_main_function - create process for get messages and send messages to the stack until getting 15 messages.
 \*---------------------------------------------------------------------------*/
 {
 
	 XDEBUG_DEFINE_FUNC(MessageMultiContainerTest)
	 int res;
	 s_bContinueTestRunning=0;

	 LockDeletionTask();

	 CU_ASSERT(X_NDS_OS_CreateSemaphore(&s_main_sem, 0)==NDS_OS_STATUS_OK);

	 containerInitTest();
	 getFromEmptyStackTest();
	 getFromExternalTest();
	 getFromInternalTest();
	 sendToFullStackTest();
	 WaitMessageTest();
		 
	 UnlockDeletionTask();
	 return 1 ;  
 }


