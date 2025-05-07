/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV Core
*  Task/Module Name    :  DB Manager: Priority Stack
*  File Name           :  pristack.c
*  Author              :  Chris Power
*  Originated          :  27/6/01
*
*  Description         :  Initialisation of the four queues to acquire tables
*                         (pending, allocating, suspended, allocated) and
*                         internal methods of PRIORITY_STACK to control
*                         the queues.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.7  $$Author:   dharmendrap  $$Date:   Jul 03 2007 14:59:26  $
*
******************************************************************************/

/* ANSI includes */
#include <stdio.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"
#ifdef USE_OSAL_INTERFACE_API
#include "osal.h"
#endif

/* HDI includes */
#include "hditype.h"
#include "hdisectn.h"
#ifdef CDI
#include "hdishim_demux.h"
#endif

/* API includes */
#include "apitype.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "coredbg.h"

/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "table.h"
#include "pristack.h"
#include "freelist.h"


#define STACK_TOP       0
#define STACK_BOTTOM    1

static STATUS DescheduleAllSubTables(PRIORITY_STACK *self, XCONNECTION xconnection);
static STATUS ScheduleSubTable(PRIORITY_STACK *self, SUB_TABLE *sub_table);
static STATUS DescheduleSubTable(PRIORITY_STACK *self, SUB_TABLE *sub_table);

static BOOLEAN SubTablePending(PRIORITY_STACK *self);
static BOOLEAN SubTableAllocated(PRIORITY_STACK *self, SUB_TABLE *sub_table);

static void PromoteSubTables(PRIORITY_STACK *self);

static SUB_TABLE * AllocateSubTable(PRIORITY_STACK *self);

static void AllocationGranted(PRIORITY_STACK *self, SUB_TABLE *sub_table);
static void AllocationSuspended(PRIORITY_STACK *self, SUB_TABLE *sub_table);
static void AllocationComplete(PRIORITY_STACK *self, SUB_TABLE *sub_table);

static void HighPriorityDeallocated(PRIORITY_STACK *self);
static void SystemPriorityDeallocated(PRIORITY_STACK *self);

static void AddSubTableAssociation (ASSOCIATION_STATE *self, UBYTE top_bottom, SUB_TABLE_ASSOC *association);
static SUB_TABLE_ASSOC * RemoveSubTableAssociation (ASSOCIATION_STATE *self, SUB_TABLE *sub_table);
static SUB_TABLE_ASSOC * RemoveFirstSubTableAssociation (ASSOCIATION_STATE *self);
static SUB_TABLE_ASSOC * RemoveXconSubTableAssociation(ASSOCIATION_STATE *self, XCONNECTION xconnection);
static SUB_TABLE_ASSOC * LocateSubTableAssociation (ASSOCIATION_STATE *self, SUB_TABLE *sub_table);
static SUB_TABLE_ASSOC * LocateFirstSubTableAssociation (ASSOCIATION_STATE *self);

/* SYSTEM priority stack instantiation */

PRIORITY_STACK system_priority_stack =
{
    DescheduleAllSubTables,
    ScheduleSubTable,
    DescheduleSubTable,
    SubTablePending,
    SubTableAllocated,
    PromoteSubTables,
    AllocateSubTable,
    AllocationGranted,
    AllocationSuspended,
    AllocationComplete,
    SystemPriorityDeallocated,
    {NULL, NULL},
    {NULL, NULL},
    {NULL, NULL},
    {NULL, NULL}
};

/* HIGH priority stack instantiation */

PRIORITY_STACK high_priority_stack =
{
    DescheduleAllSubTables,
    ScheduleSubTable,
    DescheduleSubTable,
    SubTablePending,
    SubTableAllocated,
    PromoteSubTables,
    AllocateSubTable,
    AllocationGranted,
    AllocationSuspended,
    AllocationComplete,
    HighPriorityDeallocated,
    {NULL, NULL},
    {NULL, NULL},
    {NULL, NULL},
    {NULL, NULL}
};

/* NORMAL priority stack instantiation */

PRIORITY_STACK normal_priority_stack =
{
    DescheduleAllSubTables,
    ScheduleSubTable,
    DescheduleSubTable,
    SubTablePending,
    SubTableAllocated,
    PromoteSubTables,
    AllocateSubTable,
    AllocationGranted,
    AllocationSuspended,
    AllocationComplete,
    PromoteSubTables,
    {NULL, NULL},
    {NULL, NULL},
    {NULL, NULL},
    {NULL, NULL}
};


