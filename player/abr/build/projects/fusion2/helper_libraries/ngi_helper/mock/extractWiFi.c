/**
******************************************************************
* @file extractWiFi.c
*
* Copyright (c) NDS Limited 2010
*
* P R O P R I E T A R Y  & C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with NDS Limited.
* Use of this material without an express licence from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*
******************************************************************
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "extractOverview.h"
#include "extractDeviceInfo.h"
#include "extractWiFi.h"
#include "mock_ngi_overview.h"
#include "mock_ngi_print.h"
#include "libjson/cJSON.h"
#include "mocks_priv.h"
#include "nds/ngi_wifi.h"
#include "singleLinkList.h"
#include "ngi_mock_dynamic.h"


static cJSON *global_wifi_JSON;
singleLinkedList *gNGI_WiFi_InterfaceConfig_Head = NULL;
singleLinkedList *gNGI_WIFI_PowerState_Head = NULL;
singleLinkedList *gNGI_WIFI_APConfigure_Head = NULL;
singleLinkedList *gNGI_WIFI_Access_Control_Head = NULL;
singleLinkedList *gNGI_WIFI_ConnectionConfig_ex_Head = NULL;

typedef uint32_t(*get_NGIListFromString_t) (char *String);

void extractWifiEncrytion(cJSON * json1, NGIWifiEncryption * encr);
FUNC_RESULT compute_value_from_string(cJSON * json, uint32_t * value, get_NGIListFromString_t get_NGIListFromString);
cJSON *get_ElementFromArray2(cJSON * json1, char *indexString1, uint32_t indexValue1,char *indexString2, uint32_t indexValue2, char *responseString);
cJSON *get_ElementFromArray2Mac(cJSON * json1, char *indexString1, uint32_t indexValue1,
                                char *indexString2, unsigned char *indexValue2, char *responseString);
extern int MACAddrFromString(char *input, unsigned char hw_addr[],int hw_addr_len);
void extractWiFiWpsRegistrar(cJSON * json1, NGIWifiRegistrarInfo * registrarInfo);
void extractWiFiAP(cJSON * json2, NGIWifiAP * AP);
void extractWiFiAPInformation(cJSON * json2, NGIWifiAPInformation * APInfo);
void convertArrAsciiToInt(uint8_t * iArr, char *str, int length);
void extractWifiConnect(cJSON * json1, NGIWifiConnect * encr);
void extractWifiWPSConfig(cJSON * json1, NGIWifiAPWPSConfig * apWpsInfo);
void delete_WifiStructures(void);
void extractWiFiWpsInfo(cJSON * json1, NGIWifiWPSInfo * wpsInfo);

static void post_scan_request_event(NGIDevice *dev,char *eventStr);

/* To share the global json variable with  files    only necessary. */
cJSON *get_wifi_global_json(void)
{
  return global_wifi_JSON;
}

void set_wifi_global_json_null(void)
{
  global_wifi_JSON = NULL;
}

FUNC_RESULT compute_value_from_string(cJSON * json, uint32_t * value, get_NGIListFromString_t get_NGIListFromString)
{
  uint32_t noOfElements = 0, iIndex = 0;
  FUNC_RESULT result = RESULT_FAILURE;
  cJSON *json2 = NULL;
  *value = 0;

  if(json == NULL)
  {
    return result;
  }

  if(json->type != cJSON_Array)
  {
    return result;
  }

  noOfElements = cJSON_GetArraySize(json);

  for(iIndex = 0; iIndex < noOfElements; iIndex++)
  {
    json2 = cJSON_GetArrayItem(json, iIndex);
    *value = (*value) | get_NGIListFromString(json2->valuestring);
  }

  result = RESULT_SUCCESS;
  return result;

}

cJSON *get_ElementFromArray2(cJSON * json1, char *indexString1, uint32_t indexValue1,
                             char *indexString2, uint32_t indexValue2, char *responseString)
{
  cJSON *json2 = NULL, *json3 = NULL, *json4 = NULL;
  uint32_t numElements = 0, counter = 0;

  if(json1->type == cJSON_Array)
  {
    numElements = cJSON_GetArraySize(json1);
    if(numElements > 0)
    {
      for(counter = 0; counter < numElements; counter++)
      {
        json2 = cJSON_GetArrayItem(json1, counter);
        if(json2)
        {
          json3 = cJSON_GetObjectItem(json2, indexString1);
          if(json3)
          {
            json4 = cJSON_GetObjectItem(json2, indexString2);
            if((json3->valueint == indexValue1) && (json4) && (json4->valueint == indexValue2))
            {
              json4 = cJSON_GetObjectItem(json2, responseString);
              break;
            }
          }
        }
      }
    }
  }
  return json4;
}

cJSON *get_ElementFromArray2Mac(cJSON * json1, char *indexString1, uint32_t indexValue1,
                                char *indexString2, unsigned char *indexValue2, char *responseString)
{
  cJSON *json2 = NULL, *json3 = NULL, *json4 = NULL;
  uint32_t numElements = 0, counter = 0, counter2 = 0, notEqual = 0;
  NGIWifiMacAddress BSSID;

  if(json1->type == cJSON_Array)
  {
    numElements = cJSON_GetArraySize(json1);
    if(numElements > 0)
    {
      for(counter = 0; counter < numElements; counter++)
      {
        json2 = cJSON_GetArrayItem(json1, counter);
        if(json2)
        {
          json3 = cJSON_GetObjectItem(json2, indexString1);
          if((json3) && (json3->valueint == indexValue1))
          {
            json3 = cJSON_GetObjectItem(json2, indexString2);
            if(json3 != NULL)
            {
              if(0 == MACAddrFromString(json3->valuestring, BSSID, 6))
              {
                NGI_MOCKS_INFO(("MACAddrFromString is success. input = %s ADDR = %s\n", json3->valuestring, print_mac_address(BSSID)));
                for(counter2 = 0; counter2 < 6; counter2++)
                {
                  if(BSSID[counter2] != indexValue2[counter2])
                  {
                    notEqual = 1;
                    break;
                  }

                }
                if(notEqual == 0)
                {
                  json4 = cJSON_GetObjectItem(json2, responseString);
                  break;
                }
              }
              else
              {
                NGI_MOCKS_INFO(("\n MACAddrFromString is failed.."));
              }
            }
          }
        }
      }
    }
  }
  return json4;
}

void extractWifiEncrytion(cJSON * json1, NGIWifiEncryption * encr)
{
  cJSON *json2 = NULL;
  if((json1) && (encr))
  {

    json2 = cJSON_GetObjectItem(json1, "encryptionType");
    if(json2 != NULL)
    {
      encr->encryptionType = get_NGIWiFiEncryptionsListFromString(json2->valuestring);
    }
    json2 = cJSON_GetObjectItem(json1, "groupCiphers");
    if(json2 != NULL)
    {
      compute_value_from_string(json2, (uint32_t *) & (encr->groupCiphers), get_NGIWiFiCipherListFromString);
    }
    json2 = cJSON_GetObjectItem(json1, "pairwiseCiphers");
    if(json2 != NULL)
    {
      compute_value_from_string(json2, (uint32_t *) & (encr->pairwiseCiphers), get_NGIWiFiCipherListFromString);
    }
    json2 = cJSON_GetObjectItem(json1, "authenticationSuite");
    if(json2 != NULL)
    {
      encr->authenticationSuite = get_NGIWiFiAuthenticationSuiteListFromString(json2->valuestring);
    }

  }
}

void extractWiFiWpsRegistrar(cJSON * json1, NGIWifiRegistrarInfo * registrarInfo)
{
  cJSON *json2 = NULL;
  int counter = 0;
  if((json1) && (registrarInfo))
  {
    json2 = cJSON_GetObjectItem(json1, "wpsDevicePasswordType");
    if(json2 != NULL)
    {
      registrarInfo->wpsDevicePasswordType = get_NGIWiFiWpsDevicePasswordTypeListFromString(json2->valuestring);
    }

    json2 = cJSON_GetObjectItem(json1, "wpsConfigMethod");
    if(json2 != NULL)
    {
      compute_value_from_string(json2, (uint32_t *) & (registrarInfo->wpsConfigMethod), get_NGIWiFiWpsConfigMethodsListFromString);
    }
    /*Null out UUID */
    for(counter = 0; counter < NGI_WIFI_UUID_LENGTH; counter++)
    {
      registrarInfo->UUID[NGI_WIFI_UUID_LENGTH - counter - 1] = 0;
    }

    json2 = cJSON_GetObjectItem(json1, "isUUID");
    if(json2 != NULL)
    {
      registrarInfo->isUUID = json2->valueint;
      if(registrarInfo->isUUID == 1)
      {
        json2 = cJSON_GetObjectItem(json1, "UUID");
        if(json2)
        {
          // convert uuid string to array
          for(counter = 0; counter < NGI_WIFI_UUID_LENGTH; counter++)
          {
            registrarInfo->UUID[NGI_WIFI_UUID_LENGTH - counter - 1] = getDecFromString(&((json2->valuestring)[2 * counter]));
          }

        }

      }
    }
    json2 = cJSON_GetObjectItem(json1, "rfBands");
    if(json2 != NULL)
    {
      compute_value_from_string(json2, (uint32_t *) & (registrarInfo->rfBands), get_NGIWiFiFrequencyBandsListFromString);
    }

  }
}

void extractWiFiWpsInfo(cJSON * json1, NGIWifiWPSInfo * wpsInfo)
{
  cJSON *json2 = NULL;
  if((json1) && (wpsInfo))
  {
    json2 = cJSON_GetObjectItem(json1, "wpsState");
    if(json2 != NULL)
    {
      wpsInfo->wpsState = get_NGIWiFiWpsStateListFromString(json2->valuestring);
    }
    json2 = cJSON_GetObjectItem(json1, "isAPLocked");
    if(json2 != NULL)
    {
      wpsInfo->isAPLocked = json2->valueint;
    }
    json2 = cJSON_GetObjectItem(json1, "isRegistrarActive");
    if(json2 != NULL)
    {
      wpsInfo->isRegistrarActive = json2->valueint;
    }
    json2 = cJSON_GetObjectItem(json1, "wpsRegistrar");
    if(json2 != NULL)
    {
      extractWiFiWpsRegistrar(json2, &(wpsInfo->wpsRegistrar));
    }
  }
}

void extractWiFiAP(cJSON * json2, NGIWifiAP * AP)
{
  cJSON *json3 = NULL;
  int length = 0;
  if((json2) && (AP))
  {
    json3 = cJSON_GetObjectItem(json2, "BSSID");
    if(json3 != NULL)
    {
      if(0 == MACAddrFromString(json3->valuestring, AP->BSSID, 6))
      {
        NGI_MOCKS_INFO(("MACAddrFromString is success. input = %s ADDR = %s\n", json3->valuestring, print_mac_address(AP->BSSID)));
      }
      else
      {
        NGI_MOCKS_INFO(("\n MACAddrFromString is failed.."));
      }

    }
    memset(AP->SSID, '\0', NGI_WIFI_MAX_SSID_LENGTH);
    json3 = cJSON_GetObjectItem(json2, "SSID");
    if(json3 != NULL)
    {
      length = strlen(json3->valuestring);
      if(length > (NGI_WIFI_MAX_SSID_LENGTH - 1))
        length = NGI_WIFI_MAX_SSID_LENGTH - 1;
      strncpy((char *)AP->SSID, json3->valuestring, length);
    }
  }
}

