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
*  File Name           : dldstate.c
*  Author              : Martin Finn
*  Originated          :
*
*  Description         : download state transition routines
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   COXD  $$Date:   Oct 28 1996 13:16:08  $
*
******************************************************************************/

#include "type.h"

#include "apitype.h"

#include "dldtype.h"
#include "dlderror.h"

#include "dldstate.h"

const DLD_STATE Exiting_State_Machine[1] =
{
  {NULL_EVENT,            NULL,                   (DLD_STATE *)No_New_State}
};

const DLD_STATE No_New_State[1] =
{
  {NULL_EVENT,            NULL,                   (DLD_STATE *)No_New_State}
};

STATUS TraverseState(DLD_STATE *init_state, STATUS init_event)
{
  STATUS event = init_event;
  DLD_STATE *current_state;

  current_state = init_state;

  do
  {
    while (current_state->Condition != NULL_EVENT)
    {
      if (current_state->Condition == event)  /* found condition */
      {
        if (current_state->Transition)
        {
          event = (*current_state->Transition) ();
        }

        if (current_state->NextState != Exiting_State_Machine)
        {
          current_state = current_state->NextState;
        }

        break; /* from while loop */
      }
      else
      {
        current_state++; /* try next condition */
      }
    }

    if (current_state->Condition == NULL_EVENT)
    {
      DldError(DLD_UNRECOVERABLE_ERROR,
               DLD_GENERAL_ERROR,
               DLD_UNEXPECTED_EVENT,
               "TraverseState");
      break; /* drop out of do_while loop */
    }

  } while (current_state->NextState != Exiting_State_Machine);

  return (event);
}