/*******************************************************************************
 *
 *  Function Name : DescheduleAllSubTables
 *  Description   : Deschedule all subtables being acquired with the given
 *                  xconnection and priority.
 *
 *  Parameters    : PRIORITY_STACK *self, XCONNECTION xconnection
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS DescheduleAllSubTables(PRIORITY_STACK *self, XCONNECTION xconnection)
{
    STATUS status = PS_SUB_TABLES_UNSCHEDULED;
    SUB_TABLE_ASSOC *association;

    /* clear pending queue first */
    while((association = RemoveXconSubTableAssociation(&self->pending, xconnection)) != NULL)
    {
        /* Push back onto the free table association stack */
        (*free_sub_table_assocs.Push)(&free_sub_table_assocs, association);
        status = PS_SUB_TABLES_DESCHEDULED;
    }

    /* clear allocated queue second */
    while((association = RemoveXconSubTableAssociation(&self->allocated, xconnection)) != NULL)
    {
        /* Push back onto the free table association stack */
        (*free_sub_table_assocs.Push)(&free_sub_table_assocs, association);
        status = PS_SUB_TABLES_DESCHEDULED;
    }

    /* clear suspended queue third */
    while((association = RemoveXconSubTableAssociation(&self->suspended, xconnection)) != NULL)
    {
        /* Push back onto the free table association stack */
        (*free_sub_table_assocs.Push)(&free_sub_table_assocs, association);
        status = PS_SUB_TABLES_DESCHEDULED;
    }

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : ScheduleSubTable
 *  Description   : (Valid for pristack.c rev 1.1)
 *                  Attempts to append an ‘association’ to a pending queue
 *                  (priority depending on the input stack pointer ‘self’)
 *                  and link this item with the sub-table pointed to by the
 *                  input argument ‘sub_table’. The operation may fail if the
 *                  pool of associations is exhausted
 *                  (PS_SUB_TABLE_UNSCHEDULED returned in this case).
 *
 *  Parameters    : *self pointer to scheduling stack (queue set) to which
 *                        to add association
 *  Changes       :
 *  Returns       : Flag indicating whether queue append was achieved
 *
 ******************************************************************************/
static STATUS ScheduleSubTable(PRIORITY_STACK *self, SUB_TABLE *sub_table)
{
  STATUS status = PS_SUB_TABLE_UNSCHEDULED;
  SUB_TABLE_ASSOC *new_association;

  if((new_association = (*free_sub_table_assocs.Pop)(&free_sub_table_assocs)) != NULL)
  {
    new_association->sub_table = sub_table;
    AddSubTableAssociation(&self->pending, STACK_BOTTOM, new_association);
    status = PS_SUB_TABLE_SCHEDULED;
  }
  else
  {
      CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ScheduleSubTable","SUSPICIOUS!!! Subtable Assocs UNDERFLOW."));
  }

  return(status);
}


/*******************************************************************************
 *
 *  Function Name : DescheduleSubTable
 *  Description   : (Valid for pristack.c rev 1.1)
 *                  ancels a sub-table retrieval request by removing its
 *                    ‘association’ from the scheduler queues. This removal is
 *                    attempted first from the pending queue, then from the
 *                    allocated queue and finally the suspended queue. If the
 *                    sub-table association is not found on any of these queues
 *                    then the return flag has the value PS_SUB_TABLE_UNSCHEDULED.
 *
 *  Parameters    : *self  pointer to scheduling stack (queue set) from which
 *                            to remove the association
 *  Changes       :
 *  Returns       : Flag indicating whether removal was achieved
 *
 ******************************************************************************/
static STATUS DescheduleSubTable(PRIORITY_STACK *self, SUB_TABLE *sub_table)
{
    STATUS status = PS_SUB_TABLE_UNSCHEDULED;
    SUB_TABLE_ASSOC *association;

    /* check pending queue first */
    if((association = RemoveSubTableAssociation(&self->pending, sub_table)) != NULL)
    {
        /* discard association from scheduler */
        (*free_sub_table_assocs.Push)(&free_sub_table_assocs, association);
        status = PS_SUB_TABLE_DESCHEDULED;
    }
    /* check allocated queue second */
    else if((association = RemoveSubTableAssociation(&self->allocated, sub_table)) != NULL)
    {
        /* discard association from scheduler */
        (*free_sub_table_assocs.Push)(&free_sub_table_assocs, association);
        (*self->ThisPriorityDeallocated)(self);
        status = PS_SUB_TABLE_DESCHEDULED;
    }
    /* check suspended queue third */
    else if((association = RemoveSubTableAssociation(&self->suspended, sub_table)) != NULL)
    {
        /* discard association from scheduler */
        (*free_sub_table_assocs.Push)(&free_sub_table_assocs, association);
        status = PS_SUB_TABLE_DESCHEDULED;
    }
    return(status);
}


