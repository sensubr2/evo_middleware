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
*  Project Name         :MHSI
*  Task/Module Name     :File Loader
*  File Name            :mhsi_cc_utility.c
*  Author               :Pooja S
*  Originated           :21/04/2010
*
*  Description          :Managing MHSI File List
*                        Get the file utilities like File Name and Priority
*                        Updating the file attributes, file collection status
*
******************************************************************************/
/* ANSI Include */
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/

#include <stdio.h>
#include <string.h>
#include <stdbool.h>

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/

/* CMCF Inc */
#include "system_common.h"
#include "diag_log.h"
#include "systemstring.h"

/* API includes */
#include "apimhsi.h"

/* Inter module Include */
#include "mhsi_internal.h"
#include "mhsi_cc_iftoqc.h"
#include "mhsi_log.h"

/* Intra module Includes */
#include "mhsi_cc_internal.h"
#include "mhsi_cfg.h"
#include "mhsi_cc_utility.h"

static void MHSI_StackPush(
                            MHSI_STACK *self,
                            void *           linkable);

static void * MHSI_StackPop(MHSI_STACK *self);

static MHSI_INT_STATUS MHSI_ListAddNode(
                            MHSI_LIST *list,
                            void *     new_node,
                            bool       add_in_front);

static void* MHSI_ListRemoveNode(
                            MHSI_LIST *list,
                            bool       remove_from_front);

static MHSI_INT_STATUS MHSI_ListRemoveGivenNode(
                           MHSI_LIST *list,
                           void *     node_to_remove);



/******************************************************************************
 *  Function Name : MHSI_ListInitialise
 *****************************************************************************/
 /*!
 *  \brief         This function initialises the file list with default values
 *                 and assigns the function pointers that are required
 *
 *  \param[in]     list : file list to be initialised
 *
 *****************************************************************************/
void MHSI_ListInitialise(MHSI_LIST* list)
{
    MHSI_DECLARE_FUNCTION("MHSI_ListInitialise");
    MHSI_LOG_FN_ENTRY();

    list->Add = MHSI_ListAddNode;
    list->Remove = MHSI_ListRemoveNode;
    list->RemoveGiven = MHSI_ListRemoveGivenNode;
    list->head = NULL;
    list->item_count = 0U;

    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}


/******************************************************************************
 *  Function Name : MHSI_StackInitialise
 *****************************************************************************/
 /*!
 *  \brief         Initialises the Stack Variables
 *
 *  \param[in]     stack : file stack
 *
 *****************************************************************************/
void MHSI_StackInitialise(MHSI_STACK* stack)
{
    MHSI_DECLARE_FUNCTION("MHSI_StackInitialise");
    MHSI_LOG_FN_ENTRY();

    stack->Push = MHSI_StackPush;
    stack->Pop = MHSI_StackPop;
    stack->top = NULL;
    stack->item_count = 0U;

    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}


/*******************************************************************************
 *
 *  Function Name : MHSI_StackPush
 *  Description   : Pushes current object onto a free list.
 *
 *  Parameters    : Free list object and current object pointers.
 *  Changes       : Current object next field and free list item count and top
 *                  fields.
 *  Returns       : Nothing.
 *
 ******************************************************************************/
static void MHSI_StackPush(
                          MHSI_STACK *self,
                          void *linkable)
{
    ((MHSI_LINKABLE *)linkable)->next = self->top;
    self->top = linkable;
    self->item_count += 1U;
}

/******************************************************************************
 *  Function Name : MHSI_StackPop
 *****************************************************************************/
 /*!
 *  \brief         Pops top object from a free list and initialises its fields.
 *
 *  \param[in]     stack : file stack
 *
 *  Returns       : Pointer to popped object.
 *
 *****************************************************************************/
static void * MHSI_StackPop(MHSI_STACK *self)
{
    MHSI_LINKABLE *linkable;

    MHSI_DECLARE_FUNCTION("MHSI_StackPop");

    if(self->item_count == 0U)
    {
        linkable = self->top;
    }
    else
    {
        linkable = self->top;
        self->top = linkable->next;
        linkable->next = NULL;
        self->item_count -= 1U;
    }

    if(linkable == NULL)
    {
        MHSI_LOG_ERROR(("Pop failed for item_count %u", self->item_count));
    }

    return(linkable);
}

