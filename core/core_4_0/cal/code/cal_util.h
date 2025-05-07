#ifndef __CAL_UTIL__
#define __CAL_UTIL__

#define SET_CMDC_SERVICE_ID(dest_id,src_id) (dest_id=src_id)
#define SET_CMDC_SCHEDULE_STATUS(dest_status,src_status) (dest_status = src_status)
#define COPY_EVENT_MEM_BLOCK_LOG(dest_mem_block, src_mem_block) memcpy(dest_mem_block, src_mem_block, sizeof(MEMORY_OBJECT))
#define PRINT_ON_COND(X,Y) {if(X) {CAL_MSG (Y);}}
#define MIN(a,b) (a)<(b)?(a):(b)

STATUS CompareServiceRef(const SERVICE_REF *serv_ref1, const SERVICE_REF* serv_ref2);
int getNumberOfServices(void);

#endif
