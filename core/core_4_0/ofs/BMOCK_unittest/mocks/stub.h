#ifndef __STUB_H__
#define __STUB_H__


OS_STATUS OSQEasyPost (void *payload, UBYTE payload_size, OS_EVENT *pevent,
                    UBYTE source_id, UBYTE dest_id, ULONG msg_ev);

void *OSQPend(OS_EVENT *pevent, USHORT timeout, UBYTE *err);
void OSTimeDly(USHORT ticks);

DSM_STATUS DSMRequestDsmccObject(OBJ_TAG object_tag, UBYTE *object_name, UBYTE object_name_len);
DSM_STATUS DSMCancelDsmccObjectAcquisition(OBJ_TAG object_tag);      
DSM_STATUS DSMReadDsmccObject(OBJ_TAG object_tag, UBYTE *buffer, ULONG buffer_size);
DSM_STATUS DSMEnquireDsmccObjectVersion(UBYTE *object_name, UBYTE object_name_len, UBYTE *p_version);
DSM_STATUS DSMReadDsmccAtvefTriggerPayload(TAG tag, UBYTE *pld, UBYTE ptr_len);
DSM_STATUS DSMReadDsmccStartUrl(ULONG carousel_id, UBYTE *ptr, UBYTE ptr_len);
DSM_STATUS DSMGetObjectNameList(UBYTE *carousel_id_tag,
                                USHORT *no_of_objects,
                                OBJECT_REQUEST *object_request,
                                OBJ_NAME_LIST *obj_name_list,
                                BOOLEAN count_only_flag);

ULONG crc32(ULONG crc, const UBYTE *buf, ULONG len);
STATUS GetUtcNdsCurrentTime(NDS_TIME *nds_time);
STATUS DvbStrCpy(UBYTE *dest, const UBYTE *src);
STATUS DvbStrCmp(const UBYTE *string1, const UBYTE *string2, BOOLEAN *same);

/*********************************************************************************************/
/************************************* HDI Stubs ***********************************************/
/*********************************************************************************************/

STATUS HDIGetFlashFilingDescp( void **flash_descp_p);
STATUS HDIEraseSector(UBYTE *flash_data_p, ULONG authorisation);
STATUS HDIGetFlashAuthorisation(ULONG *authorisation_p);
STATUS HDIProgramFlash(UBYTE *flash_data_p, UBYTE *source_data_p, ULONG length, ULONG authorisation);

#endif /*__STUB_H__*/