void extractWiFiAPInformation(cJSON * json2, NGIWifiAPInformation * APInfo)
{
  cJSON *json4 = NULL, *json3 = NULL;
  int counter = 0, arraySize = 0;
  if((json2) && (APInfo))
  {
    json3 = cJSON_GetObjectItem(json2, "primaryChannel");
    if(json3 != NULL)
    {
      APInfo->primaryChannel = json3->valueint;
    }
    json3 = cJSON_GetObjectItem(json2, "standards");
    if(json3 != NULL)
    {
      compute_value_from_string(json3, (uint32_t *) & (APInfo->standards), get_NGIWiFiStandardsListFromString);
    }
    json3 = cJSON_GetObjectItem(json2, "operatingMode");
    if(json3 != NULL)
    {
      APInfo->operatingMode = get_NGIWiFiOperatingModesListFromString(json3->valuestring);
    }
    json3 = cJSON_GetObjectItem(json2, "rxSignalLevel");
    if(json3 != NULL)
    {
      APInfo->rxSignalLevel = json3->valueint;
    }
    json3 = cJSON_GetObjectItem(json2, "encryptions");
    if(json3 != NULL)
    {
      arraySize = cJSON_GetArraySize(json3);
      if(arraySize > NGI_WIFI_MAX_NUM_ENCRYPTIONS)
        arraySize = NGI_WIFI_MAX_NUM_ENCRYPTIONS;
      for(counter = 0; counter < arraySize; counter++)
      {
        json4 = cJSON_GetArrayItem(json3, counter);
        extractWifiEncrytion(json4, &((APInfo->encryptions)[counter]));
      }
      for(counter = arraySize; counter < NGI_WIFI_MAX_NUM_ENCRYPTIONS; counter++)
      {
        (APInfo->encryptions)[counter].encryptionType = NGI_WIFI_ENCRYPTION_UNDEF;
        (APInfo->encryptions)[counter].groupCiphers = NGI_WIFI_CIPHER_SUITE_NONE;
        (APInfo->encryptions)[counter].pairwiseCiphers = NGI_WIFI_CIPHER_SUITE_NONE;
        (APInfo->encryptions)[counter].authenticationSuite = NGI_WIFI_AUTHENTICATION_SUITE_NONE;
      }

    }
    json3 = cJSON_GetObjectItem(json2, "hasWpsInfo");
    if(json3 != NULL)
    {
      APInfo->hasWpsInfo = json3->valueint;
      if(APInfo->hasWpsInfo == 1)
      {
        json3 = cJSON_GetObjectItem(json2, "wpsInfo");
        if(json3)
          extractWiFiWpsInfo(json3, &(APInfo->wpsInfo));
      }

    }
    json3 = cJSON_GetObjectItem(json2, "regulatoryDomain");
    if(json3 != NULL)
    {
      memset(APInfo->regulatoryDomain, '\0', 4);
      if(json3->valuestring != NULL)
        memcpy(APInfo->regulatoryDomain, json3->valuestring, 3);
    }

  }

}

void convertArrAsciiToInt(uint8_t * iArr, char *str, int length)
{
  uint16_t counter = 0;
  memset(iArr, 0, length);
  for(counter = 0; counter < length; counter++)
  {
    iArr[counter] = getDecFromString(&str[2 * counter]);
  }
}

void extractWifiConnect(cJSON * json1, NGIWifiConnect * encr)
{
  cJSON *json2 = NULL, *json3 = NULL, *json4 = NULL,*json5 = NULL;
  int counter = 0;

  json2 = cJSON_GetObjectItem(json1, "encryptionType");

  if(json2 != NULL)
  {
    encr->encryptionType = get_NGIWiFiEncryptionsListFromString(json2->valuestring);
    switch (encr->encryptionType)
    {
    case NGI_WIFI_ENCRYPTION_WEP64:
      json3 = cJSON_GetObjectItem(json1, "WEP64");
      if(json3)
      {
        json4 = cJSON_GetObjectItem(json3, "auth_alg");
        if(json4)
        {
          encr->u.WEP64.authAlg = get_NGIWiFiAuthenticationAlgListFromString(json4->valuestring);
        }
        json4 = cJSON_GetObjectItem(json3, "defaultKeyIndex");
        if(json4)
        {
          encr->u.WEP64.defaultKeyIndex = json4->valueint;
        }
        json4 = cJSON_GetObjectItem(json3, "isAscii");
        if(json4)
        {
          for(counter = 0; counter < cJSON_GetArraySize(json4); counter++)
          {
            json5 = cJSON_GetArrayItem(json4, counter);
            if(json5)
              encr->u.WEP64.isAscii[counter] = json5->valueint;
          }
          for(counter = cJSON_GetArraySize(json4); counter < NGI_WIFI_MAX_NUM_WEP_KEYS; counter++)
          {
            encr->u.WEP64.isAscii[counter] = 0;
          }
	}
        json4 = cJSON_GetObjectItem(json3, "key");
        if(json4)
        {
          for(counter = 0; counter < cJSON_GetArraySize(json4); counter++)
          {
            json3 = cJSON_GetArrayItem(json4, counter);
            if(json3)
	    {
	      if(encr->u.WEP64.isAscii[counter])
              	memcpy((uint8_t *) (&(encr->u.WEP64.key[counter])), json3->valuestring, NGI_WIFI_WEP64_KEY_LENGTH);
	      else 
              	convertArrAsciiToInt((uint8_t *) (&(encr->u.WEP64.key[counter])), json3->valuestring, NGI_WIFI_WEP64_KEY_LENGTH);
	    }
          }
          for(counter = cJSON_GetArraySize(json4); counter < NGI_WIFI_MAX_NUM_WEP_KEYS; counter++)
          {
            memset(&(encr->u.WEP64.key[counter]), 0, sizeof(NGIWifiWEP64Key));
          }
        }
      }
      break;
    case NGI_WIFI_ENCRYPTION_WEP128:
      json3 = cJSON_GetObjectItem(json1, "WEP128");
      if(json3)
      {
        json4 = cJSON_GetObjectItem(json3, "auth_alg");
        if(json4)
        {
          encr->u.WEP128.authAlg = get_NGIWiFiAuthenticationAlgListFromString(json4->valuestring);
        }
        json4 = cJSON_GetObjectItem(json3, "defaultKeyIndex");
        if(json4)
        {
          encr->u.WEP128.defaultKeyIndex = json4->valueint;
        }
        json4 = cJSON_GetObjectItem(json3, "isAscii");
        if(json4)
        {
          for(counter = 0; counter < cJSON_GetArraySize(json4); counter++)
          {
            json5 = cJSON_GetArrayItem(json4, counter);
            if(json5)
              encr->u.WEP128.isAscii[counter] = json5->valueint;
          }
          for(counter = cJSON_GetArraySize(json4); counter < NGI_WIFI_MAX_NUM_WEP_KEYS; counter++)
          {
            encr->u.WEP128.isAscii[counter] = 0;
          }
	}
        json4 = cJSON_GetObjectItem(json3, "key");
        if(json4)
        {
          for(counter = 0; counter < cJSON_GetArraySize(json4); counter++)
          {
            json3 = cJSON_GetArrayItem(json4, counter);
            if(json3)
	    {
	      if(encr->u.WEP128.isAscii[counter])
              	memcpy((uint8_t *) (&(encr->u.WEP128.key[counter])), json3->valuestring, NGI_WIFI_WEP128_KEY_LENGTH);
	      else 
              convertArrAsciiToInt((uint8_t *) (&(encr->u.WEP128.key[counter])), json3->valuestring, NGI_WIFI_WEP128_KEY_LENGTH);
	    }
          }
          for(counter = cJSON_GetArraySize(json4); counter < NGI_WIFI_MAX_NUM_WEP_KEYS; counter++)
          {
            memset(&(encr->u.WEP128.key[counter]), 0, sizeof(NGIWifiWEP128Key));
          }
        }

      }
      break;
    case NGI_WIFI_ENCRYPTION_WPA:
    case NGI_WIFI_ENCRYPTION_WPA2:
      json3 = cJSON_GetObjectItem(json1, "WPA");
      if(json3)
      {
        json4 = cJSON_GetObjectItem(json3, "isAscii");
        if(json4)
        {
          encr->u.WPA.isAscii = json4->valueint;
          if(encr->u.WPA.isAscii)
          {                     /*Need to decode passphrase */
            json4 = cJSON_GetObjectItem(json3, "passphrase");
            if(json4)
            {
              json3 = cJSON_GetObjectItem(json4, "length");
              if(json3)
              {
                encr->u.WPA.u.passphrase.length = json3->valueint;
                json3 = cJSON_GetObjectItem(json4, "key");
                if(json3)
                {
                  int str_len = 0;
                  memset(encr->u.WPA.u.passphrase.key, '\0', NGI_WIFI_WPA_ASCII_KEY_LENGTH);
                  str_len = strlen(json3->valuestring);
                  if(str_len > NGI_WIFI_WPA_ASCII_KEY_LENGTH)
                  {
                    str_len = NGI_WIFI_WPA_ASCII_KEY_LENGTH;
                  }
                  strncpy((char *)(encr->u.WPA.u.passphrase.key), json3->valuestring, str_len);
                }
              }
            }
          }
          else
          {
            json4 = cJSON_GetObjectItem(json3, "PSK");
            if(json4)
            {
              memset(encr->u.WPA.u.PSK, 0, sizeof(NGIWifiWPAKey));
              convertArrAsciiToInt((uint8_t *) (encr->u.WPA.u.PSK), json4->valuestring, (strlen(json4->valuestring) / 2));
            }

          }

        }

      }

      break;

    }
  }
}

void extractWifiWPSConfig(cJSON * json1, NGIWifiAPWPSConfig * apWpsInfo)
{
  cJSON *json2 = NULL, *json3 = NULL,*json4=NULL;
  int length = 0, counter = 0;
  if(json1 && apWpsInfo)
  {
    json2 = cJSON_GetObjectItem(json1, "wpsConfigMethods");
    if(json2)
      compute_value_from_string(json2, &(apWpsInfo->wpsConfigMethods), get_NGIWiFiWpsConfigMethodsListFromString);

    json2 = cJSON_GetObjectItem(json1, "wpsState");
    if(json2)
      apWpsInfo->wpsState = get_NGIWiFiWpsStateListFromString(json2->valuestring);

    json2 = cJSON_GetObjectItem(json1, "isAPLocked");
    if(json2)
      apWpsInfo->isAPLocked = json2->valueint;

    json2 = cJSON_GetObjectItem(json1, "UUID");

    memset(apWpsInfo->UUID, 0, sizeof(uint8_t) * NGI_WIFI_UUID_LENGTH);

    if(json2)
    {
      for(counter = 0; counter < NGI_WIFI_UUID_LENGTH; counter++)
      {
        apWpsInfo->UUID[NGI_WIFI_UUID_LENGTH - counter - 1] = getDecFromString(&((json2->valuestring)[2 * counter]));
      }
    }

    json2 = cJSON_GetObjectItem(json1, "deviceName");
    if(json2)
    {
      length = strlen(json2->valuestring);
      if(length > 31)
        length = 31;
      memset(apWpsInfo->deviceName, '\0', 32);
      strncpy((char *)(apWpsInfo->deviceName), json2->valuestring, 31);
    }
    json2 = cJSON_GetObjectItem(json1, "apPin");
    memset(apWpsInfo->apPin,0,sizeof(NGIWifiDevicePwd));	
    if(json2)
    {
      json4 = cJSON_GetObjectItem(json1, "apPinLength");
      if(json4 && (json4->valueint <= 8))	  
	{
             length = json4->valueint;
             apWpsInfo->apPinLength = length;
	      for(counter = 0; counter < length; counter++)
	      {
	        json3 = cJSON_GetArrayItem(json2, counter);
	        if(json3)
	        {
	          apWpsInfo->apPin[counter] = json3->valueint & 0xFF;
	        }
	      }
	  }	  
     }
  }
}



static void post_scan_request_event(NGIDevice *dev,char *eventStr)
{
  uint32_t event;
  NGITime delay;
  NGI_DEVICE_STATE_T *device_state = NULL;

  NGI_MOCKS_INFO(("Events to be posted by default for scan_request_event:%s",eventStr));

  event  = get_NGIWifiEventsListFromString(eventStr);
  if(event == 0)
  {
     NGI_MOCKS_ERROR(("Improper Event Specified in ngi_wifi.json. Event will not be posted"));
     return;
  }

  device_state = get_device_from_list_by_value(*dev);

  delay = device_state->wifi_settings.wifiCapabilites.estimatedScanTime;

  if(mock_ngi_generate_event(dev,NGI_SERVICE_WIFI_CONFIGURATION,2,&event,delay) == NGI_STATUS_OK)
  {
	NGI_MOCKS_INFO(("Event:%s successfully posted.Should be reported in :%d seconds",eventStr,delay));
  }
}