/*******************************************************************************
 *
 *  Function Name : AllocateSubTable
 *  Description   : (Valid for pristack.c rev 1.1)
 *                  Moves the first sub-table retrieval request (‘association’)
 *                    in the pending queue (of priority stack pointed to by
 *                    input argument) to the allocating queue of the same stack.
 *                    The move is achieved by deleting from the pending queue and
 *                    adding to the top of the allocating queue.
 *
 *  Parameters    : *self    pointer to one of the scheduling stacks (queue sets)
 *  Changes       :
 *  Returns       : Returns pointer to the sub-table to which the moved
 *                    association refers; NULL if the move operation failed
 *
 ******************************************************************************/
static SUB_TABLE * AllocateSubTable(PRIORITY_STACK *self)
{
    SUB_TABLE *sub_table = NULL;
    SUB_TABLE_ASSOC *association;

    /* move association from pending queue to allocating queue */
    association = RemoveFirstSubTableAssociation(&self->pending);
    if(association != NULL)
    {
        sub_table = association->sub_table;
        /* move to top of allocating queue */
        AddSubTableAssociation(&self->allocating, STACK_TOP, association);
    }
    return(sub_table);
}


/*******************************************************************************
 *
 *  Function Name : SubTablePending
 *  Description   : (Valid for pristack.c rev 1.1)
 *                  Tests whether there is a sub-table retrieval request
 *                    (‘association’) in the pending queue of the scheduling
 *                    stack pointed to by the input argument.
 *
 *  Parameters    : *self  pointer to one of the scheduling stacks (queue sets)
 *  Changes       :
 *  Returns       : Returns TRUE if a sub-table association is present in the
 *                    queue, FALSE otherwise
 *
 ******************************************************************************/
static BOOLEAN SubTablePending(PRIORITY_STACK *self)
{
    if(LocateFirstSubTableAssociation(&self->pending) != NULL)
    {
        return(TRUE);
    }
    else
    {
        return(FALSE);
    }
}


/*******************************************************************************
 *
 *  Function Name : SubTableAllocated
 *  Description   : (Valid for pristack.c rev 1.1)
 *                  Tests whether a data filter is currently allocated to
 *                    retrieval of a sub-table (of priority determined by the
 *                    stack pointer given in first input argument). This function
 *                    can be used in two ways : (a) test if any sub-table of the
 *                    given priority has a filter allocated to it; or (b) test if
 *                    a particular sub-table of the given priority has a filter
 *                    allocated to it. The former is achieved by setting the
 *                    input sub-table pointer to NULL.
 *
 *  Parameters    : *self        pointer to one of the scheduling stacks
 *                                (queue sets)
 *                    *sub_table    pointer to sub-table to be tested (may be NULL
 *                                as described above)
 *  Changes       :
 *  Returns       : Returns TRUE if a data filter is allocated to the sub-table
 *                    (or any sub-table of the given priority when sub_table is
 *                    NULL); otherwise FALSE
 *
 ******************************************************************************/
static BOOLEAN SubTableAllocated(PRIORITY_STACK *self, SUB_TABLE *sub_table)
{
    /* check if any sub-tables currently allocated */
    if(LocateFirstSubTableAssociation(&self->allocated) != NULL)
    {
        if(sub_table == NULL)
        {
            return(TRUE);
        }
        else
        {
            if(LocateSubTableAssociation(&self->allocated, sub_table) != NULL)
            {
                return(TRUE);
            }
            else
            {
                return(FALSE);
            }
        }
    }
    else
    {
        return(FALSE);
    }
}