/*****************************************************************************
 *
 *  Function Name  : MHSI_ListAddNode
 *  Description    : This function will add the node to the in front or in end
 *
 *  Param[IN]      : MHSI_LIST *list- List address in which the node is
 *                  going to be added.
 *  Param[IN]      : void *new_node- The node to be added in the list
 *  Param[IN]      : BOOLEAN add_in_front- Node to be added in front or in end
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 possible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_INVALID_PARAMETER - invalid parameter
 *
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_ListAddNode(
                            MHSI_LIST *list,
                            void *new_node,
                            bool add_in_front)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    MHSI_LINKABLE *add_node;
    MHSI_LINKABLE *temp_node;

    MHSI_DECLARE_FUNCTION("MHSI_ListAddNode");

    /* To avoid type casting in all the places using local variable */
    add_node = (MHSI_LINKABLE *)new_node;

    if(add_node != NULL)
    {
        if(add_in_front)
        {
            add_node->next = list->head;
            list->head = add_node;
        }
        else
        {
            /* Set New File node next to NULL */
            add_node->next = NULL;

            /* if head node is null */
            if(list->head == NULL)
            {
                list->head = add_node;
            }
            else
            {
                temp_node = list->head;

                while(temp_node->next != NULL)
                {
                    temp_node = temp_node->next;
                }

                /* while loop will end after it finds the last node */
                temp_node->next = add_node;
            }
        }

        list->item_count += 1U;
    }
    else
    {
        status = MHSI_INT_STATUS_INVALID_PARAMETER;
        MHSI_LOG_ERROR(("AddNode failed status 0x%X", status));
    }


    return(status);
}

/******************************************************************************
 *
 *  Function Name  : MHSI_ListRemoveNode
 *  Description    : This function will remove the node from list from
 *                   front or from end
 *
 *  Param[IN]      : MHSI_LIST *list- List address from which one
 *                   node is going to be removed from front or from end.
 *  Param[IN]      : BOOLEAN remove_from_front - Remove the node from front or from end
 *
 *  Returns        : Removed Node
 *
 ******************************************************************************/
static void* MHSI_ListRemoveNode (
                                MHSI_LIST *list,
                                bool remove_from_front)
{
    MHSI_LINKABLE *removed_node = NULL;

    MHSI_DECLARE_FUNCTION("MHSI_ListRemoveNode");

    /* removing is possible if head is NULL */
    if(list->head != NULL)
    {
        if(remove_from_front)
        {
            removed_node = list->head;
            list->head = removed_node->next;
            list->item_count -= 1U;
        }
        else
        {
            MHSI_LOG_ERROR(("Removing a node from the end is not supported"));
        }
    }

    return(removed_node);
}


/****************************************************************************
 *
 *  Function Name  : MHSI_ListRemoveGivenNode
 *  Description    : To remove the given node from list
 *
 *  Param[IN]      : list - mhsi list to remove the node from
 *  Param[IN]      : node_to_remove - node to be removed
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 possible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Request failed
 *                 MHSI_INT_STATUS_INVALID_PARAMETER - invalid parameter
 *
 ****************************************************************************/
static MHSI_INT_STATUS MHSI_ListRemoveGivenNode(
                                        MHSI_LIST *list,
                                        void *node_to_remove)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    bool node_found = false;
    MHSI_LINKABLE *temp_node;
    MHSI_LINKABLE *prev_node = NULL;
    MHSI_LINKABLE *remove_node;

    MHSI_DECLARE_FUNCTION("MHSI_ListRemoveGivenNode");
    MHSI_LOG_FN_ENTRY();

    remove_node = (MHSI_LINKABLE *)node_to_remove;

    if((list->head != NULL) && (remove_node != NULL))
    {
        temp_node = list->head;

        while(temp_node != NULL)
        {
            if(temp_node == remove_node)
            {
                node_found = true;
                break;
            }
            prev_node = temp_node;
            temp_node = temp_node->next;
        }

        if((node_found) && (temp_node != NULL))
        {
            /* removing Head Node Case */
            if(prev_node == NULL)
            {
                list->head = temp_node->next;
            }
            else
            {
                prev_node->next = temp_node->next;
            }

            status = MHSI_INT_STATUS_OK;
            list->item_count -= 1U;
        }
    }
    else
    {
        status = MHSI_INT_STATUS_INVALID_PARAMETER;
    }

    MHSI_LOG_FN_EXIT(status);

    return(status);
}