void updateEncryptionFromConnKey(uint8_t encryptionType,NGIWifiEncryption *encryption)
{

	    switch(encryptionType)
	    {
		case NGI_WIFI_ENCRYPTION_NONE:
			encryption->encryptionType = NGI_WIFI_ENCRYPTION_NONE;
			encryption->groupCiphers = NGI_WIFI_CIPHER_SUITE_NONE;
			encryption->pairwiseCiphers = NGI_WIFI_CIPHER_SUITE_NONE;
			encryption->authenticationSuite = NGI_WIFI_AUTHENTICATION_SUITE_NONE;
		break;
		case NGI_WIFI_ENCRYPTION_WEP64:
			encryption->encryptionType = NGI_WIFI_ENCRYPTION_WEP64;
			encryption->groupCiphers = NGI_WIFI_CIPHER_SUITE_NONE;
			encryption->pairwiseCiphers = NGI_WIFI_CIPHER_SUITE_NONE;
			encryption->authenticationSuite = NGI_WIFI_AUTHENTICATION_SUITE_NONE;
		break;
		case NGI_WIFI_ENCRYPTION_WEP128:
			encryption->encryptionType = NGI_WIFI_ENCRYPTION_WEP128;
			encryption->groupCiphers = NGI_WIFI_CIPHER_SUITE_NONE;
			encryption->pairwiseCiphers = NGI_WIFI_CIPHER_SUITE_NONE;
			encryption->authenticationSuite = NGI_WIFI_AUTHENTICATION_SUITE_NONE; 
		break;
		case NGI_WIFI_ENCRYPTION_WPA:
			encryption->encryptionType = NGI_WIFI_ENCRYPTION_WPA;
			encryption->groupCiphers = NGI_WIFI_CIPHER_SUITE_TKIP;
			encryption->pairwiseCiphers = NGI_WIFI_CIPHER_SUITE_TKIP;
			encryption->authenticationSuite = NGI_WIFI_AUTHENTICATION_SUITE_PSK;
		break;
		case NGI_WIFI_ENCRYPTION_WPA2:
			encryption->encryptionType = NGI_WIFI_ENCRYPTION_WPA2;
			encryption->groupCiphers = NGI_WIFI_CIPHER_SUITE_TKIP;
			encryption->pairwiseCiphers = NGI_WIFI_CIPHER_SUITE_CCMP;
			encryption->authenticationSuite = NGI_WIFI_AUTHENTICATION_SUITE_PSK;
		break;
		case NGI_WIFI_ENCRYPTION_UNDEF:
			memset(encryption,0,sizeof(NGIWifiEncryption));
			encryption->encryptionType = NGI_WIFI_ENCRYPTION_UNDEF;
		break;
		case NGI_WIFI_ENCRYPTION_UNSUPPORTED:
			memset(encryption,0,sizeof(NGIWifiEncryption));
			encryption->encryptionType = NGI_WIFI_ENCRYPTION_UNSUPPORTED;
		break;
		default:
			memset(encryption,0,sizeof(NGIWifiEncryption));
	    }
}