/*******************************************************************************
 *
 *  Function Name : PromoteSubTables
 *  Description   : (Valid for pristack.c rev 1.1)
 *                  Moves sub-table retrieval requests (‘associations’) from
 *                    the suspended queue to the pending queue of the scheduling
 *                    stack pointed to by the input argument.
 *                    DMV : This function promotes any sub-tables in the suspended
 *                    state to the pending state when a sub-table of equal or
 *                    higher priority is deallocated from a filter.
 *
 *  Parameters    : *self  pointer to one of the scheduling stacks (queue sets)
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void PromoteSubTables(PRIORITY_STACK *self)
{
    SUB_TABLE_ASSOC *association;
    SUB_TABLE_ASSOC *prev_association = NULL;

    if(LocateFirstSubTableAssociation(&self->suspended) != NULL)
    {
        association = RemoveFirstSubTableAssociation(&self->suspended);
        while(association != NULL)
        {
            /* remove associations from suspended */
            association->next = prev_association;
            prev_association = association;
            association = RemoveFirstSubTableAssociation(&self->suspended);
        }
        association = prev_association;
        while(association != NULL)
        {
            /* add associations to pending, maintaining order */
            association = prev_association->next;
            AddSubTableAssociation(&self->pending, STACK_TOP, prev_association);
            prev_association = association;
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : AllocationGranted
 *  Description   : (Valid for pristack.c rev 1.1)
 *                  Moves a sub-table retrieval request (‘association’) from the
 *                    allocating queue to the allocated queue of the scheduling
 *                    stack pointed to by the input argument. This is achieved by
 *                    removing the association from the allocating queue an
 *                    appending it to the end of the allocated queue.
 *
 *  Parameters    : *self        pointer to one of the scheduling stacks
 *                                (queue sets)
 *                    *sub_table    pointer to the sub-table whose association is
 *                                to be moved
 *  Changes       :
 *  Returns       :    void
 *
 ******************************************************************************/
static void AllocationGranted(PRIORITY_STACK *self, SUB_TABLE *sub_table)
{
    SUB_TABLE_ASSOC *association;

    association = RemoveSubTableAssociation(&self->allocating, sub_table);
    if(association != NULL)
    {
        /* move to bottom of allocated queue */
        AddSubTableAssociation(&self->allocated, STACK_BOTTOM, association);
    }
}


/*******************************************************************************
 *
 *  Function Name : AllocationSuspended
 *  Description   : (Valid for pristack.c rev 1.1)
 *                  Moves a sub-table retrieval request (‘association’) from
 *                    the allocating or allocated queue to the suspended queue of
 *                    the scheduling stack pointed to by the input argument. This
 *                    is achieved by first finding in which queue the association
 *                    is currently defined (allocating or allocated), then
 *                    removing the association from that queue. If the association
 *                    was found on the allocating queue then it is appended to the
 *                     end of the suspended queue; if it was found on the allocated
 *                    queue then it is appended to the start of the suspended
 *                    queue.
 *
 *  Parameters    : *self        pointer to one of the scheduling stacks (queue
 *                                sets)
 *                    *sub_table    pointer to the sub-table whose association is
 *                                to be moved
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void AllocationSuspended(PRIORITY_STACK *self, SUB_TABLE *sub_table)
{
    SUB_TABLE_ASSOC *association;

    /* check allocating queue first */
    if((association = RemoveSubTableAssociation(&self->allocating, sub_table)) != NULL)
    {
        /* move to bottom of suspended queue */
        AddSubTableAssociation(&self->suspended, STACK_BOTTOM, association);
    }
    /* check allocated queue second */
    else if((association = RemoveSubTableAssociation(&self->allocated, sub_table)) != NULL)
    {
        (*self->ThisPriorityDeallocated)(self);
        /* move to top of suspended queue */
        AddSubTableAssociation(&self->suspended, STACK_TOP, association);
    }
}


/*******************************************************************************
 *
 *  Function Name : AllocationComplete
 *  Description   : (Valid for pristack.c rev 1.1)
 *                  Deletes a sub-table ‘association’ from an allocated queue
 *                    (priority depending on the input stack pointer ‘self’).
 *                    Releases the pool memory which was used by the association.
 *                    Also promotes associations of this and lower priority
 *                    sub-tables; exact behaviour of this promotion is dependent
 *                    on priority level of  the stack pointed to by the ‘self’
 *                    input.
 *
 *  Parameters    : *self        pointer to scheduling stack (queue set) whichcontains
 *                                sub-table association
 *                    *sub_table    pointer to sub-table whose allocation is
 *                                complete
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void AllocationComplete(PRIORITY_STACK *self, SUB_TABLE *sub_table)
{
    SUB_TABLE_ASSOC *association;

    association = RemoveSubTableAssociation(&self->allocated, sub_table);
    if(association != NULL)
    {
        /* discard association from scheduler */
        (*free_sub_table_assocs.Push)(&free_sub_table_assocs, association);
        (*self->ThisPriorityDeallocated)(self);
    }
}


