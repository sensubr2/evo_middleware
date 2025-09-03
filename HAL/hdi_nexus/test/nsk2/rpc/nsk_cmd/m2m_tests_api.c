#include <stdio.h>
#include <string.h>
#include "ndstypes.h"
#include "nsk2hdi.h"
#include "highhdi282.h"
#include "nskmapi.h"
#include "gskdata.h"

#if 1
#define NSK2HDI_DEBUG_PRINT printf
#else
#define NSK2HDI_DEBUG_PRINT 
#endif

#pragma pack(1)
typedef struct DMA_CAPABILITIES {

    NDS_UBYTE desc_tag;
    NDS_UBYTE descr_len;
    NDS_ULONG max_data_size;
    NDS_ULONG min_data_size;
    NDS_ULONG data_size_granularity;
    NDS_ULONG data_alignment;
    NDS_ULONG capablity;
}DMA_CAPABILITIES;
#pragma pack()

#define M2M_PROPERTIES_MAX_SIZE     1024
#define M2M_MAX_TEST_VECTOR_SIZE    2048
#define M2M_MAX_TEST_VECTOR         5
#define MAX_DESCRIPTOR_SIZE         64
#define MAX_KEY_SIZE                16
#define MAX_IV_SIZE                 16

static NSK2HDI_FTABLE   m2m_vtable;
static void             *M2M_cookie;
static NSK2HDI_HANDLE   DMA_handle;
static NSK2HDI_HANDLE   M2MCmChannel_handle;
static NDS_UBYTE        Vector[M2M_MAX_TEST_VECTOR][M2M_MAX_TEST_VECTOR_SIZE];
static NDS_UBYTE        M2M_key[MAX_KEY_SIZE];
static NDS_UBYTE        M2M_key_length = 0;
static NDS_UBYTE        M2M_IV[MAX_IV_SIZE];
static NDS_UBYTE        M2M_IV_length = 0;
static NDS_UBYTE        M2M_IV2[MAX_IV_SIZE];
static NDS_UBYTE        M2M_IV2_length = 0;

extern NSK2HDI_GROUP_INFO   m2m_groups_info[NSK2HDI_MAX_GROUPS_NUM];
extern NSK2HDI_DEVICE_ID    DMA_DeviceID;
extern NSK2HDI_DEVICE_ID	nskm_device_id;

int getSwitches(int alg, unsigned char switches[12], int *useNsk, unsigned char *key_size);

static void NotifyAccessTimeout(unsigned long lock_handle, unsigned long nsk_status_flags, unsigned long param)
{
    
    unsigned int    nsk_status;

	NSK2HDI_DEBUG_PRINT("NotifyAccessTimeout: handle=%lx, NSK Busy=%d\n", lock_handle, (nsk_status_flags & NSKM_NSK_STATUS_BUSY_MASK) ? 1 : 0);
        
    nsk_status = NSKM_Reset(nskm_device_id, NSKM_RESERVED_LOCK_HANDLE);
    
}

/***************************************************************************/
/* Function name	: M2M_InitTest                                         */
/* Description	    : Test vectors initialization                          */
/* Return type		: void                                                 */
/* Argument			: NDS_UBYTE *key                                       */
/* Argument			: NDS_UBYTE *IV                                        */
/***************************************************************************/
NSK2HDI_STATUS M2M_InitTest(NDS_UBYTE *key, NDS_UBYTE key_size, NDS_UBYTE * IV, NDS_UBYTE IV_length, NDS_UBYTE * IV2, NDS_UBYTE IV2_length)
{
    NSK2HDI_STATUS  status = NSK2HDI_STATUS_FAILED;

    if(key_size <= sizeof(M2M_key) && IV_length <= sizeof(M2M_IV) && IV2_length <= sizeof(M2M_IV2)) {

        memset(Vector, 0, sizeof(Vector));
    
        memcpy(M2M_key, key, key_size);
        M2M_key_length = key_size;

        memcpy(M2M_IV, IV, IV_length); 
        M2M_IV_length = IV_length;

        memcpy(M2M_IV2, IV2, IV2_length); 
        M2M_IV2_length = IV2_length;

        /* get v_table contains all API's pointers*/
        NSK2HDI_GetVtable(&m2m_vtable); 

        status = NSK2HDI_STATUS_OK;
    }

#if 0 /* def NSK2_RPC  */
		status = m2m_vtable.M2m_ChannelDevice_Open(m2m_groups_info[0].group.device_id, &M2MCmChannel_handle);
	
		if(status != NSK2HDI_STATUS_OK)
		{
			NSK2HDI_DEBUG_PRINT("M2M_LoadKey:: M2m_ChannelDevice_Open failed\n");
			return (NDS_STATUS)status;
		}
	
		NSK2HDI_DEBUG_PRINT("M2M_LoadKey:: M2m_ChannelDevice_Open of group id [%d] succeeded\n", (int)m2m_groups_info[0].group.device_id);
	
		status = m2m_vtable.M2m_ChannelDevice_GetCookie(M2MCmChannel_handle, &M2M_cookie);
	
		if(status != NSK2HDI_STATUS_OK)
		{
			NSK2HDI_DEBUG_PRINT("M2M_LoadKey:: M2m_ChannelDevice_GetCookie failed\n");
			/*
			*  Closing the opened devices
			*/
			m2m_vtable.M2m_ChannelDevice_Close(M2MCmChannel_handle);
			return (NDS_STATUS)status;
		}
	
#endif


    return status;
}

