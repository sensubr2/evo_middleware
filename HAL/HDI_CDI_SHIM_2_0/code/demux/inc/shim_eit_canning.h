/*
CQ=>ULive02350009 - Adding support for EIT Canning in all components  CI_548
*/

#ifndef __SHIM_EIT_CANNING_H__
#define __SHIM_EIT_CANNING_H__




#define EIT_TASK     (0x7F)
#define EITCANNINGQ_SIZE        (100)
#define TABLEID_EITSC_FIRST     (0x50)
#define TABLEID_EITSC_LAST 		(0x6F)
#define TABLEID_EITPF_FIRST     (0x4E)
#define TABLEID_EITPF_LAST 		(0x4F)

#define TABLEID_TDT		(0x70)
#define TABLEID_TOT     (0x73)
#define MAX_EIT_SECTION_SIZE   (4096)

#define WRITE_EIT_SECTION	(0x01)
#define WRITE_TDT_SECTION	(0x02)
#define WRITE_TOT_SECTION	(0x04)


#ifndef NUMBER_OF_SERV
#define NUMBER_OF_SERV     (128)
#endif

#ifndef SECTIONS_TO_WRITE
#define SECTIONS_TO_WRITE (0x07)
#endif

#define SHIM_EIT_CANNING_TASK_PRIORITY       (168)
#define SHIM_EIT_CANNING_TASK_STACK_SIZE  (64*1024)
#define SHIM_EV_EIT_CANNING_VALID_SECTION (0xFF000001UL)
#define MAX_REQUEST_CANCEL_ACQUISITION	(250)

typedef struct pl_eit_canning_section
{
    TAG                request_tag;
    USHORT             event_qualifier;
	XCONNECTION        xconnection;
	UBYTE 			   table_id;
		USHORT 			   serv_id;
	USHORT             tsid;
	USHORT             onid;
	UBYTE 				section_acquisition_tag_index;
}PL_EIT_CANNING_SECTION;

void shim_create_eit_canning_task(void);
void EITCanningTask(void *data);
STATUS HandleCannedEITSection(PL_EIT_CANNING_SECTION* payload);
//void write_sections(UBYTE * buffer_data_p, USHORT section_length);
STATUS post_sections(PL_EIT_CANNING_SECTION * payload);

extern HDI_STATUS COREGetSectionBuffer (USHORT section_size,
                                        UBYTE  **buffer_data_ptr_p,
                                        TAG    *section_buffer_id_p);
extern HDI_STATUS COREFreeSectionBuffer (TAG section_buffer_id);
UBYTE SHIMGetFreeSlotForEITCanning(USHORT ev_qualifier);
STATUS GetSavedTimeForEITCanning(ULONG *time_info, USHORT *date);







#endif /* __SHIM_EIT_CANNING_H__ */