/*******************************************************************************
 *
 *  Function Name : HighPriorityDeallocated
 *  Description   : (Valid for pristack.c rev 1.1)
 *                  Promotes sub-table retrieval requests (‘associations’) on
 *                    the high priority suspended queue to the high priority
 *                     pending queue. Signals to the normal priority scheduling
 *                    stack that a sub-table of higher priority has released a
 *                    data filter, which will cause normal priority suspended
 *                    requests to be promoted in a similar way.
 *
 *  Parameters    : *self    pointer to scheduling stack (queue set) which
 *                            contains de-allocated sub-table association
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void HighPriorityDeallocated(PRIORITY_STACK *self)
{
    PromoteSubTables(self);
    (*normal_priority_stack.HigherPriorityDeallocated)(&normal_priority_stack);
}


/*******************************************************************************
 *
 *  Function Name : SystemPriorityDeallocated
 *  Description   : (Valid for pristack.c rev 1.1)
 *                  Promotes sub-table retrieval requests (‘associations’) on
 *                    the system priority suspended queue to the system priority
 *                    pending queue. Signals to the high and normal priority
 *                    scheduling stacks that a sub-table of higher priority has
 *                    released a data filter, which will cause high and normal
 *                    priority suspended requests to be promoted in a similar way.
 *
 *  Parameters    : *self    pointer to scheduling stack (queue set) which
 *                            contains de-allocated sub-table association
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void SystemPriorityDeallocated(PRIORITY_STACK *self)
{
    PromoteSubTables(self);
    (*high_priority_stack.HigherPriorityDeallocated)(&high_priority_stack);
    (*normal_priority_stack.HigherPriorityDeallocated)(&normal_priority_stack);
}


/*******************************************************************************
 *
 *  Function Name : AddSubTableAssociation
 *  Description   : (Valid for pristack.c rev 1.1)
 *                  Inserts an element in a linked list which represents a
 *                    scheduling queue; the elements of such a list are
 *                    ‘associations’ which define references to sub-tables. The
 *                    function has three modes of operation : (a) if the list is
 *                    currently empty then the element to be added becomes the
 *                    only element, hence the ‘first’ and ‘last’ associations are
 *                    copies of the new association; (b) if the list is currently
 *                    non-empty and the top_bottom flag is STACK_TOP then the
 *                    element is added to the start of the list and the ‘first’
 *                    association is a copy of the new association; (c) if the
 *                    list is currently non-empty and the top_bottom flag is
 *                    STACK_BOTTOM then the element is added to the end of the
 *                    list and the ‘last’ association is a copy of the new
 *                    association.
 *
 *  Parameters    : *self        pointer to list (queue) to which to add an
 *                                element
 *                    top_bottom    defines where in list the element will be
 *                                inserted
 *                    *association pointer to element to be added to list
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void AddSubTableAssociation(ASSOCIATION_STATE *self, UBYTE top_bottom, SUB_TABLE_ASSOC *association)
{
    if(association != NULL)
    {
        if(self->first_association == NULL)
        {
            association->next = NULL;
            self->first_association = association;
            self->last_association = association;
        }
        else
        {
            if(top_bottom == STACK_TOP)
            {
                association->next = self->first_association;
                self->first_association = association;
            }
            else if(top_bottom == STACK_BOTTOM)
            {
                association->next = NULL;
                self->last_association->next = association;
                self->last_association = association;
            }
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : RemoveSubTableAssociation
 *  Description   : (Valid for pristack.c rev 1.1)
 *                  Deletes a sub-table association from a linked list
 *                  (queue/stack) of associations. The case where the deleted
 *                  association is the first in the list is handled separately
 *                  in the first part of this function. If this is not the case
 *                  then a loop is used to iterate through the list and find the
 *                  association to delete. In addition the function ensures that
 *                  the pointers to the first and last list elements are correctly
 *                  maintained after the deletion.
 *
 *  Parameters    : *self pointer to queue from which element is being
 *                  deleted
 *                  *sub_table pointer to sub_table whose association is to be
 *                  deleted
 *  Changes       :
 *  Returns       : Returns a pointer to the deleted association (NULL if
 *                  deletion failed)
 *
 ******************************************************************************/