/***************************************************************************/
/* Function name	: M2M_SetTestVector                                    */
/* Description	    : 	                                                   */
/* Return type		: void                                                 */
/* Argument			: NDS_UBYTE *vector - test vector                      */
/* Argument			: NDS_ULONG v_size  - test vector size                 */
/***************************************************************************/
NSK2HDI_STATUS M2M_SetTestVector(NDS_UBYTE *vector, NDS_ULONG vector_size)
{
    NSK2HDI_STATUS  status = NSK2HDI_STATUS_FAILED;

    if(vector_size <= sizeof(Vector[0])) {
        memcpy(Vector[0], vector, vector_size);
        status = NSK2HDI_STATUS_OK;
    }

    return status;
}

/***************************************************************************/
/* Function name	: M2M_OpenDma                                          */
/* Description	    :                                                      */	
/* Return type		: NSK2HDI_STATUS                                       */ 
/* Argument			:                                                      */
/***************************************************************************/
NSK2HDI_STATUS M2M_DmaOpen(NDS_ULONG *handle) 
{
    NSK2HDI_STATUS  status = NSK2HDI_STATUS_FAILED;

    status = m2m_vtable.Dma_Device_Open(DMA_DeviceID, &DMA_handle);
    
    handle = (NDS_ULONG*)DMA_handle; 
    return status;
}

/***************************************************************************/
/* Function name	: M2M_DmaGetProperties                                 */
/* Description	    : 	                                                   */
/* Return type		: NSK2HDI_STATUS                                       */
/* Argument			: NDS_UBYTE *prop                                      */
/***************************************************************************/
NSK2HDI_STATUS M2M_DmaGetProperties(NDS_ULONG *granularity, NDS_ULONG *alignment, NDS_ULONG *size)
{
    NSK2HDI_STATUS      status = NSK2HDI_STATUS_FAILED;
    NDS_UBYTE           properties[M2M_PROPERTIES_MAX_SIZE];
    NDS_ULONG           prop_size = 0;
    DMA_CAPABILITIES    *dma_cap;

    status = m2m_vtable.Dma_Device_GetProperties(DMA_handle, NSK2HDI_DMA_READ_ALL_DESCRIPTORS_REQUEST, &prop_size, NULL);

    *size = prop_size;

    if(status == NSK2HDI_STATUS_OK && prop_size)
    {
        status = m2m_vtable.Dma_Device_GetProperties(DMA_handle, NSK2HDI_DMA_READ_ALL_DESCRIPTORS_REQUEST, &prop_size, properties);
    }
    if(status == NSK2HDI_STATUS_OK)
    {
        dma_cap = (DMA_CAPABILITIES*)properties;
        *alignment = dma_cap->data_alignment;
        *granularity = dma_cap->data_size_granularity;
    }
    return status;

}

