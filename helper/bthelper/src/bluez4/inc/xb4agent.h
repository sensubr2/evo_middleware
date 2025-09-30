/*
  Copyright (c) 2016: Cisco Limited

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco Limited.
  Use of this material without an express licence from Cisco Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/
#ifndef _X_B4_AGENT_H_
#define _X_B4_AGENT_H_

#define XB4_AGENT_SERVICE_NAME      "org.bluez"
#define XB4_AGENT_INTERFACE         "org.bluez.Agent"
#define XB4_AGENT_OBJ_PATH_PREFIX   "/org/bluez/agent"

#define XB4_AGENT_METHOD_RELEASE                "Release"
#define XB4_AGENT_METHOD_REQUEST_PIN_CODE       "RequestPinCode"
#define XB4_AGENT_METHOD_REQUEST_PASS_KEY       "RequestPasskey"
#define XB4_AGENT_METHOD_DISPLAY_PASS_KEY       "DisplayPasskey"
#define XB4_AGENT_METHOD_DISPLAY_PIN_CODE       "DisplayPinCode"
#define XB4_AGENT_METHOD_REQUEST_CONFIRMATION   "RequestConfirmation"
#define XB4_AGENT_METHOD_AUTHORIZE              "Authorize"
#define XB4_AGENT_METHOD_CONFIRM_MODE_CHANGE    "ConfirmModeChange"
#define XB4_AGENT_METHOD_CANCEL                 "Cancel"

#define XB4_INVALID_AGENT_ID            (0)

typedef enum tag_xb4_agent_type
{
    XB4_AGENT_TYPE_ADAPTER,         /* Adapter wide Agent */
    XB4_AGENT_TYPE_PAIRING          /* Temprorary Agent to handle remote device pairing */

}XB4_AGENT_TYPE;


int32_t xb4_agent_start(void);

int32_t xb4_agent_add(XB4_ADAPTER *adapter, XB4_AGENT_TYPE type, uint32_t *agent_id);
int32_t xb4_agent_remove(uint32_t agent_id);
int32_t xb4_agent_get_obj_path(uint32_t agent_id, char *agent_path, int32_t len);
int32_t xb4_agent_stop(void);
int32_t xb4_agent_send_repsonse(uint32_t request_id, XBT_RESPONSE response);
int32_t xb4_agent_send_pincode(uint32_t request_id, char *pincode);
int32_t xb4_agent_send_passkey(uint32_t request_id, uint32_t passkey);
int32_t xb4_agent_get_remote_device(uint32_t request_id, XB4_DEVICE **device);
int32_t xb4_agent_device_paired(char *dev_path);

#endif /*!_X_B4_AGENT_H_*/