/*****************************************************************************
 *
 *  Function Name  :MHSI_GetFileName
 *  Description    :This function will give a unique file name by adding a unique
 *                  integer value in the file name.for a storage file and for
 *                  decompressed file it will be followed by "_dcmp" before
 *                  the extension
 *
 *  Param[IN]      :file_name- Give the file name that has to changed
 *  Param[OUT]     :unique_file_name- Given file name will be changed by
 *                  adding unique integer value in the end before extension.
 *  Param[IN]      :is_decompress_file - Which tells file name needed for
 *                                      decompressing
 *  Param[IN]      :is_storage_file - Is the name required for Storage file name
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 possible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Request failed
 *                 MHSI_INT_STATUS_INVALID_PARAMETER - invalid parameter
 *
 ****************************************************************************/
MHSI_INT_STATUS MHSI_GetFileName(
                                 const char* file_name,
                                 uint32_t    indx,
                                 char*       unique_file_name,
                                 bool        is_decompress_file,
                                 bool        is_storage_file)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_INVALID_PARAMETER;
    uint16_t        file_name_length = 0U;
    uint16_t        file_name_length_without_ext = 0U;
    uint16_t        file_name_length_tobe_copied = 0U;
    uint16_t        total_file_name_length = 0U;
    uint16_t        last_found_slash = 0U;
    static uint16_t file_index = 0U;
    char            file_name_with_index[MHSI_MAX_FILE_INDEX_CHARS + 1U] = "";
    char            file_name_loc[MHSI_MAX_FILE_NAME_LENGTH] = "";
    MHSI_CONFIG_STORAGE_INFO storage_info;


    MHSI_DECLARE_FUNCTION("MHSI_GetFileName");
    MHSI_LOG_FN_ENTRY();


    if ((file_name != NULL)&&
        (unique_file_name != NULL))
    {
        while(file_name[file_name_length] != '\0')
        {
            if(file_name[file_name_length] == '.')
            {
                /* We should not break the loop because:
                 * we are trying to find the filename (without extension)
                 * and there can be "dot" as a part of the filename.
                 */
                file_name_length_without_ext = file_name_length;
            }
            if (file_name[file_name_length] == '/') 
            {
                last_found_slash = file_name_length;
            }
            file_name_length++;
        }

        if((is_decompress_file) || (is_storage_file))
        {
#ifdef MHSI_FS_POSIX_USED
            if(is_storage_file && strstr(file_name, MHSI_DIRECTORY_FILE_NAME))
            {
                snprintf (file_name_with_index, sizeof(file_name_with_index),"_%d", file_index);
                file_index++;
            }
#else
            if(is_decompress_file)
            {
                snprintf(file_name_with_index, sizeof(file_name_with_index), "_dcmp");
            }
            if(is_storage_file)
            {
                snprintf (file_name_with_index, sizeof(file_name_with_index),"_%d", file_index);
                file_index++;
            }
#endif
            /* If file name length plus */
            if((file_name_length + strlen(file_name_with_index)) <
                                                MHSI_MAX_FILE_NAME_LENGTH)
            {
                strncpy(
                        unique_file_name,
                        (const char*)file_name,
                        (size_t)file_name_length_without_ext);
                strncpy(
                        &unique_file_name[file_name_length_without_ext],
                        (const char*)file_name_with_index,
                        strlen(file_name_with_index));

                file_name_length_tobe_copied = file_name_length - file_name_length_without_ext;
                strncpy(
                &unique_file_name[file_name_length_without_ext + strlen(file_name_with_index)],
                (const char*)(&file_name[file_name_length_without_ext]),
                (size_t)file_name_length_tobe_copied);

                total_file_name_length =
                        (uint16_t)(file_name_length + strlen(file_name_with_index));
                unique_file_name[total_file_name_length]= '\0';
                status = MHSI_INT_STATUS_OK;
            }
            else
            {
                status = MHSI_INT_STATUS_NOT_OK;
            }
        }
        else
        {
            memcpy(unique_file_name, file_name, (size_t)file_name_length);
            unique_file_name[file_name_length]= '\0';
            status = MHSI_INT_STATUS_OK;
        }

         if  (status == MHSI_INT_STATUS_OK)
        {
            (void)MHSI_CFG_RetrieveScheduleStorageInfo(indx, &storage_info);

            if (is_storage_file)
            {            
	            snprintf(file_name_loc, sizeof(file_name_loc), "%s%s",
	                     (char *)&(storage_info.path[0]),
	                     unique_file_name);
					 
	            strncpy(unique_file_name,
	                    file_name_loc,
	                    (sizeof(file_name_loc) - 1U));

	            unique_file_name[sizeof(file_name_loc) - 1U] = 0U;
			
            }
#ifdef MHSI_FS_POSIX_USED
            else if (is_decompress_file)
            {
                strcat((char *)storage_info.path, (const char *)storage_info.dcmp_path);

                snprintf(file_name_loc, sizeof(file_name_loc), "%s%s",
                 (char *)&(storage_info.path[0]),
                 (unique_file_name + last_found_slash + 1));
					 
                strncpy(unique_file_name,
	                    file_name_loc,
	                    (sizeof(file_name_loc) - 1U));

                unique_file_name[sizeof(file_name_loc) - 1U] = 0U;
             }
#endif


            MHSI_LOG_INFO3(("File Name %s", unique_file_name));
        }
        MHSI_LOG_INFO2(("File Name %s", unique_file_name));

    }
    else
    {
        MHSI_LOG_INFO3(("null values passed %d",status));
    }

    MHSI_LOG_FN_EXIT(status);

    return(status);
}