static SUB_TABLE_ASSOC * RemoveSubTableAssociation(ASSOCIATION_STATE *self, SUB_TABLE *sub_table)
{
    SUB_TABLE_ASSOC *association = NULL;
    SUB_TABLE_ASSOC *prev_association;

    /* remove a specific association */
    if(self->first_association != NULL)
    {
        association = self->first_association;
        if(association->sub_table == sub_table)
        {
            self->first_association = association->next;
            association->next = NULL;
            if(self->last_association == association)
            {
                self->last_association = self->first_association;
            }
        }
        else
        {
            prev_association = association;
            association = association->next;
            while(association != NULL)
            {
                if(association->sub_table == sub_table)
                {
                    prev_association->next = association->next;
                    association->next = NULL;
                    if(self->last_association == association)
                    {
                        self->last_association = prev_association;
                    }
                    break;
                }
                prev_association = association;
                association = association->next;
            }
        }
    }
    return(association);
}


/*******************************************************************************
 *
 *  Function Name : RemoveFirstSubTableAssociation
 *  Description   : (Valid for pristack.c rev 1.1)
 *                  Deletes the first sub-table association from a linked list
 *                  (queue/stack) of associations. In addition the function
 *                  ensures that the pointers to the first and last list
 *                  elements are correctly maintained after the deletion.
 *
 *  Parameters    : *self  pointer to queue from which element is being deleted
 *  Changes       :
 *  Returns       : Returns a pointer to the deleted association (NULL if
 *                  deletion failed)
 *
 ******************************************************************************/
static SUB_TABLE_ASSOC * RemoveFirstSubTableAssociation(ASSOCIATION_STATE *self)
{
    SUB_TABLE_ASSOC *association;

    association = self->first_association;
    if(association != NULL)
    {
        /* remove first association in queue */
        self->first_association = association->next;
        association->next = NULL;
        if(self->last_association == association)
        {
            self->last_association = self->first_association;
        }
    }
    return(association);
}


/*******************************************************************************
 *
 *  Function Name : RemoveSubTableAssociation
 *  Description   : (Valid for pristack.c rev 1.1)
 *                  Deletes a sub-table association from a linked list
 *                  (queue/stack) of associations. The case where the deleted
 *                  association is the first in the list is handled separately
 *                  in the first part of this function. If this is not the case
 *                  then a loop is used to iterate through the list and find the
 *                  association to delete. In addition the function ensures that
 *                  the pointers to the first and last list elements are correctly
 *                  maintained after the deletion.
 *
 *  Parameters    : *self pointer to queue from which element is being
 *                  deleted
 *                  *sub_table pointer to sub_table whose association is to be
 *                  deleted
 *  Changes       :
 *  Returns       : Returns a pointer to the deleted association (NULL if
 *                  deletion failed)
 *
 ******************************************************************************/
static SUB_TABLE_ASSOC * RemoveXconSubTableAssociation(ASSOCIATION_STATE *self, XCONNECTION xconnection)
{
  SUB_TABLE_ASSOC *association = NULL;
  SUB_TABLE_ASSOC *prev_association;

  /* remove a specific association */
  if(self->first_association != NULL)
  {
    association = self->first_association;
    if((*association->sub_table->class->GetXconnection)(association->sub_table) == xconnection)
    {
      self->first_association = association->next;
      association->next = NULL;
      if(self->last_association == association)
      {
        self->last_association = self->first_association;
      }
    }
    else
    {
      prev_association = association;
      association = association->next;
      while(association != NULL)
      {
        if((*association->sub_table->class->GetXconnection)(association->sub_table) == xconnection)
        {
          prev_association->next = association->next;
          association->next = NULL;
          if(self->last_association == association)
          {
            self->last_association = prev_association;
          }
          break;
        }
        prev_association = association;
        association = association->next;
      }
    }
  }
  return(association);
}


/*******************************************************************************
 *
 *  Function Name : LocateSubTableAssociation
 *  Description   : (Valid for pristack.c rev 1.1)
 *                  Iterates through a linked list (queue) to find an
 *                    ‘association’ which points to the sub-table given as input
 *                    argument. Returns NULL if not found.
 *
 *  Parameters    : *self        pointer to queue in which to search for
 *                                sub-table reference
 *                    *sub_table    pointer to sub_table to search for
 *  Changes       :
 *  Returns       : Returns a pointer to the association which refers to
 *                    sub_table; may be NULL if not
 *
 *
 ******************************************************************************/