/***************************************************************************/
/* Function name	: M2M_GetCapabilities                                  */
/* Description	    :                                                      */	
/* Return type		: NSK2HDI_STATUS                                       */ 
/* Argument			: NDS_ULONG *size   -                                  */
/* Argument			: NDS_UBYTE *dscr   -                                  */
/* Argument			: NDS_ULONG *cookie -                                  */
/***************************************************************************/
unsigned long M2M_GetCapabilities(NDS_ULONG *size, NDS_UBYTE *dscr, NDS_ULONG *cookie)
{

    NSK2HDI_STATUS  status = NSK2HDI_STATUS_FAILED;

    status = m2m_vtable.M2m_ChannelDevice_Open(m2m_groups_info[0].group.device_id, &M2MCmChannel_handle);

    if(status != NSK2HDI_STATUS_OK)
    {
        NSK2HDI_DEBUG_PRINT("M2M_LoadKey:: M2m_ChannelDevice_Open failed\n");
        return (NDS_STATUS)status;
    }

    NSK2HDI_DEBUG_PRINT("M2M_LoadKey:: M2m_ChannelDevice_Open of group id [%d] succeeded\n", (int)m2m_groups_info[0].group.device_id);

    status = m2m_vtable.M2m_ChannelDevice_GetCookie(M2MCmChannel_handle, &M2M_cookie);

    if(status != NSK2HDI_STATUS_OK)
    {
        NSK2HDI_DEBUG_PRINT("M2M_LoadKey:: M2m_ChannelDevice_GetCookie failed\n");
        /*
        *  Closing the opened devices
        */
        m2m_vtable.M2m_ChannelDevice_Close(M2MCmChannel_handle);
        return (NDS_STATUS)status;
    }

    NSK2HDI_DEBUG_PRINT("M2M_LoadKey:: M2m_ChannelDevice_GetCookie succeeded\n");

	memcpy(dscr, m2m_groups_info[0].desc_group, m2m_groups_info[0].desc_size); 
    *size = m2m_groups_info[0].desc_size;

printf("*size = %d m2m_groups_info[0].desc_size = %d \n",*size, m2m_groups_info[0].desc_size);


    cookie = (NDS_ULONG*)M2M_cookie;

    return status;
}

