#include <stdio.h>
#include <string.h>
#include "ndstypes.h"
#include "porting.h"
#include "nsk2hdi_bl.h"
#include "highhdi282.h"


#if 1
#define NSK2HDI_DEBUG_PRINT printf
#else
#define NSK2HDI_DEBUG_PRINT 
#endif

typedef struct BL_CAPABILITIES {

    NDS_UBYTE desc_tag;
    NDS_UBYTE descr_len;
    NDS_ULONG max_data_size;
    NDS_ULONG min_data_size;
    NDS_ULONG data_size_granularity;
    NDS_ULONG data_alignment;
}BL_CAPABILITIES;

#define BL_PROPERTIES_MAX_SIZE      1024
#define BL_MAX_INITIAL_VECTOR_SIZE  2048
#define BL_MAX_TEST_VECTOR_SIZE     34603008 /* 33 Mbytes */
#define BL_HASH_BLOCK_SIZE          64
#define MAX_DESCRIPTOR_SIZE         32
#define MAX_KEY_SIZE                16

static NDS_UBYTE    init_vector[BL_MAX_INITIAL_VECTOR_SIZE];
static NDS_ULONG    init_vector_size;
static NDS_UBYTE    bl_vector[BL_MAX_TEST_VECTOR_SIZE];
static NDS_UBYTE    *bl_vector_aligned;
NDS_ULONG bl_maxsize,bl_minsize;



/***************************************************************************/
/* Function name	: BL_SetTestVector                                     */
/* Description	    : 	                                                   */
/* Return type		: void                                                 */
/* Argument			: NDS_UBYTE *vector - test vector                      */
/* Argument			: NDS_ULONG v_size  - test vector size                 */
/***************************************************************************/
NSK2HDI_STATUS BL_SetTestVector(NDS_UBYTE *vector, NDS_ULONG vector_size)
{
    NSK2HDI_STATUS  status = NSK2HDI_STATUS_FAILED;

    if(vector_size <= sizeof(init_vector)) {
        memcpy(init_vector, vector, vector_size);
        init_vector_size = vector_size;
        status = NSK2HDI_STATUS_OK;
    }

    return status;
}

/***************************************************************************/
/* Function name	: BL_GetHashCapabilities                               */
/* Description	    : 	                                                   */
/* Return type		: NSK2HDI_STATUS                                       */
/* Argument			: NDS_UBYTE *prop                                      */
/***************************************************************************/
NSK2HDI_STATUS BL_GetHashCapabilities(NDS_ULONG *granularity, NDS_ULONG *alignment, NDS_ULONG *size, NDS_UBYTE *prop)
{
    NSK2HDI_STATUS      status = NSK2HDI_STATUS_FAILED;
    NDS_UBYTE           properties[BL_PROPERTIES_MAX_SIZE];
    NDS_ULONG           prop_size = 0, i = 0;
    BL_CAPABILITIES     *bl_cap;
    int                 x;

    status = NSK2HDI_BL_GetHashCapabilities(NSK2HDI_BL_ALL_DESCRIPTORS_REQUEST, &prop_size, NULL);

    *size = prop_size;

    if(status == NSK2HDI_STATUS_OK && prop_size)
    {
        status = NSK2HDI_BL_GetHashCapabilities(NSK2HDI_BL_ALL_DESCRIPTORS_REQUEST, &prop_size, properties);
    }

    if(status == NSK2HDI_STATUS_OK) {
    
        memcpy(prop, properties, prop_size);

        printf("NSK2HDI_BL_GetHashCapabilities output:\n");
        for(x=0; x<prop_size; x++) {
            
            printf("0x%02x ", properties[x] & 0xff);
        }
        printf("\n");

        while(i<prop_size) {

            switch(properties[i]) {

                case NSK2HDI_BL_ALGORITHM_DESC_TAG:
                    i+=2;
                    break;

                case NSK2HDI_BL_CAPABILITY_DESC_TAG:
                    bl_cap = (BL_CAPABILITIES*)properties;
#if 1
	{
	unsigned int i;
		
	printf("BL properties :(size = %d) \n", prop_size); 	
	for ( i= 0 ;i < prop_size ;i++ )
		printf (" 0x%02x",*(properties+i));
	printf("\n");
	}		
#endif
					
#if 1				
					bl_maxsize = *(NDS_ULONG *)( properties + 2  ) ;
					bl_minsize = *(NDS_ULONG *)( properties + 2 + 1*4 );
                    *alignment = *(NDS_ULONG *)( properties + 2 + 2*4 ) ;
                    *granularity = *(NDS_ULONG *)( properties + 2 + 3*4 );
#else
                    *alignment = bl_cap->data_alignment;
                    *granularity = bl_cap->data_size_granularity;
#endif

printf("bl_maxsize  = 0x%x bl_minsize 0x%x *alignment = 0x%x *granularity  0x%x sizeof(BL_CAPABILITIES)= %d \n",bl_maxsize ,bl_minsize,*alignment,*granularity,sizeof(BL_CAPABILITIES) );

                    i+=sizeof(BL_CAPABILITIES);
                    break;
            }
        }
    }
    printf("\n**************SIZE %d ALIGNMENT %d GRANULARITY %d *******************\n",*size,*alignment,*granularity);
    return status;
}

