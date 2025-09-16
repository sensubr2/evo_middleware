
extern "C"
{
#include "x37_common.h"
#include "mor/x37_ctlg_proj.h"
#include "uplayer.h"

#include "cmediasessionmgr.hpp"

	#include "apicagen.h"
	#include "n3t009.h"

       // CA message base which is added to the original id from n3t009.h
       #define CA_EV_BASE                  0x8000

       // Unique payload sent to the verifier in order to get the
       // last msg payload from the verifier

       #define CA_LAST_PAYLOAD_HANDLE      (0xFFFFFFFF)
       #define CA_XTV_ENTITLEMENT_MASK     (0x80)

        unsigned char card_status_payload[] = {CARD_STATUS_DESCRIPTOR_TAG, 2, VIEWING_CARD, CARD_READY};
        unsigned char ca_module_cnfig_payload[] = {EXTENDED_CONFIG_INFO_DESCRIPTOR_TAG, 1, CA_XTV_ENTITLEMENT_MASK};

	NDS_STATUS  CaApi_GetCaEventPayloadLength (unsigned long event_id, unsigned long payload_handle,
                                           int *data_length)
	{
        if ((payload_handle == CA_LAST_PAYLOAD_HANDLE) && (event_id == (CA_EV_BASE + CA_EV_CARD_STATUS)))
        {
            *data_length = sizeof(card_status_payload);
        }
        else if ((payload_handle == CA_LAST_PAYLOAD_HANDLE) && (event_id == (CA_EV_BASE + CA_EV_CA_MODULE_CONFIG)))
        {
           *data_length = sizeof(ca_module_cnfig_payload);
        }
		return GCA_OK;

	}

	NDS_STATUS CaApi_GetCaEventPayload (unsigned long event_id, unsigned long payload_handle, int buf_size, int *data_length, unsigned char *data_buffer)
	{
        if ((payload_handle == CA_LAST_PAYLOAD_HANDLE) && (event_id == (CA_EV_BASE + CA_EV_CARD_STATUS)))
        {
            if (buf_size == sizeof(card_status_payload))
            {
                memcpy(data_buffer, card_status_payload, sizeof(card_status_payload));
                *data_length = sizeof(card_status_payload);
            }
        }
        else if ((payload_handle == CA_LAST_PAYLOAD_HANDLE) && (event_id == (CA_EV_BASE + CA_EV_CA_MODULE_CONFIG)))
        {
            if (buf_size == sizeof(ca_module_cnfig_payload))
            {
                memcpy(data_buffer, ca_module_cnfig_payload, sizeof(ca_module_cnfig_payload));
                *data_length = sizeof(ca_module_cnfig_payload);
            }
        }
        return GCA_OK;
    }
}