/***************************************************************************/
/* Function name	: M2M_LoadKey                                          */
/* Description	    :                                                      */	
/* Return type		: NSK2HDI_STATUS                                       */ 
/* Argument			: NDS_UBYTE operation      -                           */
/* Argument			: NDS_ULONG algorithm      -                           */
/* Argument			: NDS_UBYTE *failure_stage -                           */
/***************************************************************************/
NSK2HDI_STATUS M2M_LoadKey(NDS_UBYTE operation, NDS_UBYTE algorithm, NDS_UBYTE *failure_stage)
{
    NSK2HDI_STATUS  status = NSK2HDI_STATUS_FAILED;
    NDS_ULONG       lock_handle = 0;
    NDS_UBYTE       input_data[NSK2HDI_DEFAULT_INPUT_DATA_LEN], output_data[NSK2HDI_DEFAULT_INPUT_DATA_LEN];
    NDS_UBYTE       switches[12]; 
    int             useNsk, m2m_descriptor_len = 0;
    NDS_UBYTE       kteMode = 0x02;  
    NDS_UBYTE       ExtendedVarId[3] = {0,0,0};
    NDS_UBYTE       m2m_descriptor[64];

    *failure_stage = 0;


    getSwitches(algorithm, switches, &useNsk, &M2M_key_length);

    m2m_descriptor[m2m_descriptor_len++] = NSK2HDI_M2MCHANNEL_ALGORITHM_DESC_TAG;
    m2m_descriptor[m2m_descriptor_len++] = 1;
    m2m_descriptor[m2m_descriptor_len++] = algorithm;
    m2m_descriptor[m2m_descriptor_len++] = NSK2HDI_M2MCHANNEL_OPERATION_DESC_TAG;
    m2m_descriptor[m2m_descriptor_len++] = 1;
    m2m_descriptor[m2m_descriptor_len++] = operation;

    if(!useNsk) {

        m2m_descriptor[m2m_descriptor_len++] = NSK2HDI_M2MCHANNEL_CLEAR_SWKEY_DESC_TAG;
        m2m_descriptor[m2m_descriptor_len++] = M2M_key_length;
        memcpy(&m2m_descriptor[m2m_descriptor_len], M2M_key, M2M_key_length);
        m2m_descriptor_len += M2M_key_length; 
    } 

    status = m2m_vtable.M2m_ChannelDevice_Configure(M2MCmChannel_handle, m2m_descriptor_len, m2m_descriptor);

    if(status != NSK2HDI_STATUS_OK)
    {
        NSK2HDI_DEBUG_PRINT("M2M_LoadKey:: M2m_ChannelDevice_Configure failed\n");
        (*failure_stage)++;
        /*
        *  Closing the opened devices
        */
        m2m_vtable.M2m_ChannelDevice_Close(M2MCmChannel_handle);
        return (NDS_STATUS)status;
    }

    NSK2HDI_DEBUG_PRINT("M2M_LoadKey:: M2m_ChannelDevice_Configure succeeded\n");

    if(useNsk) {

        status = NSKM_Lock (nskm_device_id, 
            NSKM_ACCESS_HIGHEST_PRIORITY,
            NSKM_DEFAULT_ACCESS_TIMEOUT,
            NotifyAccessTimeout,
            &lock_handle);

        if(status != NSK2HDI_STATUS_OK)
        {
            NSK2HDI_DEBUG_PRINT("M2M_LoadKey:: NSKM_Lock failed\n");
            /*
            *  Closing the opened devices
            */
            (*failure_stage)++;
            m2m_vtable.M2m_ChannelDevice_Close(M2MCmChannel_handle);
            return (NDS_STATUS)status;
        }

        NSK2HDI_DEBUG_PRINT("M2M_LoadKey:: NSKM_Lock succeeded\n");

        /*
        *  Loading the appropriate key
        */
        status = NSKM_ExecuteCommand(lock_handle, 0x68, DEFAULT_CONTROL_BLOCK, M2M_key_length, M2M_key, 4, output_data);

        if(status != NSK2HDI_STATUS_OK)
        {
            NSK2HDI_DEBUG_PRINT("M2M_LoadKey:: loadkte failed\n");
            /*
            *  Closing the opened devices
            */
            m2m_vtable.M2m_ChannelDevice_Close(M2MCmChannel_handle);

            status = NSKM_Unlock(lock_handle);
            (*failure_stage)++;
            return (NDS_STATUS)status;
        }

        NSK2HDI_DEBUG_PRINT("M2M_LoadKey:: loadkte command [%d] succeeded\n", 0x68);

        input_data[0x0000] = kteMode;
        memcpy(&input_data[0x0001], ExtendedVarId, 3);
        memcpy(&input_data[0x0004], switches, 12);

        /*
        *  FORCE_KTE
        */
        status = NSKM_ExecuteCommand(lock_handle, FORCE_KTE, DEFAULT_CONTROL_BLOCK, 16, input_data, 8, output_data);

        if(status != NSK2HDI_STATUS_OK)
        {
            NSK2HDI_DEBUG_PRINT("M2M_LoadKey:: forcekte failed\n");
            /*
            *  Closing the opened devices
            */
            m2m_vtable.M2m_ChannelDevice_Close(M2MCmChannel_handle);

            status = NSKM_Unlock(lock_handle);
            (*failure_stage)++;
            return (NDS_STATUS)status;
        }

        NSK2HDI_DEBUG_PRINT("M2M_LoadKey:: FORCE_KTE succeeded\n");

        status = m2m_vtable.M2m_ChannelDevice_NSKWriteM2MKey(M2MCmChannel_handle, m2m_descriptor_len, m2m_descriptor);

        if(status != NSK2HDI_STATUS_OK)
        {
            NSK2HDI_DEBUG_PRINT("M2M_LoadKey:: M2m_ChannelDevice_NSKWriteM2MKey failed\n");
            (*failure_stage)++;
            /*
            *  Closing the opened devices
            */
            m2m_vtable.M2m_ChannelDevice_Close(M2MCmChannel_handle);
            return (NDS_STATUS)status;
        }

        NSK2HDI_DEBUG_PRINT("M2M_LoadKey:: M2m_ChannelDevice_NSKWriteM2MKey succeeded\n");

        /*
        *  Unlock NSK Manager
        */
        status = NSKM_Unlock(lock_handle);

        if(status != NSK2HDI_STATUS_OK)
        {
            NSK2HDI_DEBUG_PRINT("M2M_LoadKey:: NSKM_Unlock failed\n");
            /*
            *  Closing the opened devices
            */
            (*failure_stage)++;
            m2m_vtable.M2m_ChannelDevice_Close(M2MCmChannel_handle);
            return (NDS_STATUS)status;
        }

        NSK2HDI_DEBUG_PRINT("M2M_LoadKey:: NSKM_Unlock succeeded\n");

    } else {

        status = m2m_vtable.M2m_ChannelDevice_WriteM2MKey(M2MCmChannel_handle, m2m_descriptor_len, m2m_descriptor);

        if(status != NSK2HDI_STATUS_OK)
        {
            NSK2HDI_DEBUG_PRINT("M2M_LoadKey:: M2m_ChannelDevice_WriteM2MKey failed\n");
            (*failure_stage)++;
            /*
            *  Closing the opened devices
            */
            m2m_vtable.M2m_ChannelDevice_Close(M2MCmChannel_handle);
            return (NDS_STATUS)status;
        }

        NSK2HDI_DEBUG_PRINT("M2M_LoadKey:: M2m_ChannelDevice_WriteM2MKey succeeded\n");
    }

    return status;
}