/*This function extracts the json value from the wifi file*/
NGI_STATUS get_wifi_config(char *api, ngi_wifi_request_t * wifi_request, ngi_wifi_response_t * wifi_response)
{
  int counter = 0;
  cJSON *json1 = NULL, *json2 = NULL, *json3 = NULL, *json4 = NULL;
  NGI_STATUS status = NGI_STATUS_FAILURE;

  NGI_MOCKS_ENTER();

  status = parseJSONFile(NGI_WIFI_FILE, &global_wifi_JSON);
  if(status != NGI_STATUS_OK)
  {
    NGI_MOCKS_ERROR(("Invalid:%s JSON File", NGI_WIFI_FILE));
    NGI_MOCKS_EXIT(status);
    return status;
  }
  status = NGI_STATUS_FAILURE;
  if(!strcmp(api, "ngi_wifi_get_capabilities"))
  {
    json1 = cJSON_GetObjectItem(global_wifi_JSON, "ngi_wifi_get_capabilities");
    if(json1 != NULL)
    {
      status = get_NGIStatus(json1);
      if(status == NGI_STATUS_OK)
      {
        json2 = get_ElementFromValue(json1, "capabilities");
        if(json2 != NULL)
        {
          json3 = get_ElementFromArray(json2, "dev", wifi_request->get_capabilities_request.device.handle, "capabilites");
          if(json3 != NULL)
          {
            json2 = cJSON_GetObjectItem(json3, "wifiStandards");
            if(json2)
            {
              compute_value_from_string(json2, (uint32_t *) & (wifi_response->get_capabilities_response.capabilities.wifiStandards),
                                        get_NGIWiFiStandardsListFromString);
            }
            json2 = cJSON_GetObjectItem(json3, "operatingModes");
            if(json2)
            {
              compute_value_from_string(json2, (uint32_t *) & (wifi_response->get_capabilities_response.capabilities.operatingModes),
                                        get_NGIWiFiOperatingModesListFromString);

            }
            json2 = cJSON_GetObjectItem(json3, "encryptionTypes");
            if(json2)
            {
              compute_value_from_string(json2, (uint32_t *) & (wifi_response->get_capabilities_response.capabilities.encryptionTypes),
                                        get_NGIWiFiEncryptionsListFromString);
            }
            json2 = cJSON_GetObjectItem(json3, "frequencyBands");
            if(json2)
            {
              compute_value_from_string(json2, (uint32_t *) & (wifi_response->get_capabilities_response.capabilities.frequencyBands),
                                        get_NGIWiFiFrequencyBandsListFromString);

            }
            json2 = cJSON_GetObjectItem(json3, "wpsConfigMethods");
            if(json2)
            {
              compute_value_from_string(json2, (uint32_t *) & (wifi_response->get_capabilities_response.capabilities.wpsConfigMethods),
                                        get_NGIWiFiWpsConfigMethodsListFromString);

            }
            json2 = cJSON_GetObjectItem(json3, "features");
            if(json2)
            {
              compute_value_from_string(json2, (uint32_t *) & (wifi_response->get_capabilities_response.capabilities.features),
                                        get_NGIWiFiFeaturesListFromString);

            }
            json2 = cJSON_GetObjectItem(json3, "numWEP64KeysSupported");
            if(json2)
            {
              wifi_response->get_capabilities_response.capabilities.numWEP64KeysSupported = json2->valueint;
            }
            json2 = cJSON_GetObjectItem(json3, "numWEP128KeysSupported");
            if(json2)
            {
              wifi_response->get_capabilities_response.capabilities.numWEP128KeysSupported = json2->valueint;
            }
            json2 = cJSON_GetObjectItem(json3, "UUID");
            if((wifi_response->get_capabilities_response.capabilities.features & NGI_WIFI_FEATURE_UUID_AVAILABLE)  && json2)
            {
              // convert uuid string to array
              for(counter = 0; counter < NGI_WIFI_UUID_LENGTH; counter++)
              {
                wifi_response->get_capabilities_response.capabilities.UUID[NGI_WIFI_UUID_LENGTH - counter - 1] =
                    getDecFromString(&((json2->valuestring)[2 * counter]));
              }
            }
	     else
	     {
		  memset(wifi_response->get_capabilities_response.capabilities.UUID,0,NGI_WIFI_UUID_LENGTH);
#ifdef NGI_MOCKS_DEBUG
            if (!(wifi_response->get_capabilities_response.capabilities.features & NGI_WIFI_FEATURE_UUID_AVAILABLE))
				NGI_MOCKS_INFO(("UUID Bit Not Set"));
#endif
	     }
            json2 = cJSON_GetObjectItem(json3, "estimatedConnectTime");
            if((wifi_response->get_capabilities_response.capabilities.features & NGI_WIFI_FEATURE_ESTIMATED_CONNECT_TIME) && json2)
            {
              wifi_response->get_capabilities_response.capabilities.estimatedConnectTime = json2->valueint;
            }
	     else
            {
               wifi_response->get_capabilities_response.capabilities.estimatedConnectTime = 0;
#ifdef NGI_MOCKS_DEBUG
		if (!(wifi_response->get_capabilities_response.capabilities.features & NGI_WIFI_FEATURE_ESTIMATED_CONNECT_TIME))
			NGI_MOCKS_INFO(("Estimated Connect Time Bit not Set"));
#endif
	     }	
            json2 = cJSON_GetObjectItem(json3, "estimatedScanTime");
            if((wifi_response->get_capabilities_response.capabilities.features & NGI_WIFI_FEATURE_ESTIMATED_SCAN_TIME) && json2)
            {
              wifi_response->get_capabilities_response.capabilities.estimatedScanTime = json2->valueint;
            }
	     else
	     {
               wifi_response->get_capabilities_response.capabilities.estimatedScanTime = 0;
#ifdef NGI_MOCKS_DEBUG
		if (!(wifi_response->get_capabilities_response.capabilities.features & NGI_WIFI_FEATURE_ESTIMATED_SCAN_TIME))
			NGI_MOCKS_INFO(("Estimated Scan Time Bit not Set"));
#endif

	     }
          }
        }
      }
    }
    else
    {
      NGI_MOCKS_ERROR(("Improper WiFi File"));
    }
  }
  else if(!strcmp(api, "ngi_wifi_interface_configure"))
  {
    json1 = cJSON_GetObjectItem(global_wifi_JSON, "ngi_wifi_interface_configure");
    if(json1 != NULL)
    {
      status = get_NGIStatus(json1);
      if(status == NGI_STATUS_OK)
      {
        ngi_wifi_interface_configure_request_t *interfaceConfigReq = NULL;
        int ret = 0;

        interfaceConfigReq = (ngi_wifi_interface_configure_request_t *) malloc(sizeof(ngi_wifi_interface_configure_request_t));
        if(interfaceConfigReq == NULL)
        {
          status = NGI_STATUS_NO_MEMORY;
        }
        else
        {
          interfaceConfigReq->dev.handle = wifi_request->interface_configure_request.dev.handle;
          interfaceConfigReq->interfaceConfig.operatingMode = wifi_request->interface_configure_request.interfaceConfig.operatingMode;
          memset(interfaceConfigReq->interfaceConfig.regulatoryDomain, '\0', 4);
          if(wifi_request->interface_configure_request.interfaceConfig.regulatoryDomain != NULL)
            memcpy(interfaceConfigReq->interfaceConfig.regulatoryDomain,
                   wifi_request->interface_configure_request.interfaceConfig.regulatoryDomain, 3);
          add_element_to_list(interfaceConfigReq, gNGI_WiFi_InterfaceConfig_Head, ret);
          if(ret == -1)
          {
            status = NGI_STATUS_FAILURE;
          }
        }
      }
    }
    else
    {
      NGI_MOCKS_ERROR(("Improper wifi File"));
    }
  }
  else if(!strcmp(api, "ngi_wifi_interface_get_config"))
  {
    json1 = cJSON_GetObjectItem(global_wifi_JSON, "ngi_wifi_interface_get_config");
    if(json1 != NULL)
    {
      status = get_NGIStatus(json1);
      if(status == NGI_STATUS_OK)
      {
        ngi_wifi_interface_configure_request_t *interfaceConfigList = NULL;

        get_element_from_list_by_value(wifi_request->get_config_request.dev.handle,
                                       gNGI_WiFi_InterfaceConfig_Head, ngi_wifi_interface_configure_request_t, interfaceConfigList,
                                       dev.handle);
        if(interfaceConfigList != NULL)
        {
          wifi_response->get_config_response.interfaceConfig.operatingMode = interfaceConfigList->interfaceConfig.operatingMode;
          memset(wifi_response->get_config_response.interfaceConfig.regulatoryDomain, '\0', 4);
          if(interfaceConfigList->interfaceConfig.regulatoryDomain != NULL)
          {
            memcpy(wifi_response->get_config_response.interfaceConfig.regulatoryDomain,
                   interfaceConfigList->interfaceConfig.regulatoryDomain, 3);
            wifi_response->get_config_response.interfaceConfig.regulatoryDomain[3] = '\0';
          }
        }
        else
        {
          json2 = get_ElementFromValue(json1, "interfaceConfigs");
          if(json2 != NULL)
          {
            json3 = get_ElementFromArray(json2, "dev", wifi_request->get_config_request.dev.handle, "interfaceConfig");
            if(json3 != NULL)
            {
              json2 = cJSON_GetObjectItem(json3, "operatingMode");
              if(json2)
              {
                wifi_response->get_config_response.interfaceConfig.operatingMode =
                    get_NGIWiFiOperatingModesListFromString(json2->valuestring);
              }
              json2 = cJSON_GetObjectItem(json3, "regulatoryDomain");
              if(json2)
              {
                /*Treat these values as default values. Store it in list and update when configure is called */
                memset(wifi_response->get_config_response.interfaceConfig.regulatoryDomain, '\0', 4);
                if(json2->valuestring != NULL)
                {
                  memcpy(wifi_response->get_config_response.interfaceConfig.regulatoryDomain, json2->valuestring, 3);
                  wifi_response->get_config_response.interfaceConfig.regulatoryDomain[3] = '\0';
                }
              }
            }
          }
        }
      }
    }
    else
    {
      NGI_MOCKS_ERROR(("Improper wifi File"));
    }
  }
  else if(!strcmp(api, "ngi_wifi_reset_default_settings"))
  {
    json1 = cJSON_GetObjectItem(global_wifi_JSON, "ngi_wifi_reset_default_settings");
    if(json1 != NULL)
    {
      status = get_NGIStatus(json1);
      if(status == NGI_STATUS_OK)
      {
        ngi_wifi_set_connection_config_ex_request_t *setConnReqEx = NULL;
        ngi_wifi_interface_configure_request_t *interfaceConfigList = NULL;

        /*These structure will only exists if it has been configured. So delete this variable, so that it return the default values next time */
        get_element_from_list_by_value(wifi_request->reset_default_settings_request.dev.handle,
                                       gNGI_WIFI_ConnectionConfig_ex_Head, ngi_wifi_set_connection_config_ex_request_t, setConnReqEx, dev.handle);
	if(setConnReqEx != NULL)
	{
       	  remove_element_from_list_by_value(wifi_request->reset_default_settings_request.dev.handle,
                                       gNGI_WIFI_ConnectionConfig_ex_Head, ngi_wifi_set_connection_config_ex_request_t, setConnReqEx, dev.handle);
	
	}

        get_element_from_list_by_value(wifi_request->reset_default_settings_request.dev.handle,
                                       gNGI_WiFi_InterfaceConfig_Head, ngi_wifi_interface_configure_request_t, interfaceConfigList,dev.handle);
        if(interfaceConfigList != NULL)
        {
          remove_element_from_list_by_value(wifi_request->reset_default_settings_request.dev.handle,
                                            gNGI_WiFi_InterfaceConfig_Head, ngi_wifi_interface_configure_request_t, interfaceConfigList,dev.handle);
        }
      }
    }
    else
    {
      NGI_MOCKS_ERROR(("Improper wifi File"));
    }
  }
  /*Events api  4 skipped for now */
  else if(!strcmp(api, "ngi_wifi_open_event_queue"))
  {

    json1 = cJSON_GetObjectItem(global_wifi_JSON, "ngi_wifi_open_event_queue");
    if(json1 != NULL)

    {
      status = get_NGIStatus(json1);
      if(status == NGI_STATUS_OK)
      {

      }
    }
    else
    {
      NGI_MOCKS_ERROR(("Improper wifi File"));
    }
  }
  else if(!strcmp(api, "ngi_wifi_close_event_queue"))
  {

    json1 = cJSON_GetObjectItem(global_wifi_JSON, "ngi_wifi_close_event_queue");
    if(json1 != NULL)
    {
      status = get_NGIStatus(json1);
    }
    else
    {
      NGI_MOCKS_ERROR(("Improper wifi File"));
    }
  }
  else if(!strcmp(api, "ngi_wifi_subscribe_events"))
  {
    json1 = cJSON_GetObjectItem(global_wifi_JSON, "ngi_wifi_interface_get_config");
    if(json1 != NULL)
    {
      status = get_NGIStatus(json1);
    }
    else
    {
      NGI_MOCKS_ERROR(("Improper wifi File"));
    }
  }
  else if(!strcmp(api, "ngi_wifi_get_event"))
  {

    json1 = cJSON_GetObjectItem(global_wifi_JSON, "ngi_wifi_get_event");
    if(json1 != NULL)

    {
      status = get_NGIStatus(json1);
    }
    else
    {
      NGI_MOCKS_ERROR(("Improper wifi File"));
    }
  }
  else if(!strcmp(api, "ngi_wifi_scan_request"))
  {

    json1 = cJSON_GetObjectItem(global_wifi_JSON, "ngi_wifi_scan_request");
    if(json1 != NULL)
    {
      status = get_NGIStatus(json1);
      if(status == NGI_STATUS_OK )
      {
	json2 = cJSON_GetObjectItem(json1,"DEFAULT_EVENT");
        if(json2)
	{
	   post_scan_request_event(&(wifi_request->scan_request_request.dev),json2->valuestring);
	}
      }
    }
    else
    {
      NGI_MOCKS_ERROR(("Improper wifi File"));
    }
  }
  else if(!strcmp(api, "ngi_wifi_abort_scan_request"))
  {

    json1 = cJSON_GetObjectItem(global_wifi_JSON, "ngi_wifi_abort_scan_request");
    if(json1 != NULL)
    {
      status = get_NGIStatus(json1);
    }
    else
    {
      NGI_MOCKS_ERROR(("Improper wifi File"));
    }
  }
  else if(!strcmp(api, "ngi_wifi_get_num_scan_result_entries"))
  {
    json1 = cJSON_GetObjectItem(global_wifi_JSON, "ngi_wifi_get_num_scan_result_entries");
    if(json1 != NULL)
    {
      status = get_NGIStatus(json1);
      if(status == NGI_STATUS_OK)
      {
        json2 = get_ElementFromValue(json1, "numEntries");
        if(json2 != NULL)
        {
          json3 = get_ElementFromArray(json2, "dev", wifi_request->get_num_scan_result_entries_request.dev.handle, "numEntries");
          if(json3 != NULL)
          {
            wifi_response->get_num_scan_result_entries_response.numEntries = json3->valueint;
          }
        }
      }
    }
    else
    {
      NGI_MOCKS_ERROR(("Improper wifi File"));
    }
  }
  else if(!strcmp(api, "ngi_wifi_scan_retrieve_results"))
  {
    json1 = cJSON_GetObjectItem(global_wifi_JSON, "ngi_wifi_scan_retrieve_results");
    if(json1 != NULL)
    {
      status = get_NGIStatus(json1);
      if(status == NGI_STATUS_OK)
      {
        json2 = get_ElementFromValue(json1, "ScanInfos");
        if(json2 != NULL)
        {
          json3 = (cJSON *) get_ElementFromArray2(json2, "dev", wifi_request->scan_retrieve_results_request.dev.handle,
                                                  "index", wifi_request->scan_retrieve_results_request.index, "ScanInfo");
          if(json3 != NULL)
          {
            json4 = cJSON_GetObjectItem(json3, "AP");
            if(json4)
              extractWiFiAP(json4, &(wifi_response->scan_retrieve_results_response.ScanInfo.AP));
            json4 = cJSON_GetObjectItem(json3, "APInfo");
            if(json4)
              extractWiFiAPInformation(json4, &(wifi_response->scan_retrieve_results_response.ScanInfo.APInfo));
          }
        }
      }
    }
    else
    {
      NGI_MOCKS_ERROR(("Improper wifi File"));
    }
  }
  else if(!strcmp(api, "ngi_wifi_get_access_point_info"))
  {
    json1 = cJSON_GetObjectItem(global_wifi_JSON, "ngi_wifi_get_access_point_info");
    if(json1 != NULL)
    {
      status = get_NGIStatus(json1);
      if(status == NGI_STATUS_OK)
      {
        json2 = get_ElementFromValue(json1, "APInfos");
        if(json2 != NULL)
        {
          json3 = get_ElementFromArray2Mac(json2, "dev", wifi_request->get_info_request.dev.handle, "BSSID",
                                           wifi_request->get_info_request.BSSID, "APInfo");
          if(json3 != NULL)
          {
            extractWiFiAPInformation(json3, &(wifi_response->get_info_response.APInfo));
          }
        }
      }
    }
    else
    {
      NGI_MOCKS_ERROR(("Improper wifi File"));
    }
  }
  else if(!strcmp(api, "ngi_wifi_set_connection_config"))
  {
    json1 = cJSON_GetObjectItem(global_wifi_JSON, "ngi_wifi_set_connection_config");
    if(json1 != NULL)
    {
      status = get_NGIStatus(json1);
      if(status == NGI_STATUS_OK)
      {
        /* Store the values passed in a structure
	*/
	ngi_wifi_set_connection_config_ex_request_t *setConnExReq = NULL;
        int ret = 0;

        get_element_from_list_by_value(wifi_request->set_connection_config_request.dev.handle,
                                       gNGI_WIFI_ConnectionConfig_ex_Head , ngi_wifi_set_connection_config_ex_request_t, setConnExReq, dev.handle);

        if(!setConnExReq)
        {
          setConnExReq = (ngi_wifi_set_connection_config_ex_request_t *) malloc(sizeof(ngi_wifi_set_connection_config_ex_request_t));
          if(setConnExReq == NULL)
          {
            status = NGI_STATUS_NO_MEMORY;
          }
          else
          {
            setConnExReq->dev.handle = wifi_request->set_connection_config_request.dev.handle;
            setConnExReq->AP = wifi_request->set_connection_config_request.AP;
            setConnExReq->connectionKey = wifi_request->set_connection_config_request.connectionKey;
	    updateEncryptionFromConnKey(setConnExReq->connectionKey.encryptionType,&(setConnExReq->encryption));
            add_element_to_list(setConnExReq, gNGI_WIFI_ConnectionConfig_ex_Head, ret);
            if(ret == -1)
              status = NGI_STATUS_NO_MEMORY;
          }
        }
        else
        {
          setConnExReq->dev.handle = wifi_request->set_connection_config_request.dev.handle;
          setConnExReq->AP = wifi_request->set_connection_config_request.AP;
          setConnExReq->connectionKey = wifi_request->set_connection_config_request.connectionKey;
	  updateEncryptionFromConnKey(setConnExReq->connectionKey.encryptionType,&(setConnExReq->encryption));	
        }
      }
    }
    else
    {
      NGI_MOCKS_ERROR(("Improper wifi File"));
    }
  }
  else if(!strcmp(api, "ngi_wifi_get_connection_info"))
  {

    json1 = cJSON_GetObjectItem(global_wifi_JSON, "ngi_wifi_get_connection_info");
    if(json1 != NULL)

    {
      status = get_NGIStatus(json1);
      if(status == NGI_STATUS_OK)
      {
	ngi_wifi_set_connection_config_ex_request_t *setConnExReq = NULL;
	char update_OnlyConnStat=0;

        memset(&(wifi_response->get_connection_info_response.AP), 0, sizeof(NGIWifiAP));
        memset(&(wifi_response->get_connection_info_response.connectionKey), 0, sizeof(NGIWifiConnect));

        get_element_from_list_by_value(wifi_request->get_connection_info_request.dev.handle,
                                       gNGI_WIFI_ConnectionConfig_ex_Head, ngi_wifi_set_connection_config_ex_request_t, setConnExReq, dev.handle);
        if(setConnExReq)
        {
          wifi_response->get_connection_info_response.AP = setConnExReq->AP;
          wifi_response->get_connection_info_response.connectionKey = setConnExReq->connectionKey;
	  update_OnlyConnStat =1;
        }

        /* use data from the json files*/
        json2 = get_ElementFromValue(json1, "connectionInfos");
        if(json2 != NULL)
        {
          json3 = get_ElementFromArray(json2, "dev", wifi_request->get_connection_info_request.dev.handle, "connectionInfo");
          if(json3 != NULL)
          {
/*When the set API has been called, Update AP and connectionKey can be set form the linked list parameters.And update connectionStatus form json file,since this is not set by set api*/ 
	    if(update_OnlyConnStat == 0)
            {
    	        json4 = cJSON_GetObjectItem(json3, "AP");
        	    if(json4)
	            {
        	      extractWiFiAP(json4, &(wifi_response->get_connection_info_response.AP));
	            }
        	    json4 = cJSON_GetObjectItem(json3, "connectionKey");
	            if(json4)
        	    {
	              extractWifiConnect(json4, &(wifi_response->get_connection_info_response.connectionKey));
        	    }
	    } 	
	    json4 = cJSON_GetObjectItem(json3,"connectionStatus");
	    if(json4)
	    {
		wifi_response->get_connection_info_response.connectionStatus = get_NGIWiFiConnStatListFromString(json4->valuestring);
	    }
	  }
       }	
     }
   }
   else
   {
     NGI_MOCKS_ERROR(("Improper wifi File"));
   }
  } 
  else if(!strcmp(api, "ngi_wifi_set_connection_config_ex"))
  {
    json1 = cJSON_GetObjectItem(global_wifi_JSON, "ngi_wifi_set_connection_config_ex");
    if(json1 != NULL)
    {
      status = get_NGIStatus(json1);
      if(status == NGI_STATUS_OK)
      {
        /* Store the values passed in a structure
	*/
        ngi_wifi_set_connection_config_ex_request_t *setConnReq = NULL;
        int ret = 0;

        get_element_from_list_by_value(wifi_request->set_connection_config_ex_request.dev.handle,
                                       gNGI_WIFI_ConnectionConfig_ex_Head, ngi_wifi_set_connection_config_ex_request_t, setConnReq, dev.handle);

        if(!setConnReq)
        {
          setConnReq = (ngi_wifi_set_connection_config_ex_request_t *) malloc(sizeof(ngi_wifi_set_connection_config_ex_request_t));
          if(setConnReq == NULL)
          {
            status = NGI_STATUS_NO_MEMORY;
          }
          else
          {
            setConnReq->dev.handle = wifi_request->set_connection_config_ex_request.dev.handle;
            setConnReq->AP = wifi_request->set_connection_config_ex_request.AP;
            setConnReq->encryption =  wifi_request->set_connection_config_ex_request.encryption;
            setConnReq->connectionKey = wifi_request->set_connection_config_ex_request.connectionKey;
            add_element_to_list(setConnReq, gNGI_WIFI_ConnectionConfig_ex_Head, ret);
            if(ret == -1)
              status = NGI_STATUS_NO_MEMORY;
          }
        }
        else
        {
          setConnReq->dev.handle = wifi_request->set_connection_config_ex_request.dev.handle;
          setConnReq->AP = wifi_request->set_connection_config_ex_request.AP;
          setConnReq->encryption =  wifi_request->set_connection_config_ex_request.encryption;
          setConnReq->connectionKey = wifi_request->set_connection_config_ex_request.connectionKey;
        }
      }
    }
    else
    {
      NGI_MOCKS_ERROR(("Improper wifi File"));
    }
  }
  else if(!strcmp(api, "ngi_wifi_get_connection_info_ex"))
  {

    json1 = cJSON_GetObjectItem(global_wifi_JSON, "ngi_wifi_get_connection_info_ex");
    if(json1 != NULL)

    {
      status = get_NGIStatus(json1);
      if(status == NGI_STATUS_OK)
      {
	ngi_wifi_set_connection_config_ex_request_t *setConnReq = NULL;
	char update_OnlyConnStat_ex=0;

        memset(&(wifi_response->get_connection_info_ex_response.AP), 0, sizeof(NGIWifiAP));
        memset(&(wifi_response->get_connection_info_ex_response.connectionKey), 0, sizeof(NGIWifiConnect));
        memset(&(wifi_response->get_connection_info_ex_response.encryption), 0, sizeof(NGIWifiEncryption));

        get_element_from_list_by_value(wifi_request->get_connection_info_ex_request.dev.handle,
                                       gNGI_WIFI_ConnectionConfig_ex_Head, ngi_wifi_set_connection_config_ex_request_t, setConnReq, dev.handle);
        if(setConnReq)
        {
          wifi_response->get_connection_info_ex_response.AP = setConnReq->AP;
          wifi_response->get_connection_info_ex_response.connectionKey = setConnReq->connectionKey;
          wifi_response->get_connection_info_ex_response.encryption = setConnReq->encryption;
	  update_OnlyConnStat_ex =1;
        }

        /* use data from the json files*/
        json2 = get_ElementFromValue(json1, "connectionInfos");
        if(json2 != NULL)
        {
          json3 = get_ElementFromArray(json2, "dev", wifi_request->get_connection_info_ex_request.dev.handle, "connectionInfo");
          if(json3 != NULL)
          {
/*When the set API has been called, Update AP and connectionKey can be set form the linked list parameters.And update connectionStatus form json file,since this is not set by set api*/ 
	    if(update_OnlyConnStat_ex == 0)
            {
    	        json4 = cJSON_GetObjectItem(json3, "AP");
        	if(json4)
	        {
        	    extractWiFiAP(json4, &(wifi_response->get_connection_info_ex_response.AP));
	        }
                json4 = cJSON_GetObjectItem(json3, "connectionKey");
	        if(json4)
        	{
	            extractWifiConnect(json4, &(wifi_response->get_connection_info_ex_response.connectionKey));
        	}
        	json4 = cJSON_GetObjectItem(json3, "encryption");
	        if(json4)
        	{
	           extractWifiEncrytion(json4, &(wifi_response->get_connection_info_ex_response.encryption));
        	}
	    } 	
	    json4 = cJSON_GetObjectItem(json3,"connectionStatus");
	    if(json4)
	    {
		wifi_response->get_connection_info_ex_response.connectionStatus = get_NGIWiFiConnStatListFromString(json4->valuestring);
	    }
	  }
       }	
     }
   }
   else
   {
     NGI_MOCKS_ERROR(("Improper wifi File"));
   }
  } 
  else if(!strcmp(api, "ngi_wifi_connect"))
  {

    json1 = cJSON_GetObjectItem(global_wifi_JSON, "ngi_wifi_connect");
    if(json1 != NULL)
    {
      status = get_NGIStatus(json1);
      if(status == NGI_STATUS_OK)
      {
      }
    }
    else
    {
      NGI_MOCKS_ERROR(("Improper wifi File"));
    }
  }
  else if(!strcmp(api, "ngi_wifi_disconnect"))
  {

    json1 = cJSON_GetObjectItem(global_wifi_JSON, "ngi_wifi_disconnect");
    if(json1 != NULL)

    {
      status = get_NGIStatus(json1);
    }
    else
    {
      NGI_MOCKS_ERROR(("Improper wifi File"));
    }
  }
  else if(!strcmp(api, "ngi_wifi_power_control"))
  {

    json1 = cJSON_GetObjectItem(global_wifi_JSON, "ngi_wifi_power_control");
    if(json1 != NULL)
    {
      status = get_NGIStatus(json1);
      if(status == NGI_STATUS_OK)
      {
        ngi_wifi_power_control_request_t *setPowReq = NULL;
        int ret = 0;

        get_element_from_list_by_value(wifi_request->power_control_request.dev.handle,
                                       gNGI_WIFI_PowerState_Head, ngi_wifi_power_control_request_t, setPowReq, dev.handle);
        if(setPowReq == NULL)
        {
          /*Power state previously not set. Therefore, store the list in the linked list */
          setPowReq = (ngi_wifi_power_control_request_t *) malloc(sizeof(ngi_wifi_power_control_request_t));
          if(setPowReq == NULL)
          {                     /*Malloc failed */
            status = NGI_STATUS_NO_MEMORY;
          }
          else
          {
            setPowReq->powerState = wifi_request->power_control_request.powerState;
            setPowReq->dev.handle = wifi_request->power_control_request.dev.handle;
            add_element_to_list(setPowReq, gNGI_WIFI_PowerState_Head, ret);
            if(ret == -1)
            {                   /*Could not add element to list */
              status = NGI_STATUS_FAILURE;
            }
          }

        }
        else
        {
          setPowReq->powerState = wifi_request->power_control_request.powerState;

        }
      }
    }
    else
    {
      NGI_MOCKS_ERROR(("Improper wifi File"));
    }
  }
  else if(!strcmp(api, "ngi_wifi_power_get_state"))
  {

    json1 = cJSON_GetObjectItem(global_wifi_JSON, "ngi_wifi_power_get_state");
    if(json1 != NULL)

    {
      status = get_NGIStatus(json1);
      if(status == NGI_STATUS_OK)
      {
        ngi_wifi_power_control_request_t *setPowReq = NULL;

        get_element_from_list_by_value(wifi_request->power_get_state_request.dev.handle,
                                       gNGI_WIFI_PowerState_Head, ngi_wifi_power_control_request_t, setPowReq, dev.handle);
        if(setPowReq == NULL)
        {
          /*Return the deafault power state */
          json2 = get_ElementFromValue(json1, "powerStates");
          if(json2 != NULL)
          {
            json3 = get_ElementFromArray(json2, "dev", wifi_request->power_get_state_request.dev.handle, "powerState");
            if(json3 != NULL)
            {
              wifi_response->power_get_state_response.powerState = get_NGIWiFiPowerStateListFromString(json3->valuestring);
            }
          }
        }
        else
        {                       /*Return the set power state */
          wifi_response->power_get_state_response.powerState = setPowReq->powerState;
        }
      }

    }
    else
    {
      NGI_MOCKS_ERROR(("Improper wifi File"));
    }
  }
  else if(!strcmp(api, "ngi_wifi_wps_initiate_registration"))
  {

    json1 = cJSON_GetObjectItem(global_wifi_JSON, "ngi_wifi_wps_initiate_registration");
    if(json1 != NULL)

    {
      status = get_NGIStatus(json1);
    }
    else
    {
      NGI_MOCKS_ERROR(("Improper wifi File"));
    }
  }
  else if(!strcmp(api, "ngi_wifi_wps_cancel_registration"))
  {

    json1 = cJSON_GetObjectItem(global_wifi_JSON, "ngi_wifi_wps_cancel_registration");
    if(json1 != NULL)

    {
      status = get_NGIStatus(json1);
    }
    else
    {
      NGI_MOCKS_ERROR(("Improper wifi File"));
    }
  }
  else if(!strcmp(api, "ngi_wifi_wps_get_credentials"))
  {

    json1 = cJSON_GetObjectItem(global_wifi_JSON, "ngi_wifi_wps_get_credentials");
    if(json1 != NULL)

    {
      status = get_NGIStatus(json1);
      if(status == NGI_STATUS_OK)

      {
        json2 = get_ElementFromValue(json1, "credentials");
        if(json2 != NULL)
        {
          json3 = get_ElementFromArray(json2, "dev", wifi_request->wps_get_credentials_request.dev.handle, "credentials");
          if(json3 != NULL)
          {
            json4 = cJSON_GetObjectItem(json3, "AP");
            if(json4)
            {
              extractWiFiAP(json4, &(wifi_response->wps_get_credentials_response.credentials.AP));
            }
            json4 = cJSON_GetObjectItem(json3, "connectionKey");
            if(json4)
            {
              extractWifiConnect(json4, &(wifi_response->wps_get_credentials_response.credentials.connectionKey));
            }
          }
        }
      }
    }
    else
    {
      NGI_MOCKS_ERROR(("Improper wifi File"));
    }
  }
  else if(!strcmp(api, "ngi_wifi_wps_generate_dev_pwd"))
  {

    json1 = cJSON_GetObjectItem(global_wifi_JSON, "ngi_wifi_wps_generate_dev_pwd");
    if(json1 != NULL)

    {
      status = get_NGIStatus(json1);
      if(status == NGI_STATUS_OK)

      {
        json2 = get_ElementFromValue(json1, "devicePwds");
        if(json2 != NULL)
        {
          json3 = get_ElementFromArray(json2, "dev", wifi_request->wps_generate_dev_pwd_request.dev.handle, "devicePwd");
          if(json3 != NULL)
          {
            int length = 0;
            memset(wifi_response->wps_generate_dev_pwd_response.devicePwd, '\0', 8);
            length = strlen(json3->valuestring);
            if(length > 7)
              length = 7;
            strncpy((char *)(wifi_response->wps_generate_dev_pwd_response.devicePwd), json3->valuestring, length);
          }

        }
      }
    }
    else
    {
      NGI_MOCKS_ERROR(("Improper wifi File"));
    }
  }
  else if(!strcmp(api, "ngi_wifi_ap_configure"))
  {
    json1 = cJSON_GetObjectItem(global_wifi_JSON, "ngi_wifi_ap_configure");
    if(json1 != NULL)
    {
      status = get_NGIStatus(json1);
      if(status == NGI_STATUS_OK)
      {
        ngi_wifi_ap_configure_request_t *ap_config = NULL;
        int ret = -1;
        get_element_from_list_by_value(wifi_request->ap_configure_request.dev.handle,
                                       gNGI_WIFI_APConfigure_Head, ngi_wifi_ap_configure_request_t, ap_config, dev.handle);

        if(!ap_config)
        {
          ap_config = (ngi_wifi_ap_configure_request_t *) malloc(sizeof(ngi_wifi_ap_configure_request_t));
          if(ap_config == NULL)
          {
            status = NGI_STATUS_NO_MEMORY;
          }
          else
          {
            ap_config->dev.handle = wifi_request->ap_configure_request.dev.handle;
            ap_config->config = wifi_request->ap_configure_request.config;

            memcpy(&(ap_config->config), &(wifi_request->ap_configure_request.config), sizeof(NGIWifiAPConfig));

            add_element_to_list(ap_config, gNGI_WIFI_APConfigure_Head, ret);
            if(ret == -1)
              status = NGI_STATUS_NO_MEMORY;
          }
        }
        else
        {
          ap_config->dev.handle = wifi_request->set_connection_config_request.dev.handle;
          ap_config->config = wifi_request->ap_configure_request.config;

        }
      }
    }
    else
    {
      NGI_MOCKS_ERROR(("Improper wifi File"));
    }
  }
  else if(!strcmp(api, "ngi_wifi_ap_get_config"))
  {

    json1 = cJSON_GetObjectItem(global_wifi_JSON, "ngi_wifi_ap_get_config");
    if(json1 != NULL)

    {
      status = get_NGIStatus(json1);
      if(status == NGI_STATUS_OK)
      {
        ngi_wifi_ap_configure_request_t *ap_config = NULL;
        int length = 0;

        get_element_from_list_by_value(wifi_request->ap_configure_request.dev.handle,
                                       gNGI_WIFI_APConfigure_Head, ngi_wifi_ap_configure_request_t, ap_config, dev.handle);

        if(!ap_config)
        {
          /*Set default values here from json file */
          json2 = get_ElementFromValue(json1, "configs");
          if(json2 != NULL)
          {
            json3 = get_ElementFromArray(json2, "dev", wifi_request->ap_get_config_request.dev.handle, "config");
            if(json3 != NULL)
            {
              json4 = cJSON_GetObjectItem(json3, "apStandard");
              if(json4)
              {
                compute_value_from_string(json4,(uint32_t*) &(wifi_response->ap_get_config_response.config.apStandard),
                                          get_NGIWiFiStandardsListFromString);
              }
              json4 = cJSON_GetObjectItem(json3, "apSSID");
              if(json4)
              {
                memset(wifi_response->ap_get_config_response.config.apSSID, '\0', NGI_WIFI_MAX_SSID_LENGTH);
                length = strlen(json4->valuestring);
                if(length > NGI_WIFI_MAX_SSID_LENGTH)
                  length = NGI_WIFI_MAX_SSID_LENGTH - 1;
                strncpy((char *)(wifi_response->ap_get_config_response.config.apSSID), json4->valuestring, length);
              }
              json4 = cJSON_GetObjectItem(json3, "apChannel");
              if(json4)
              {
                wifi_response->ap_get_config_response.config.apChannel = json4->valueint;
              }
              json4 = cJSON_GetObjectItem(json3, "apBroadcastSSID");
              if(json4)
              {
                wifi_response->ap_get_config_response.config.apBroadcastSSID = json4->valueint;
              }
              json4 = cJSON_GetObjectItem(json3, "apEncryption");
              if(json4)
              {
                extractWifiEncrytion(json4, &(wifi_response->ap_get_config_response.config.apEncryption));
              }
              json4 = cJSON_GetObjectItem(json3, "apConnectionKey");
              if(json4)
              {
                extractWifiConnect(json4, &(wifi_response->ap_get_config_response.config.apConnectionKey));
              }
              json4 = cJSON_GetObjectItem(json3, "apWPSConfig");
              if(json4)
              {
                extractWifiWPSConfig(json4, &(wifi_response->ap_get_config_response.config.apWPSConfig));
              }

            }

          }
        }

        else
        {                       /*Return the set config parameters */
          wifi_response->ap_get_config_response.config = ap_config->config;
        }
      }
    }
    else
    {
      NGI_MOCKS_ERROR(("Improper wifi File"));
    }
  }
  else if(!strcmp(api, "ngi_wifi_ap_get_num_associated_devices"))
  {

    json1 = cJSON_GetObjectItem(global_wifi_JSON, "ngi_wifi_ap_get_num_associated_devices");
    if(json1 != NULL)

    {
      status = get_NGIStatus(json1);
      if(status == NGI_STATUS_OK)

      {
        json2 = get_ElementFromValue(json1, "numDevices");
        if(json2 != NULL)
        {
          json3 = get_ElementFromArray(json2, "dev", wifi_request->ap_get_num_associated_devices_request.dev.handle, "numDevices");
          if(json3 != NULL)
          {
            wifi_response->ap_get_num_associated_devices_response.numDevices = json3->valueint;
          }

        }
      }
    }
    else
    {
      NGI_MOCKS_ERROR(("Improper wifi File"));
    }
  }
  else if(!strcmp(api, "ngi_wifi_ap_get_associated_device_addr"))
  {
    json1 = cJSON_GetObjectItem(global_wifi_JSON, "ngi_wifi_ap_get_associated_device_addr");
    if(json1 != NULL)
    {
      status = get_NGIStatus(json1);
      if(status == NGI_STATUS_OK)
      {
        json2 = get_ElementFromValue(json1, "addrs");
        if(json2 != NULL)
        {
          json3 = get_ElementFromArray2(json2, "dev", wifi_request->ap_get_associated_device_addr_request.dev.handle,
                                        "index", wifi_request->ap_get_associated_device_addr_request.index, "addr");
          if(json3 != NULL)
          {
            if(0 == MACAddrFromString(json3->valuestring, wifi_response->ap_get_associated_device_addr_response.addr, 6))
            {
              NGI_MOCKS_INFO(("MACAddrFromString is success. input = %s ADDR = %s\n", json3->valuestring, print_mac_address( wifi_response->ap_get_associated_device_addr_response.addr)));
            }
            else
            {
              NGI_MOCKS_INFO(("\n MACAddrFromString is failed.."));
            }
          }

        }
      }
    }
    else
    {
      NGI_MOCKS_ERROR(("Improper wifi File"));
    }
  }
  else if(!strcmp(api, "ngi_wifi_ap_configure_access_control_list"))
  {

    json1 = cJSON_GetObjectItem(global_wifi_JSON, "ngi_wifi_ap_configure_access_control_list");
    if(json1 != NULL)
    {
      status = get_NGIStatus(json1);
      if(status == NGI_STATUS_OK)
      {
        /*Add the list to linked list */
        ngi_wifi_ap_configure_access_control_list_request_t *accessCtrl = NULL;
        int ret = -1;

        get_element_from_list_by_value(wifi_request->ap_configure_access_control_list_request.dev.handle,
                                       gNGI_WIFI_Access_Control_Head, ngi_wifi_ap_configure_access_control_list_request_t, accessCtrl,
                                       dev.handle);

        if(!accessCtrl)
        {                       /*If this is the first invocation for the particular device, allocate memory,update values and update it to the "ap configure" list */
          accessCtrl =
              (ngi_wifi_ap_configure_access_control_list_request_t *) malloc(sizeof(ngi_wifi_ap_configure_access_control_list_request_t));
          if(accessCtrl == NULL)
          {
            status = NGI_STATUS_NO_MEMORY;
          }
          else
          {
            accessCtrl->dev.handle = wifi_request->ap_configure_access_control_list_request.dev.handle;
            accessCtrl->enable = wifi_request->ap_configure_access_control_list_request.enable;
            if(accessCtrl->enable)
            {
              (accessCtrl->accessControlList).aclListType =
                  (wifi_request->ap_configure_access_control_list_request.accessControlList).aclListType;
              (accessCtrl->accessControlList).numEntriesInList =
                  (wifi_request->ap_configure_access_control_list_request.accessControlList).numEntriesInList;
              (accessCtrl->accessControlList).list =
                  (NGIWifiMacAddress *) malloc(sizeof(NGIWifiMacAddress) * ((accessCtrl->accessControlList).numEntriesInList));
              memcpy((accessCtrl->accessControlList).list, (wifi_request->ap_configure_access_control_list_request.accessControlList).list,
                     (sizeof(NGIWifiMacAddress) * ((accessCtrl->accessControlList).numEntriesInList)));
            }
            else
            {
              (accessCtrl->accessControlList).list = NULL;
            }

            add_element_to_list(accessCtrl, gNGI_WIFI_Access_Control_Head, ret);
            if(ret == -1)
              status = NGI_STATUS_NO_MEMORY;
          }
        }
        else
        {                       /*Entry already present.Therefore, modify the entries according to the latest invocation */
          accessCtrl->dev.handle = wifi_request->ap_configure_access_control_list_request.dev.handle;
          accessCtrl->enable = wifi_request->ap_configure_access_control_list_request.enable;
          if((accessCtrl->accessControlList).list)
          {
            free((accessCtrl->accessControlList).list);
            (accessCtrl->accessControlList).list = NULL;
          }

          if(accessCtrl->enable)
          {
            (accessCtrl->accessControlList).aclListType =
                (wifi_request->ap_configure_access_control_list_request.accessControlList).aclListType;
            (accessCtrl->accessControlList).numEntriesInList =
                (wifi_request->ap_configure_access_control_list_request.accessControlList).numEntriesInList;

            (accessCtrl->accessControlList).list =
                (NGIWifiMacAddress *) malloc(sizeof(NGIWifiMacAddress) * ((accessCtrl->accessControlList).numEntriesInList));
            memcpy((accessCtrl->accessControlList).list, (wifi_request->ap_configure_access_control_list_request.accessControlList).list,
                   (sizeof(NGIWifiMacAddress) * ((accessCtrl->accessControlList).numEntriesInList)));
          }
          else
          {
            (accessCtrl->accessControlList).aclListType = 0;
            (accessCtrl->accessControlList).numEntriesInList = 0;

          }
        }
      }
    }
    else
    {
      NGI_MOCKS_ERROR(("Improper wifi File"));
    }
  }
  else if(!strcmp(api, "ngi_wifi_ap_get_access_control_list_num_entries"))
  {
    json1 = cJSON_GetObjectItem(global_wifi_JSON, "ngi_wifi_ap_get_access_control_list_num_entries");
    if(json1 != NULL)
    {
      status = get_NGIStatus(json1);
      if(status == NGI_STATUS_OK)
      {
        /*Return the entries based on the above list */
        /*Add the list to linked list */
        ngi_wifi_ap_configure_access_control_list_request_t *accessCtrl = NULL;

        get_element_from_list_by_value(wifi_request->ap_get_access_control_list_num_entries_request.dev.handle,
                                       gNGI_WIFI_Access_Control_Head, ngi_wifi_ap_configure_access_control_list_request_t, accessCtrl,
                                       dev.handle);
        if(accessCtrl)
        {
          if(accessCtrl->enable)
            wifi_response->ap_get_access_control_list_num_entries_response.numEntriesInList =
                accessCtrl->accessControlList.numEntriesInList;
          else
            wifi_response->ap_get_access_control_list_num_entries_response.numEntriesInList = 0;

        }
        else
        {
          wifi_response->ap_get_access_control_list_num_entries_response.numEntriesInList = 0;
        }

      }
    }
    else
    {
      NGI_MOCKS_ERROR(("Improper wifi File"));
    }
  }
  else if(!strcmp(api, "ngi_wifi_ap_get_access_control_list"))
  {
    json1 = cJSON_GetObjectItem(global_wifi_JSON, "ngi_wifi_ap_get_access_control_list");
    if(json1 != NULL)
    {
      status = get_NGIStatus(json1);
      /*Return the entries based on the above list */
      if(status == NGI_STATUS_OK)
      {
        /*Return the entries based on the above list */
        /*Add the list to linked list */
        ngi_wifi_ap_configure_access_control_list_request_t *accessCtrl = NULL;

        get_element_from_list_by_value(wifi_request->ap_get_access_control_list_request.dev.handle,
                                       gNGI_WIFI_Access_Control_Head, ngi_wifi_ap_configure_access_control_list_request_t, accessCtrl,
                                       dev.handle);
        if(accessCtrl)
        {
          wifi_response->ap_get_access_control_list_response.enable = accessCtrl->enable;
          if(accessCtrl->enable)
          {
            wifi_response->ap_get_access_control_list_response.accessControlList.aclListType = accessCtrl->accessControlList.aclListType;
            wifi_response->ap_get_access_control_list_response.accessControlList.numEntriesInList =
                accessCtrl->accessControlList.numEntriesInList;
            memcpy(wifi_response->ap_get_access_control_list_response.accessControlList.list, accessCtrl->accessControlList.list,
                   sizeof(NGIWifiMacAddress) * (wifi_response->ap_get_access_control_list_response.accessControlList.numEntriesInList));
          }
          else
          {
            wifi_response->ap_get_access_control_list_response.accessControlList.aclListType = 0;
            wifi_response->ap_get_access_control_list_response.accessControlList.numEntriesInList = 0;
          }

        }
        else
        {
          wifi_response->ap_get_access_control_list_response.enable = 0;
          wifi_response->ap_get_access_control_list_response.accessControlList.aclListType = 0;
          wifi_response->ap_get_access_control_list_response.accessControlList.numEntriesInList = 0;

        }

      }

    }
    else
    {
      NGI_MOCKS_ERROR(("Improper wifi File"));
    }
  }
  else if(!strcmp(api, "ngi_wifi_ap_get_num_denied_sta"))
  {

    json1 = cJSON_GetObjectItem(global_wifi_JSON, "ngi_wifi_ap_get_num_denied_sta");
    if(json1 != NULL)

    {
      status = get_NGIStatus(json1);
      /* The testcases to retrieve denied sta list will be implemented as a part of dynamic testcases.
         If the details are provided are provided as a part of the makefile, reset implementation cannot be implemented
       */
    }
    else
    {
      NGI_MOCKS_ERROR(("Improper wifi File"));
    }
  }
  else if(!strcmp(api, "ngi_wifi_ap_retrieve_denied_sta_list"))
  {
    json1 = cJSON_GetObjectItem(global_wifi_JSON, "ngi_wifi_ap_retrieve_denied_sta_list");
    if(json1 != NULL)
    {
      status = get_NGIStatus(json1);
      /* The testcases to retrieve denied sta list will be implemented as a part of dynamic testcases.
         If the details are provided are provided as a part of the makefile, reset implementation cannot be implemented
       */

    }
    else
    {
      NGI_MOCKS_ERROR(("Improper wifi File"));
    }
  }
  else if(!strcmp(api, "ngi_wifi_ap_reset_denied_sta_list"))
  {
    json1 = cJSON_GetObjectItem(global_wifi_JSON, "ngi_wifi_ap_reset_denied_sta_list");
    if(json1 != NULL)

    {
      status = get_NGIStatus(json1);
      /* The testcases to retrieve denied sta list will be implemented as a part of dynamic testcases.
         If the details are provided are provided as a part of the makefile, reset implementation cannot be implemented
       */
    }
    else
    {
      NGI_MOCKS_ERROR(("Improper wifi File"));
    }
  }

  NGI_MOCKS_EXIT(status);
  return status;
}