/**************************************************************************************
 *
 *  Function Name  MHSI_SetFileCollectionStatus
 *  Description    This function will update the file colection status
 *
 *  Param[IN/OUT]  file_collection_status - File collection status
 *  Param[IN]      file_status- file status that should be updated
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 possible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *
 *************************************************************************************/
MHSI_INT_STATUS MHSI_SetFileCollectionStatus(
                            MHSI_CC_INT_FILE_STATUS *file_collection_status,
                            MHSI_CC_INT_FILE_STATUS file_status)
{
    MHSI_DECLARE_FUNCTION("MHSI_SetFileCollectionStatus");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_INFO3(("File Collection Addr 0x%X ", file_collection_status));
    MHSI_LOG_INFO3(("File Collection existing status set 0x%X ", *file_collection_status));

    switch (file_status)
    {
        case MHSI_CC_INT_FILE_NOT_ENABLED:
        {
            /* Just assign to reset all the fileds */
            MHSI_ASSIGN_STATUS(*file_collection_status, MHSI_CC_INT_FILE_NOT_ENABLED);
        }
        break;

        case MHSI_CC_INT_FILE_ENABLED:
        {
            /*
             * If enabled bit is already set do not assign as, it will affect
             * previous values
             */
            if(!(MHSI_IS_STATUS_SET(*file_collection_status, MHSI_CC_INT_FILE_ENABLED)))
            {
                /* Just assign to reset all the fileds */
                MHSI_ASSIGN_STATUS(*file_collection_status, MHSI_CC_INT_FILE_ENABLED);
            }
            MHSI_RESET_STATUS(*file_collection_status, MHSI_CC_INT_FILE_NOT_ENABLED);
            MHSI_RESET_STATUS(*file_collection_status, MHSI_CC_INT_FILE_RETRY_ENABLED);
        }
        break;

        case MHSI_CC_INT_FILE_SCHEDULED:
        {
            /* If staus is not collected then only set as scheduled */
            if(!(MHSI_IS_STATUS_SET(*file_collection_status, MHSI_CC_INT_FILE_COLLECTED)))
            {
                /* Set scheduled */
                MHSI_SET_STATUS(*file_collection_status, MHSI_CC_INT_FILE_SCHEDULED);
            }

            /*
             * Do not reset collection failed and timedout as we want to know
             * the scheduled file collection is failed already
             */
        }
        break;

        case MHSI_CC_INT_FILE_COLLECTED:
        {
            /* Set As collected */
            MHSI_SET_STATUS(*file_collection_status, MHSI_CC_INT_FILE_COLLECTED);

            /* Reset Enabled , collection failed */
            MHSI_RESET_STATUS(*file_collection_status, MHSI_CC_INT_FILE_ENABLED);
            MHSI_RESET_STATUS(*file_collection_status, MHSI_CC_INT_FILE_COLLECTION_FAILED);
        }
        break;

        case MHSI_CC_INT_FILE_CANCELLING:
        {
            /* Set As collected */
            MHSI_SET_STATUS(*file_collection_status, MHSI_CC_INT_FILE_CANCELLING);
        }
        break;

        case MHSI_CC_INT_FILE_CANCELLED:
        {
            /* Reset cancelling and scheduled */
            MHSI_RESET_STATUS(*file_collection_status, MHSI_CC_INT_FILE_CANCELLING);
            MHSI_RESET_STATUS(*file_collection_status, MHSI_CC_INT_FILE_SCHEDULED);
            MHSI_SET_STATUS(*file_collection_status, MHSI_CC_INT_FILE_CANCELLED);
        }
        break;

        case MHSI_CC_INT_FILE_COLLECTION_FAILED:
        {
            /* Set Collection failed */
            MHSI_SET_STATUS(*file_collection_status, MHSI_CC_INT_FILE_COLLECTION_FAILED);
        }
        break;

        case MHSI_CC_INT_FILE_MONITORING:
        {
            /* Set monitoring */
            MHSI_SET_STATUS(*file_collection_status, MHSI_CC_INT_FILE_MONITORING);
            /* For monitoring also set state as scheduled */
            MHSI_SET_STATUS(*file_collection_status, MHSI_CC_INT_FILE_SCHEDULED);

            /* Reset monitoring collected, monitoring timedout, monitoring collection failed and
               monitoring disabled*/
            MHSI_RESET_STATUS(*file_collection_status, MHSI_CC_INT_FILE_MONITORING_COLLECTED);
            MHSI_RESET_STATUS(*file_collection_status, MHSI_CC_INT_FILE_MONITORING_COLLECTION_FAILED);
            MHSI_RESET_STATUS(*file_collection_status, MHSI_CC_INT_FILE_MONITORING_DISABLED);
        }
        break;

        case MHSI_CC_INT_FILE_MONITORING_COLLECTED:
        {
            MHSI_SET_STATUS(*file_collection_status, MHSI_CC_INT_FILE_MONITORING_COLLECTED);

            /* No chance of getting timeout after collection, so just set the state */
            MHSI_RESET_STATUS(*file_collection_status, MHSI_CC_INT_FILE_SCHEDULED);
            MHSI_RESET_STATUS(*file_collection_status, MHSI_CC_INT_FILE_MONITORING);
        }
        break;

        case MHSI_CC_INT_FILE_DELETED:
        {
            MHSI_SET_STATUS(*file_collection_status, MHSI_CC_INT_FILE_DELETED);
            MHSI_RESET_STATUS(*file_collection_status, MHSI_CC_INT_FILE_SCHEDULED);
            MHSI_RESET_STATUS(*file_collection_status, MHSI_CC_INT_FILE_COLLECTED);
        }
        break;

        case MHSI_CC_INT_FILE_MONITORING_COLLECTION_FAILED:
        {
            MHSI_RESET_STATUS(*file_collection_status, MHSI_CC_INT_FILE_SCHEDULED);
            MHSI_SET_STATUS(*file_collection_status, MHSI_CC_INT_FILE_MONITORING_COLLECTION_FAILED);
        }
        break;

        case MHSI_CC_INT_FILE_MONITORING_DISABLED:
        {
            /* Disable monitoring */
            MHSI_SET_STATUS(*file_collection_status, MHSI_CC_INT_FILE_MONITORING_DISABLED);
            /* Reset enable monitoring */
            MHSI_RESET_STATUS(*file_collection_status, MHSI_CC_INT_FILE_MONITORING);
        }
        break;

        case MHSI_CC_INT_FILE_COLLECTION_NOTIFIED:
        {
            /* If staus is not collected then only set as collected notified */
            if(!(MHSI_IS_STATUS_SET(*file_collection_status, MHSI_CC_INT_FILE_COLLECTION_NOTIFIED)))
            {
                MHSI_SET_STATUS(*file_collection_status, MHSI_CC_INT_FILE_COLLECTION_NOTIFIED);
            }
        }
        break;

        case MHSI_CC_INT_FILE_RETRY_ENABLED:
        {
            MHSI_SET_STATUS(*file_collection_status, MHSI_CC_INT_FILE_RETRY_ENABLED);
        }
        break;

        default:
        {
            MHSI_LOG_ERROR(("Collection Status Not Handled"));
        }
        break;
    }

    MHSI_LOG_INFO3(("File Collection status set 0x%X ", *file_collection_status));

    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);

    return(MHSI_INT_STATUS_OK);
}

/******************************************************************************
 *  Function Name : MHSI_GetUniqueLRUNumber
 *****************************************************************************/
 /*!
 *  \brief         Generates the unique number for assigning as "Least Recently USed"
 *                 whenevr QC gets the access to the file
 *
 *  \return        Returns the unique number to the caller
 *
 *****************************************************************************/
uint32_t MHSI_GetUniqueLRUNumber(void)
{
    static uint32_t f_mhsi_unique_number = 0U;
    /*!
     * \Unique number used to find out the least recently used file
     */
    f_mhsi_unique_number++;

    return (f_mhsi_unique_number);
}