/***************************************************************************/
/* Function name	: M2M_CopyData                                         */
/* Description	    : Copy from test vector to buffer	                   */
/* Return type		: void                                                 */
/* Argument			: NDS_UBYTE src_vector - source vector index           */
/* Argument			: NDS_ULONG offset     - test vector offset            */
/* Argument			: NDS_UBYTE dst_vector - target vector index           */
/* Argument			: NDS_ULONG offset     - target vector offset          */
/* Argument			: NDS_ULONG block_size - size of buffer to copy        */
/***************************************************************************/
NSK2HDI_STATUS M2M_CopyData(NDS_UBYTE src_vector, NDS_ULONG offset, NDS_UBYTE dest_vector, NDS_ULONG dest_vector_offset, NDS_ULONG block_size)
{
    NSK2HDI_STATUS  status = NSK2HDI_STATUS_FAILED;

    if(dest_vector_offset + block_size <= sizeof(Vector[dest_vector])) {
        memcpy(&Vector[dest_vector][dest_vector_offset], &Vector[src_vector][offset], block_size);
        status = NSK2HDI_STATUS_OK;
    }

    return status;
}

/***************************************************************************/
/* Function name	: M2M_WriteData                                        */
/* Description	    : 	                                                   */
/* Return type		: NSK2HDI_STATUS                                       */
/* Argument			: NDS_UBYTE operation   - encrypt/decript              */
/* Argument			: NDS_UBYTE src_vector  -                              */
/* Argument			: NDS_UBYTE dest_vector -                              */
/* Argument			: NDS_ULONG offset      -                              */
/* Argument			: NDS_ULONG block_size  -                              */
/***************************************************************************/
#ifdef NSK2_RPC
NSK2HDI_STATUS M2M_WriteData(NDS_UBYTE operation, NDS_UBYTE src_vector, NDS_ULONG src_offset, NDS_UBYTE dest_vector, NDS_ULONG dest_offset, NDS_ULONG block_size)
{

    NSK2HDI_STATUS  status = NSK2HDI_STATUS_FAILED;
    NDS_UBYTE       desc[MAX_DESCRIPTOR_SIZE];
    int             i=0;

    desc[i++] = NSK2HDI_DMA_SRC_MEMORY_TYPE_DESC_TAG;
    desc[i++] = 1;
    desc[i++] = NSK2HDI_DMA_CONTIGUOUS_MEMORY_TYPE;
    /*
    desc[i++] = NSK2HDI_DMA_OPERATION_DESC_TAG;
    desc[i++] = 1;
    desc[i++] = operation;
    */
    desc[i++] = NSK2HDI_DMA_IV1_DESC_TAG;
    desc[i++] = M2M_IV_length;
    memcpy(&desc[i], M2M_IV, M2M_IV_length);  
    i+=M2M_IV_length;
    desc[i++] = NSK2HDI_DMA_IV2_DESC_TAG;
    desc[i++] = M2M_IV2_length;
    memcpy(&desc[i], M2M_IV2, M2M_IV2_length);
    i+=M2M_IV2_length;
   
printf("operation = %d , src_vector= %d ,src_offset = %d ,dest_vector=%d , dest_offset=%d ,block_size =%d  \n ",operation,src_vector, src_offset,dest_vector,dest_offset,block_size);
   
    {
        int b;
        NSK2HDI_DEBUG_PRINT("\nORIGINAL DATA AT ADDRESS %08x:\n",&Vector[src_vector][src_offset]);
        for ( b = 0; b < block_size; b++ )
        {
            NSK2HDI_DEBUG_PRINT("%02x",((unsigned char*)&Vector[src_vector][src_offset])[b]);
        }
        NSK2HDI_DEBUG_PRINT("\n\n");
    }
	
   
    status = m2m_vtable.Dma_Device_WriteData(DMA_handle, M2M_cookie, i, desc, block_size, &Vector[src_vector][src_offset], &Vector[dest_vector][dest_offset]);

    {
        int b;
        NSK2HDI_DEBUG_PRINT("\nDMA'd DATA AT ADDRESS %08x:\n",&Vector[dest_vector][dest_offset]);
        for ( b = 0; b < block_size; b++ )
        {
            NSK2HDI_DEBUG_PRINT("%02x",((unsigned char*)&Vector[dest_vector][dest_offset])[b]);
        }
        NSK2HDI_DEBUG_PRINT("\n\n");
    }

    return status;
}
#else
NSK2HDI_STATUS M2M_WriteData(NDS_UBYTE operation, NDS_UBYTE *src_vector, NDS_UBYTE *dest_vector, NDS_ULONG block_size)
{
    NSK2HDI_STATUS  status = NSK2HDI_STATUS_FAILED;
    NDS_UBYTE       desc[MAX_DESCRIPTOR_SIZE];
    int             i=0;

	printf("operation = %d , src_vector= %p ,dest_vector=%p , block_size =%ld  \n ",operation,src_vector, dest_vector,block_size);

    desc[i++] = NSK2HDI_DMA_SRC_MEMORY_TYPE_DESC_TAG;
    desc[i++] = 1;
    desc[i++] = NSK2HDI_DMA_CONTIGUOUS_MEMORY_TYPE;
    /*
    desc[i++] = NSK2HDI_DMA_OPERATION_DESC_TAG;
    desc[i++] = 1;
    desc[i++] = operation;
    */
    desc[i++] = NSK2HDI_DMA_IV1_DESC_TAG;
    desc[i++] = M2M_IV_length;
    memcpy(&desc[i], M2M_IV, M2M_IV_length);  
    i+=M2M_IV_length;
    desc[i++] = NSK2HDI_DMA_IV2_DESC_TAG;
    desc[i++] = M2M_IV2_length;
    memcpy(&desc[i], M2M_IV2, M2M_IV2_length);
    i+=M2M_IV2_length;

	status = m2m_vtable.Dma_Device_WriteData(DMA_handle, M2M_cookie, i, desc, block_size, src_vector , dest_vector);
	
    return status;

}