void delete_WifiStructures(void)
{
  destroy_list(gNGI_WiFi_InterfaceConfig_Head);
  destroy_list(gNGI_WIFI_ConnectionConfig_ex_Head);
  destroy_list(gNGI_WIFI_PowerState_Head);
  destroy_list(gNGI_WIFI_APConfigure_Head);
  destroy_list(gNGI_WIFI_Access_Control_Head);
}

//#define __WIFI_TEST_CONFIG_FILE_PARSING
#ifdef __WIFI_TEST_CONFIG_FILE_PARSING
int main()
{

  NGI_STATUS status = NGI_STATUS_FAILURE;
  ngi_wifi_request_t ngi_request;
  ngi_wifi_response_t ngi_response;
  int counter = 0, noOfElements = 0;
  NGIWifiMacAddress BSSID = { 0xAB, 0x12, 0x32, 0x12, 0xBC, 0xCD };
  NGIWifiMacAddress BSSID2 = { 0xAB, 0x12, 0x32, 0x12, 0xBC, 0xCE };
  NGIWifiMacAddress BSSID3 = { 0xAB, 0x12, 0x32, 0x12, 0xBC, 0xCF };
  NGIWifiWEP64Key WEP64 = { 0x01, 0x02, 0x03, 0x04, 0x05 };
  NGIWifiWEP128Key WEP128 = { 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D };
  NGIWifiEncryption encryption = { NGI_WIFI_ENCRYPTION_WEP64, NGI_WIFI_CIPHER_SUITE_CCMP, NGI_WIFI_CIPHER_SUITE_TKIP,
    NGI_WIFI_AUTHENTICATION_SUITE_PSK
  };
  NGIWifiConnect Credentials;
  NGIWifiAPWPSConfig apWpsConfig;

  ngi_request.get_capabilities_request.device.handle = 12345;

  status = get_wifi_config("ngi_wifi_get_capabilities", &ngi_request, &ngi_response);
  printf(" \nngi_wifi_get_capabilities:");
  print_NGIStatus(status);
  printf("\n");
  print_wifiCapabilities(ngi_response.get_capabilities_response.capabilities);

  ngi_request.get_config_request.dev.handle = 12345;
  status = get_wifi_config("ngi_wifi_interface_get_config", &ngi_request, &ngi_response);
  printf("\nngi_wifi_interface_get_config");
  print_NGIStatus(status);
  printf("\n");
  print_WiFiInterfaceConfig(ngi_response.get_config_response.interfaceConfig);

  ngi_request.interface_configure_request.dev.handle = 12345;
  ngi_request.interface_configure_request.interfaceConfig.operatingMode = NGI_WIFI_OPERATING_MODE_MASTER;
  strncpy(ngi_request.interface_configure_request.interfaceConfig.regulatoryDomain, "USI", 3);

  status = get_wifi_config("ngi_wifi_interface_configure", &ngi_request, &ngi_response);
  printf("\nngi_wifi_interface_configure");

  ngi_request.get_config_request.dev.handle = 12345;
  status = get_wifi_config("ngi_wifi_interface_get_config", &ngi_request, &ngi_response);
  printf("\nngi_wifi_interface_get_config");
  print_NGIStatus(status);
  printf("\n");
  print_WiFiInterfaceConfig(ngi_response.get_config_response.interfaceConfig);

  ngi_request.reset_default_settings_request.dev.handle = 12345;
  status = get_wifi_config("ngi_wifi_reset_default_settings", &ngi_request, &ngi_response);
  printf("\nngi_wifi_reset_default_settings");
  print_NGIStatus(status);
  printf("\n");

  ngi_request.get_config_request.dev.handle = 12345;
  status = get_wifi_config("ngi_wifi_interface_get_config", &ngi_request, &ngi_response);
  printf("\nngi_wifi_interface_get_config");
  print_NGIStatus(status);
  printf("\n");
  print_WiFiInterfaceConfig(ngi_response.get_config_response.interfaceConfig);

  ngi_request.scan_request_request.dev.handle = 12345;
  status = get_wifi_config("ngi_wifi_scan_request", &ngi_request, &ngi_response);
  printf("\nngi_wifi_scan_request");
  print_NGIStatus(status);
  printf("\n");

  ngi_request.abort_scan_request_request.dev.handle = 12345;
  status = get_wifi_config("ngi_wifi_abort_scan_request", &ngi_request, &ngi_response);
  printf("\nngi_wifi_abort_scan_request");
  print_NGIStatus(status);
  printf("\n");

  ngi_request.get_num_scan_result_entries_request.dev.handle = 12345;
  status = get_wifi_config("ngi_wifi_get_num_scan_result_entries", &ngi_request, &ngi_response);
  printf("\nngi_wifi_get_num_scan_result_entries");
  print_NGIStatus(status);
  printf("\n No of scan entries:%d", ngi_response.get_num_scan_result_entries_response.numEntries);
  noOfElements = ngi_response.get_num_scan_result_entries_response.numEntries;
  printf("\n");

  ngi_request.scan_retrieve_results_request.dev.handle = 12345;
  ngi_request.scan_retrieve_results_request.index = 0;
  status = get_wifi_config("ngi_wifi_scan_retrieve_results", &ngi_request, &ngi_response);
  printf("\nngi_wifi_scan_retrieve_results");
  print_NGIStatus(status);
  print_NGIWiFiAP(ngi_response.scan_retrieve_results_response.ScanInfo.AP);
  print_NGIWiFiAPInfo(ngi_response.scan_retrieve_results_response.ScanInfo.APInfo);
  printf("\n");

//AB:12:32:12:BC:CD
  ngi_request.get_info_request.dev.handle = 34567;
  ngi_request.get_info_request.BSSID[5] = 0xCD;
  ngi_request.get_info_request.BSSID[4] = 0xBC;
  ngi_request.get_info_request.BSSID[3] = 0x12;
  ngi_request.get_info_request.BSSID[2] = 0x32;
  ngi_request.get_info_request.BSSID[1] = 0x12;
  ngi_request.get_info_request.BSSID[0] = 0xAB;
  status = get_wifi_config("ngi_wifi_get_info", &ngi_request, &ngi_response);
  printf("\nngi_wifi_get_info");
  print_NGIStatus(status);
  print_NGIWiFiAPInfo(ngi_response.get_info_response.APInfo);
  printf("\n");

/* WEP64 */
  ngi_request.set_connection_config_request.dev.handle = 34567;
  memcpy(ngi_request.set_connection_config_request.AP.BSSID, BSSID, sizeof(BSSID));
  strcpy(ngi_request.set_connection_config_request.AP.SSID, "MySSID223");

  ngi_request.set_connection_config_request.encryption.encryptionType = NGI_WIFI_ENCRYPTION_WEP64;
  ngi_request.set_connection_config_request.encryption.u.WEP64.auth_alg = NGI_WIFI_WEP_AUTH_ALG_SHARED_KEY;
  ngi_request.set_connection_config_request.encryption.u.WEP64.defaultKeyIndex = 0;
  memcpy(ngi_request.set_connection_config_request.encryption.u.WEP64.key[0], WEP64, sizeof(NGIWifiWEP64Key));
  memset(ngi_request.set_connection_config_request.encryption.u.WEP64.key[1], 0, sizeof(NGIWifiWEP64Key));
  memcpy(ngi_request.set_connection_config_request.encryption.u.WEP64.key[2], WEP64, sizeof(NGIWifiWEP64Key));
  memset(ngi_request.set_connection_config_request.encryption.u.WEP64.key[3], 0, sizeof(NGIWifiWEP64Key));

  status = get_wifi_config("ngi_wifi_set_connection_config", &ngi_request, &ngi_response);
  printf("\nngi_wifi_get_info");
  print_NGIStatus(status);

  printf("\n");

  ngi_request.get_connection_info_request.dev.handle = 34567;
  status = get_wifi_config("ngi_wifi_get_connection_info", &ngi_request, &ngi_response);
  printf("\nngi_wifi_get_connection_info");
  print_NGIStatus(status);
  print_NGIWiFiAP(ngi_response.get_connection_info_response.AP);
  print_NGIWifiConnect(ngi_response.get_connection_info_response.encryption);
  printf("\nconnectionStatus:%s", (char *)get_NGIWiFiConnStatListFromValue(ngi_response.get_connection_info_response.connectionStatus));
  printf("\n");

/*WEP128*/
  ngi_request.set_connection_config_request.dev.handle = 34567;
  memcpy(ngi_request.set_connection_config_request.AP.BSSID, BSSID, sizeof(BSSID));
  strcpy(ngi_request.set_connection_config_request.AP.SSID, "MySSID7876");

  ngi_request.set_connection_config_request.encryption.encryptionType = NGI_WIFI_ENCRYPTION_WEP128;
  ngi_request.set_connection_config_request.encryption.u.WEP128.auth_alg = NGI_WIFI_WEP_AUTH_ALG_OPEN;
  ngi_request.set_connection_config_request.encryption.u.WEP128.defaultKeyIndex = 2;
  memcpy(ngi_request.set_connection_config_request.encryption.u.WEP128.key[0], WEP128, sizeof(NGIWifiWEP128Key));
  memset(ngi_request.set_connection_config_request.encryption.u.WEP128.key[1], 0, sizeof(NGIWifiWEP128Key));
  memcpy(ngi_request.set_connection_config_request.encryption.u.WEP128.key[2], WEP128, sizeof(NGIWifiWEP128Key));
  memset(ngi_request.set_connection_config_request.encryption.u.WEP128.key[3], 0, sizeof(NGIWifiWEP128Key));

  status = get_wifi_config("ngi_wifi_set_connection_config", &ngi_request, &ngi_response);
  printf("\nngi_wifi_get_info");
  print_NGIStatus(status);

  printf("\n");

  ngi_request.get_connection_info_request.dev.handle = 34567;
  status = get_wifi_config("ngi_wifi_get_connection_info", &ngi_request, &ngi_response);
  printf("\nngi_wifi_get_connection_info");
  print_NGIStatus(status);
  print_NGIWiFiAP(ngi_response.get_connection_info_response.AP);
  print_NGIWifiConnect(ngi_response.get_connection_info_response.encryption);
  printf("\nconnectionStatus:%s", (char *)get_NGIWiFiConnStatListFromValue(ngi_response.get_connection_info_response.connectionStatus));
  printf("\n");

/*WPA Passphrase*/
  ngi_request.set_connection_config_request.dev.handle = 34567;
  memcpy(ngi_request.set_connection_config_request.AP.BSSID, BSSID, sizeof(BSSID));
  strcpy(ngi_request.set_connection_config_request.AP.SSID, "MySSID7876");

  ngi_request.set_connection_config_request.encryption.encryptionType = NGI_WIFI_ENCRYPTION_WPA;
  ngi_request.set_connection_config_request.encryption.u.WPA.isAscii = 1;
  strcpy(ngi_request.set_connection_config_request.encryption.u.WPA.u.passphrase.key, "WPAKEY");
  ngi_request.set_connection_config_request.encryption.u.WPA.u.passphrase.length = 6;

  status = get_wifi_config("ngi_wifi_set_connection_config", &ngi_request, &ngi_response);
  printf("\nngi_wifi_get_info");
  print_NGIStatus(status);

  printf("\n");

  ngi_request.get_connection_info_request.dev.handle = 34567;
  status = get_wifi_config("ngi_wifi_get_connection_info", &ngi_request, &ngi_response);
  printf("\nngi_wifi_get_connection_info");
  print_NGIStatus(status);
  print_NGIWiFiAP(ngi_response.get_connection_info_response.AP);
  print_NGIWifiConnect(ngi_response.get_connection_info_response.encryption);
  printf("\nconnectionStatus:%s", (char *)get_NGIWiFiConnStatListFromValue(ngi_response.get_connection_info_response.connectionStatus));
  printf("\n");

  ngi_request.connect_request.dev.handle = 12345;
  status = get_wifi_config("ngi_wifi_connect", &ngi_request, &ngi_response);
  printf("\nngi_wifi_connect");
  print_NGIStatus(status);

  ngi_request.connect_request.dev.handle = 34567;
  status = get_wifi_config("ngi_wifi_connect", &ngi_request, &ngi_response);
  printf("\nngi_wifi_connect");
  print_NGIStatus(status);

  ngi_request.disconnect_request.dev.handle = 34567;
  status = get_wifi_config("ngi_wifi_disconnect", &ngi_request, &ngi_response);
  printf("\nngi_wifi_disconnect");
  print_NGIStatus(status);

  ngi_request.power_get_state_request.dev.handle = 23456;
  status = get_wifi_config("ngi_wifi_power_get_state", &ngi_request, &ngi_response);
  printf("\nngi_wifi_power_get_state");
  print_NGIStatus(status);
  printf("\npowerState:%s\n", get_NGIWiFiPowerStateListFromValue(ngi_response.power_get_state_response.powerState));

//ngi_wifi_power_control
  ngi_request.power_control_request.dev.handle = 23456;
  ngi_request.power_control_request.powerState = NGI_WIFI_POWER_OFF;
  status = get_wifi_config("ngi_wifi_power_control", &ngi_request, &ngi_response);
  printf("\nngi_wifi_power_control");
  print_NGIStatus(status);

  ngi_request.power_get_state_request.dev.handle = 23456;
  status = get_wifi_config("ngi_wifi_power_get_state", &ngi_request, &ngi_response);
  printf("\nngi_wifi_power_get_state");
  print_NGIStatus(status);
  printf("\npowerState:%s\n", get_NGIWiFiPowerStateListFromValue(ngi_response.power_get_state_response.powerState));

  //ngi_wifi_power_control
  ngi_request.power_control_request.dev.handle = 23456;
  ngi_request.power_control_request.powerState = NGI_WIFI_POWER_ON;
  status = get_wifi_config("ngi_wifi_power_control", &ngi_request, &ngi_response);
  printf("\nngi_wifi_power_control");
  print_NGIStatus(status);

  ngi_request.power_get_state_request.dev.handle = 23456;
  status = get_wifi_config("ngi_wifi_power_get_state", &ngi_request, &ngi_response);
  printf("\nngi_wifi_power_get_state");
  print_NGIStatus(status);
  printf("\npowerState:%s\n", get_NGIWiFiPowerStateListFromValue(ngi_response.power_get_state_response.powerState));

  ngi_request.wps_initiate_registration_request.dev.handle = 12345;
  status = get_wifi_config("ngi_wifi_wps_initiate_registration", &ngi_request, &ngi_response);
  printf("\ngi_wifi_wps_initiate_registration");
  print_NGIStatus(status);

  ngi_request.wps_cancel_registration_request.dev.handle = 12345;
  status = get_wifi_config("ngi_wifi_wps_cancel_registration", &ngi_request, &ngi_response);
  printf("\ngi_wifi_wps_cancel_registration");
  print_NGIStatus(status);

  ngi_request.wps_get_credentials_request.dev.handle = 12345;
  status = get_wifi_config("ngi_wifi_wps_get_credentials", &ngi_request, &ngi_response);
  printf("\ngi_wifi_wps_get_credentials");
  print_NGIStatus(status);
  print_NGIWPSCredentials(ngi_response.wps_get_credentials_response.credentials);
//    Credentials = ngi_response.wps_get_credentials_response.credentials;

  ngi_request.wps_generate_dev_pwd_request.dev.handle = 23456;
  status = get_wifi_config("ngi_wifi_wps_generate_dev_pwd", &ngi_request, &ngi_response);
  printf("\nngi_wifi_wps_generate_dev_pwd");
  print_NGIStatus(status);
  printf("\nndevicePwd:%s\n", ngi_response.wps_generate_dev_pwd_response.devicePwd);
/*
    ngi_request.ap_configure_request.dev.handle = 12345;
    ngi_request.ap_configure_request.config.apBroadcastSSID = NGI_WIFI_STANDARD_802_11_G | NGI_WIFI_STANDARD_802_11_N;
    strcpy(ngi_request.ap_configure_request.config.apSSID,"APSSID");
    ngi_request.ap_configure_request.config.apChannel= 12;
    ngi_request.ap_configure_request.config.apEncryption = encryption;
    ngi_request.ap_configure_request.config.apCredential = Credentials

   apWpsConfig.wpsConfigMethods = NGI_WIFI_WPS_CONFIG_DISPLAY | NGI_WIFI_WPS_CONFIG_LABEL;
   apWpsConfig.wpsState = NGI_WIFI_WPS_STATE_CONFIGURED;
   apWpsConfig.isAPLocked= 0 ;
   apWpsConfig.UUID=  ;
   apWpsConfig.deviceName[32] ;
   apWpsConfig.apPIN[32] ;

"A1B2C3D4E5F6A1B2C3D4E5F6C3D4E5F6",
						"APFriendlyName",12345678 };

	
    ngi_request.ap_configure_request.config.apWPSConfig = apWpsConfig;
*/
  ngi_request.ap_configure_request.dev.handle = 12345;
  status = get_wifi_config("ngi_wifi_ap_configure", &ngi_request, &ngi_response);
  printf("\nngi_wifi_ap_configure");
  print_NGIStatus(status);

  ngi_request.ap_configure_request.dev.handle = 12345;
  status = get_wifi_config("ngi_wifi_ap_get_config", &ngi_request, &ngi_response);
  printf("\nngi_wifi_ap_get_config");
  print_NGIStatus(status);

  ngi_request.ap_configure_request.dev.handle = 23456;
  status = get_wifi_config("ngi_wifi_ap_get_config", &ngi_request, &ngi_response);
  printf("\nngi_wifi_ap_get_config");
  print_NGIStatus(status);
  print_NGIWiFiApConfig(ngi_response.ap_get_config_response.config);

  ngi_request.ap_get_num_associated_devices_request.dev.handle = 12345;
  status = get_wifi_config("ngi_wifi_ap_get_num_associated_devices", &ngi_request, &ngi_response);
  printf("\nngi_wifi_ap_get_num_associated_devices");
  print_NGIStatus(status);
  printf("\n No of device:%d\n", ngi_response.ap_get_num_associated_devices_response.numDevices);

  noOfElements = ngi_response.ap_get_num_associated_devices_response.numDevices;

  ngi_request.ap_get_num_associated_devices_request.dev.handle = 12345;

  for(counter = 0; counter < noOfElements; counter++)
  {
    ngi_request.ap_get_associated_device_addr_request.index = counter;
    status = get_wifi_config("ngi_wifi_ap_get_associated_device_addr", &ngi_request, &ngi_response);
    printf("\nngi_wifi_ap_get_associated_device_addr");
    print_NGIStatus(status);
    printf("\n%s ", (char *)print_mac_address(ngi_response.ap_get_associated_device_addr_response.addr));

  }

  ngi_request.ap_configure_access_control_list_request.dev.handle = 12345;
  ngi_request.ap_configure_access_control_list_request.enable = 1;
  ngi_request.ap_configure_access_control_list_request.accessControlList.aclListType = NGI_WIFI_AP_ACL_TYPE_WHITE_LIST;
  ngi_request.ap_configure_access_control_list_request.accessControlList.numEntriesInList = 3;
  ngi_request.ap_configure_access_control_list_request.accessControlList.list = (NGIWifiMacAddress *) malloc(sizeof(NGIWifiMacAddress) * 3);
  memcpy(&(ngi_request.ap_configure_access_control_list_request.accessControlList.list[0]), BSSID, sizeof(NGIWifiMacAddress));
  memcpy(&(ngi_request.ap_configure_access_control_list_request.accessControlList.list[1]), BSSID2, sizeof(NGIWifiMacAddress));
  memcpy(&(ngi_request.ap_configure_access_control_list_request.accessControlList.list[2]), BSSID3, sizeof(NGIWifiMacAddress));

  status = get_wifi_config("ngi_wifi_ap_configure_access_control_list", &ngi_request, &ngi_response);
  printf("\nngi_wifi_ap_configure_access_control_list");
  print_NGIStatus(status);
  free(ngi_request.ap_configure_access_control_list_request.accessControlList.list);

  ngi_request.ap_get_access_control_list_num_entries_request.dev.handle = 12345;
  status = get_wifi_config("ngi_wifi_ap_get_access_control_list_num_entries", &ngi_request, &ngi_response);
  printf("\nngi_wifi_ap_get_access_control_list_num_entries");
  print_NGIStatus(status);
  printf("\nNumber of Entries:%d", ngi_response.ap_get_access_control_list_num_entries_response.numEntriesInList);

  ngi_request.ap_get_access_control_list_num_entries_request.dev.handle = 23456;
  status = get_wifi_config("ngi_wifi_ap_get_access_control_list_num_entries", &ngi_request, &ngi_response);
  printf("\nngi_wifi_ap_get_access_control_list_num_entries");
  print_NGIStatus(status);
  printf("\nNumber of Entries:%d", ngi_response.ap_get_access_control_list_num_entries_response.numEntriesInList);

  ngi_request.ap_get_access_control_list_request.dev.handle = 12345;
  ngi_response.ap_get_access_control_list_response.accessControlList.list = (NGIWifiMacAddress *) malloc(sizeof(NGIWifiMacAddress) * 3);
  status = get_wifi_config("ngi_wifi_ap_get_access_control_list", &ngi_request, &ngi_response);
  printf("\nngi_wifi_ap_get_access_control_list");
  print_NGIStatus(status);
  if(status == NGI_STATUS_OK)
  {
    printf("\nEnable:%d", ngi_response.ap_get_access_control_list_response.enable);
    if(ngi_response.ap_get_access_control_list_response.enable)
      print_wifiAPACL(ngi_response.ap_get_access_control_list_response.accessControlList);
  }

  ngi_request.ap_get_access_control_list_request.dev.handle = 23456;
  ngi_response.ap_get_access_control_list_response.accessControlList.list = (NGIWifiMacAddress *) malloc(sizeof(NGIWifiMacAddress) * 3);
  status = get_wifi_config("ngi_wifi_ap_get_access_control_list", &ngi_request, &ngi_response);
  printf("\nngi_wifi_ap_get_access_control_list");
  print_NGIStatus(status);
  if(status == NGI_STATUS_OK)
  {
    printf("\nEnable:%d", ngi_response.ap_get_access_control_list_response.enable);
    if(ngi_response.ap_get_access_control_list_response.enable)
      print_wifiAPACL(ngi_response.ap_get_access_control_list_response.accessControlList);
  }

  delete_WifiStructures();
  cJSON_Delete(global_wifi_JSON);
  global_wifi_JSON = NULL;

  return 0;
}

#endif
