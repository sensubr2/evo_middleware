/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Phase One API
*  Task/Module Name    :    GUI
*  File Name           :
*  Author              :    Peter Rogers
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.1  $$Author:   BODENA  $$Date:   Mar 23 2000 12:28:34  $
*
******************************************************************************/


typedef struct
{
    BOOLEAN in_use;
    void *free_block;
    USHORT block_size;
#ifdef _DEBUG
    SHORT pool_block_counter;
#endif
} POOL;

/* public fucntions for guipool.h */
STATUS CreatePool(void *mem, USHORT block_size, USHORT num_blocks, POOL **pool);
STATUS DeletePool(POOL *pool);
void *GetPoolMemoryBlock(POOL *pool, USHORT mem_size);
STATUS FreePoolMemoryBlock(POOL *pool, void *mem);

TAG GetTagMemoryBlock(POOL *pool, USHORT mem_size, USHORT tag_type);
void *LocateTagMemory(TAG tag, USHORT tag_type);
STATUS FreeTagMemory(TAG tag);