#endif

extern NSK2HDI_HANDLE nskm_nsk_handle;

NSK2HDI_STATUS M2M_Close()
{
    NSK2HDI_STATUS  status = NSK2HDI_STATUS_FAILED;

	status = m2m_vtable.Nsk_AcknowledgeKte(nskm_nsk_handle);

	status = m2m_vtable.M2m_ChannelDevice_Close(M2MCmChannel_handle);
	return (NDS_STATUS)status;
}


/***************************************************************************/
/* Function name	: M2M_ResetTestResults                                 */
/* Description	    : 	                                                   */
/* Return type		: void                                                 */
/* Argument			: void                                                 */
/***************************************************************************/
void M2M_ResetTestResults(void)
{
    memset(Vector[1], 0, sizeof(M2M_MAX_TEST_VECTOR_SIZE));
    memset(Vector[2], 0, sizeof(M2M_MAX_TEST_VECTOR_SIZE));
    memset(Vector[3], 0, sizeof(M2M_MAX_TEST_VECTOR_SIZE));
    memset(Vector[4], 0, sizeof(M2M_MAX_TEST_VECTOR_SIZE));
}

/***************************************************************************/
/* Function name	: M2M_GetTestResults                                   */
/* Description	    : 	                                                   */
/* Return type		: void                                                 */
/* Argument			: NDS_UBYTE *vector -                                  */
/***************************************************************************/
void M2M_GetTestResults(unsigned char *vector, unsigned char index, unsigned long offset, unsigned long size)
{
    memcpy(vector, &Vector[index][offset], size);
}
