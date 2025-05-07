/*****************************************************************************
*  Copyright (c) 1996  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    : Download
*  File Name           : dldstate.h
*  Author              : Martin Finn
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   COXD  $$Date:   Oct 07 1996 10:25:40  $
*
******************************************************************************/

#ifndef _DLDSTATE_H
#define _DLDSTATE_H

/* state */
typedef struct Dld_State {
  STATUS Condition;
  STATUS (*Transition)(void);
  struct Dld_State *NextState;
} DLD_STATE;

/* Pre-existing states */
extern const DLD_STATE Exiting_State_Machine[1];
extern const DLD_STATE No_New_State[1];

/* 
e.g of a state machine function

extern STATUS Transition1(void);
*/

/* 
 e.g of a state

 extern const DLD_STATE Initial_State[];
 extern const DLD_STATE State_1[];
 extern const DLD_STATE State_2[];

 const DLD_STATE Initial_State[] =
 {
   {EVENT_1,             Transition1,            (DLD_STATE *)State_1},
   {EVENT_2,             Transition2,            (DLD_STATE *)State_2},
   {NULL_EVENT,          NULL,                   (DLD_STATE *)No_New_State}
 };

 plus definitions of State_1 and State_2 
*/

/* 
 e.g of initialising a state machine
 
 DLD_STATE *InitState(STATUS *ptr_initial_condition)
 {
   *ptr_initial_condition = FIRST_CONDITION;
   return((DLD_STATE *)&Initial_State[0]);
*/

/* 
 e.g of using a state machine 

 STATUS StateMachine(void)
 {
   STATUS status;
   STATUS initial_condition;
   DLD_STATE *initial_state;
 
   initial_state = InitState(&initial_condition);
   status = TraverseState(initial_state, initial_condition);
   return (status);
 }
*/

/* support for CANTATA unit testing */
#ifdef CANTATA
extern const DLD_STATE Test_State_1[];
extern const DLD_STATE Test_State_2[];

extern STATUS TestFunc1(void);
extern STATUS TestFunc2(void);
extern STATUS TestFunc3(void);
extern STATUS TestFunc4(void);

const DLD_STATE Test_State_1[] =
{
  {CDS_NOT_VALID,       TestFunc1,              (DLD_STATE *)Test_State_2},
  {NEW_START_DLD_EMM,   TestFunc2,              (DLD_STATE *)Test_State_1},
  {DLD_TIMEDOUT,        NULL,                   (DLD_STATE *)Exiting_State_Machine},
  {NULL_EVENT,          NULL,                   (DLD_STATE *)No_New_State}
};

const DLD_STATE Test_State_2[] =
{
  {CDS_NOT_VALID,       TestFunc3,              (DLD_STATE *)Test_State_2},
  {DLD_TIMEDOUT,        NULL,                   (DLD_STATE *)Exiting_State_Machine},
  {NULL_EVENT,          NULL,                   (DLD_STATE *)No_New_State}
};

#endif /* #ifdef CANTATA */

extern STATUS TraverseState(DLD_STATE *init_state, STATUS init_event);

#endif /* #ifndef _DLDSTATE_H */