static SUB_TABLE_ASSOC * LocateSubTableAssociation(ASSOCIATION_STATE *self, SUB_TABLE *sub_table)
{
    SUB_TABLE_ASSOC *association;

    association = self->first_association;
    while(association != NULL)
    {
        if(association->sub_table == sub_table)
        {
            break;
        }
        else
        {
            association = association->next;
        }
    }
    return(association);
}


/*******************************************************************************
 *
 *  Function Name : LocateFirstSubTableAssociation
 *  Description   : (Valid for pristack.c rev 1.1)
 *                  Returns a pointer to the first element in a linked list of
 *                  associations (scheduling queue); this pointer is a direct
 *                  copy of the linked list ‘first_association’ pointer.
 *
 *  Parameters    : *self    pointer to queue from which to get the association
 *                  pointer
 *  Changes       :
 *  Returns       : Returns a pointer to the first association element in the
 *                  queue
 *
 ******************************************************************************/
static SUB_TABLE_ASSOC * LocateFirstSubTableAssociation(ASSOCIATION_STATE *self)
{
    return(self->first_association);
}

#ifdef TEST_FILTER_USAGE
/*******************************************************************************
 *
 *  Function Name : PrintSystemPriorityQueue
 *  Description   : To print the current status of the system priority queue
 *
 *
 *  Parameters  : None
 *
 *  Changes     : None
 *  Returns     : None
 *
 ******************************************************************************/
void PrintSystemPriorityQueue()
{
    SUB_TABLE_ASSOC* temp = NULL;

    CoreDebug("PrintSystemPriorityQueue");
    for( temp = system_priority_stack.pending.first_association; temp != NULL; temp = temp->next)
    {
        if(temp->sub_table->parent->type == EIT_SCHED)
        {
            CoreDebug("System Pending %d 0x%X 0x%X Priority: %d day:%d", temp->sub_table->table_id_extension_1,
                                                    temp->sub_table->table_id_extension_2,
                                                    temp->sub_table->table_id_extension_3,
                                                    temp->sub_table->priority,
                                                    GetDaysFromSubTable(temp->sub_table));
        }
    }
    for( temp = system_priority_stack.allocating.first_association; temp != NULL; temp = temp->next)
    {
        if(temp->sub_table->parent->type == EIT_SCHED)
        {
            CoreDebug("System allocating %d 0x%X 0x%X Priority: %d day:%d", temp->sub_table->table_id_extension_1,
                                                    temp->sub_table->table_id_extension_2,
                                                    temp->sub_table->table_id_extension_3,
                                                    temp->sub_table->priority,
                                                    GetDaysFromSubTable(temp->sub_table));

        }
    }
    for( temp = system_priority_stack.suspended.first_association; temp != NULL; temp = temp->next)
    {
        if(temp->sub_table->parent->type == EIT_SCHED)
        {
            CoreDebug("System suspended %d 0x%X 0x%X Priority: %d day:%d", temp->sub_table->table_id_extension_1,
                                                    temp->sub_table->table_id_extension_2,
                                                    temp->sub_table->table_id_extension_3,
                                                    temp->sub_table->priority,
                                                    GetDaysFromSubTable(temp->sub_table));

        }
    }
    for( temp = system_priority_stack.allocated.first_association; temp != NULL; temp = temp->next)
    {
        if(temp->sub_table->parent->type == EIT_SCHED)
        {
            CoreDebug("System allocated %d 0x%X 0x%X Priority: %d day:%d", temp->sub_table->table_id_extension_1,
                                                    temp->sub_table->table_id_extension_2,
                                                    temp->sub_table->table_id_extension_3,
                                                    temp->sub_table->priority,
                                                    GetDaysFromSubTable(temp->sub_table));

        }
    }
}

/*******************************************************************************
 *
 *  Function Name : PrintHighPriorityQueue
 *  Description   : To print the current status of the high priority queue
 *
 *
 *  Parameters  : None
 *
 *  Changes     : None
 *  Returns     : None
 *
 ******************************************************************************/
