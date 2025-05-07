/*****************************************************************************
*  Copyright (c) 2010  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :MHSI
*  Task/Module Name  :File Loader Utility
*  File Name         :mhsi_file_loader_utility.h
*  Author            :Pooja S
*  Originated        :19/04/10
*
*  Description       :header file for MH.SI file loader utility component.
*                     It exposes all the deta structures and functions
*                     of file Loader
*
******************************************************************************/
#ifndef __INC_MHSI_FILELOADER_UTILITY__
#define __INC_MHSI_FILELOADER_UTILITY__

/*! \file mhsi_fileloader_utility.h
 *  \brief  Internal header file for MH SI component. It provides all the
 *          utility functions to MHSI.
 */

/******************************************************************************
##############################################################
#               Defines of MHSI.                             #
##############################################################
******************************************************************************/

/* Maximum number of characters for a filename appended with index value*/
#define MHSI_MAX_FILE_INDEX_CHARS               (11U)  /* uint16_t */

/******************************************************************************
##############################################################
#                                 Data Structures.                            #
##############################################################
******************************************************************************/
/*! \ingroup mhsi_fl_internal_structs
  * @{
  */

/* linkable inherited from by each free list object */
typedef struct MHSI_LINKABLE_TAG
{
    struct MHSI_LINKABLE_TAG *next;
} MHSI_LINKABLE;

/* MHSI list to add and remove the nodes */
typedef struct MHSI_LIST_TAG
{
    MHSI_INT_STATUS (* Add)(struct MHSI_LIST_TAG *self, void *new_node, bool add_in_front);
    void* (* Remove)(struct MHSI_LIST_TAG *self, bool remove_from_front);
    MHSI_INT_STATUS (* RemoveGiven)(struct MHSI_LIST_TAG *self, void *node_to_remove);
    MHSI_LINKABLE *head;
    uint8_t item_count;
} MHSI_LIST;

/* free list stack to get the free node and push it back after usage */
typedef struct MHSI_STACK_TAG
{
    void (* Push)(struct MHSI_STACK_TAG *self, void *linkable);
    void * (* Pop)(struct MHSI_STACK_TAG *self);
    MHSI_LINKABLE *top;
    uint32_t item_count;
}MHSI_STACK;

/*! \ingroup mhsi_internal_functions
 * @{
 */

/*****************************************************************************/
/*                     MH SI GENERIC INTERFACES                        */
/*****************************************************************************/

void MHSI_ListInitialise(
                        MHSI_LIST* list);

void MHSI_StackInitialise(
                        MHSI_STACK* stack);


MHSI_INT_STATUS MHSI_GetFileName(
                        const char* file_name,
                        uint32_t type,
                        char*       unique_file_name,
                        bool        is_decompress_file,
                        bool        is_storage_file);

MHSI_INT_STATUS MHSI_SetFileCollectionStatus(
                        MHSI_CC_INT_FILE_STATUS *file_collection_status,
                        MHSI_CC_INT_FILE_STATUS  file_status);

uint32_t MHSI_GetUniqueLRUNumber(void);



/*! @} */

#endif /* __INC_MHSI_FILELOADER_UTILITY__ */