/***************************************************************************/
/* Function name	: BL_SetData                                           */
/* Description	    :                               	                   */
/* Return type		: NSK2HDI_STATUS                                       */
/* Argument			: NDS_ULONG size      -                                */
/* Argument			: NDS_ULONG alignment -                                */
/***************************************************************************/
NSK2HDI_STATUS BL_SetData(NDS_ULONG size, NDS_ULONG alignment)
{
    NSK2HDI_STATUS  status = NSK2HDI_STATUS_OK;
    NDS_ULONG       i, div, mod, offset;

    memset(bl_vector, 0, BL_MAX_TEST_VECTOR_SIZE);

printf ("size = %d alignment= %d \n",size,alignment);
#if 0 
mod = 0;
#else
    mod = (NDS_ULONG)bl_vector % alignment;
#endif
    offset = alignment - mod;

    bl_vector_aligned = bl_vector + offset;
    
    if(size <= init_vector_size) {

        memcpy(bl_vector_aligned, init_vector, size);
    
    } else { 
    
        div = size / init_vector_size;
        mod = size % init_vector_size;

        for(i=0; i<div; i++) {
     
            memcpy(&bl_vector_aligned[i*init_vector_size], init_vector, init_vector_size);
        }
        memcpy(&bl_vector_aligned[i*init_vector_size], init_vector, init_vector_size-mod);
    }
    
    return status;
}

/***************************************************************************/
/* Function name	: BL_SetAlgorithm                                      */
/* Description	    : 	                                                   */
/* Return type		: NSK2HDI_STATUS                                       */
/* Argument			: NDS_ULONG algorithm                                  */
/***************************************************************************/
NSK2HDI_STATUS BL_SetAlgorithm(NDS_UBYTE algorithm)
{

    NSK2HDI_STATUS  status = NSK2HDI_STATUS_FAILED;
    NDS_UBYTE       desc[3];

    desc[0] = NSK2HDI_BL_ALGORITHM_DESC_TAG;
    desc[1] = 1;
if ( algorithm == 3 )	
    desc[2] = 2 ;
else
    desc[2] = algorithm;
   
    status = NSK2HDI_BL_InitializeHashOperation(sizeof(desc), desc);

    return status;
}

/***************************************************************************/
/* Function name	: BL_RunTest                                           */
/* Description	    : 	                                                   */
/* Return type		: NSK2HDI_STATUS                                       */
/* Argument			: void                                                 */
/***************************************************************************/
NSK2HDI_STATUS BL_RunTest(NDS_ULONG block_size, NDS_ULONG granularity, NDS_UBYTE *results, NDS_ULONG *res_size)
{

    NSK2HDI_STATUS  status = NSK2HDI_STATUS_FAILED;
    NDS_ULONG       digest_size = 64, data_size, mod = 0;
    NDS_UBYTE       *data, digest[64];
	NDS_ULONG    offset;


	offset = 0 ;
	while ( block_size- offset > bl_maxsize ) {
		status = NSK2HDI_BL_PerformHashOperation(0x800000, &bl_vector_aligned[offset]);			
		offset += 0x800000;
	}	

	if (block_size- offset < bl_minsize )
		return NSK2HDI_STATUS_INVALID_REQUEST;


    mod = (block_size- offset) % BL_HASH_BLOCK_SIZE;
    data_size = (block_size- offset) - mod;

if ( mod != 0 ){
    status = NSK2HDI_BL_PerformHashOperation(data_size, bl_vector_aligned);
    
    if(status != NSK2HDI_STATUS_OK) {
        
    }
    
    status = NSK2HDI_BL_CompleteHashOperation(mod, &bl_vector_aligned[data_size], &digest_size, digest);
} else
    status = NSK2HDI_BL_CompleteHashOperation(data_size, bl_vector_aligned, &digest_size, digest);


    memcpy(results, digest, digest_size);
    *res_size = digest_size;

    return status;
}