void PrintHighPriorityQueue()
{
    SUB_TABLE_ASSOC* temp = NULL;

    CoreDebug("PrintHighPriorityQueue");
    for( temp = high_priority_stack.pending.first_association; temp != NULL; temp = temp->next)
    {
        if(temp->sub_table->parent->type == EIT_SCHED)
        {
            CoreDebug("High Pending %d 0x%X 0x%X Priority: %d day:%d", temp->sub_table->table_id_extension_1,
                                                    temp->sub_table->table_id_extension_2,
                                                    temp->sub_table->table_id_extension_3,
                                                    temp->sub_table->priority,
                                                    GetDaysFromSubTable(temp->sub_table));
        }
    }
    for( temp = high_priority_stack.allocating.first_association; temp != NULL; temp = temp->next)
    {
        if(temp->sub_table->parent->type == EIT_SCHED)
        {
            CoreDebug("High allocating %d 0x%X 0x%X Priority: %d day:%d", temp->sub_table->table_id_extension_1,
                                                    temp->sub_table->table_id_extension_2,
                                                    temp->sub_table->table_id_extension_3,
                                                    temp->sub_table->priority,
                                                    GetDaysFromSubTable(temp->sub_table));

        }
    }
    for( temp = high_priority_stack.suspended.first_association; temp != NULL; temp = temp->next)
    {
        if(temp->sub_table->parent->type == EIT_SCHED)
        {
            CoreDebug("High suspended %d 0x%X 0x%X Priority: %d day:%d", temp->sub_table->table_id_extension_1,
                                                    temp->sub_table->table_id_extension_2,
                                                    temp->sub_table->table_id_extension_3,
                                                    temp->sub_table->priority,
                                                    GetDaysFromSubTable(temp->sub_table));

        }
    }
    for( temp = high_priority_stack.allocated.first_association; temp != NULL; temp = temp->next)
    {
        if(temp->sub_table->parent->type == EIT_SCHED)
        {
            CoreDebug("High allocated %d 0x%X 0x%X Priority: %d day:%d", temp->sub_table->table_id_extension_1,
                                                    temp->sub_table->table_id_extension_2,
                                                    temp->sub_table->table_id_extension_3,
                                                    temp->sub_table->priority,
                                                    GetDaysFromSubTable(temp->sub_table));

        }
    }
}

/*******************************************************************************
 *
 *  Function Name : PrintNormalPriorityQueue
 *  Description   : To print the current status of the normal priority queue
 *
 *
 *  Parameters  : None
 *
 *  Changes     : None
 *  Returns     : None
 *
 ******************************************************************************/
void PrintNormalPriorityQueue()
{
    SUB_TABLE_ASSOC* temp = NULL;

    CoreDebug("PrintNormalPriorityQueue");
    for( temp = normal_priority_stack.pending.first_association; temp != NULL; temp = temp->next)
    {
        if(temp->sub_table->parent->type == EIT_SCHED)
        {
            CoreDebug("Normal Pending %d 0x%X 0x%X Priority: %d day: %d", temp->sub_table->table_id_extension_1,
                                                    temp->sub_table->table_id_extension_2,
                                                    temp->sub_table->table_id_extension_3,
                                                    temp->sub_table->priority,
                                                    GetDaysFromSubTable(temp->sub_table));
        }
    }
    for( temp = normal_priority_stack.allocating.first_association; temp != NULL; temp = temp->next)
    {
        if(temp->sub_table->parent->type == EIT_SCHED)
        {
            CoreDebug("Normal allocating %d 0x%X 0x%X Priority: %d day: %d", temp->sub_table->table_id_extension_1,
                                                    temp->sub_table->table_id_extension_2,
                                                    temp->sub_table->table_id_extension_3,
                                                    temp->sub_table->priority,
                                                    GetDaysFromSubTable(temp->sub_table));
        }
    }
    for( temp = normal_priority_stack.suspended.first_association; temp != NULL; temp = temp->next)
    {
        if(temp->sub_table->parent->type == EIT_SCHED)
        {
            CoreDebug("Normal suspended %d 0x%X 0x%X Priority: %d day: %d", temp->sub_table->table_id_extension_1,
                                                    temp->sub_table->table_id_extension_2,
                                                    temp->sub_table->table_id_extension_3,
                                                    temp->sub_table->priority,
                                                    GetDaysFromSubTable(temp->sub_table));
        }
    }
    for( temp = normal_priority_stack.allocated.first_association; temp != NULL; temp = temp->next)
    {
        if(temp->sub_table->parent->type == EIT_SCHED)
        {
            CoreDebug("Normal allocated %d 0x%X 0x%X Priority: %d day: %d", temp->sub_table->table_id_extension_1,
                                                    temp->sub_table->table_id_extension_2,
                                                    temp->sub_table->table_id_extension_3,
                                                    temp->sub_table->priority,
                                                    GetDaysFromSubTable(temp->sub_table));

        }
    }
}
#endif /* TEST_FILTER_USAGE */

