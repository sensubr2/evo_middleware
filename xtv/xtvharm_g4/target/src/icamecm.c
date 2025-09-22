
/* This file contain routines which intended to support the ECM delivery to the verifier.

  This file is a part of the ICAM module, handled by the DVERICAM.C

    Creates: 10/9/97 by Leonid Sandler

*/

#define C_ICAMECM

/* This include file is intended to carry necessary compiler keys */

/*#include "compile.h"*/

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "ndstypes.h"

/*#include "projdefs.h"*/

#include "cahdiver.h"
#include "highhdi3.h"
#include "icamecm.h"
#include "n3t008.h"


#define _GROUP_ID_           XDEBUG_G_HARM
#define _FILE_NAME_          "icamecm.c"

/* This include file should always stay last in the list of include files */
/*#include "override.h"*/


typedef struct
{
   NDS_USHORT pid;
   NDS_ULONG x_connection;
   NDS_BYTE filter_num;
} ECM_STREAM;
static ECM_STREAM ecm_stream[HD_MAX_STREAMS];

/*static int num_streams;*/
static int InitEcmDB = 1;
#define  NUM_STREAMS 6

#define BUILD_DATE __DATE__" " __TIME__
static const char *_version_str = "@(#)ICAM: "BUILD_DATE;

/*
void IcamInitEcm(CA_MODULE_TYPE *ca_module)
{
   int i;

   num_streams += ca_module->num_ecm_buffer_pairs;

   for ( i = 0; i < HD_MAX_STREAMS; ++i )
   {
      ecm_stream[i].pid = (NDS_USHORT)HD_INVALID_PID;
      ecm_stream[i].x_connection = HD_INVALID_CONNECTION;
      ecm_stream[i].filter_num = 0xff;
   }
}
*/

NDS_STATUS HDX_RequestEcm(NDS_ULONG x_connection, NDS_USHORT pid)
{
   int i;
   NDS_BYTE ecm_filter;
   char tmp_slot[HD_MAX_STREAMS];
   NDS_STATUS Status;
   
    /*
    *clear working array
    */

   /* at the first time its called we initilized the CA buffers data base*/
   if(InitEcmDB)
   {
	   for ( i = 0; i < HD_MAX_STREAMS; ++i )
	   {
		  ecm_stream[i].pid = (NDS_USHORT)HD_INVALID_PID;
		  ecm_stream[i].x_connection = HD_INVALID_CONNECTION;
		  ecm_stream[i].filter_num = 0xff;
	   }
   
	   InitEcmDB = 0;
   }

   memset (tmp_slot, 0, sizeof (tmp_slot));
   /* Check whether it's second request to existing stream.
   If so, then just re-enable the driver to get a nearest ECM. */
   for (i = 0; i < NUM_STREAMS/*num_streams*/; ++i)
   {
      if (ecm_stream[i].x_connection == x_connection)
      {
         if (ecm_stream[i].pid == pid)
         {
            XHDICA_DefineEcmPid(x_connection, ecm_stream[i].filter_num, pid,
               ECM_ODD_TABLE_ID, ECM_EVEN_TABLE_ID);

            XHDICA_DefineEcmFilter (x_connection, ecm_stream[i].filter_num,
               HDICA_ECM_RECEPTION_ENABLE |
               HDICA_ECM_FILTER_CONTROL_ENABLE_ODD_RECEPTION |
               HDICA_ECM_FILTER_CONTROL_ENABLE_EVEN_RECEPTION);

            return ((NDS_STATUS) HD_OK);
         }
         ecm_filter = ecm_stream[i].filter_num;
         if (ecm_filter != 0xff &&
            ecm_filter < sizeof (tmp_slot))
         {
            tmp_slot[ecm_filter] = 1;
         }
      }
   }

   /* If we got to this point then it's a new request.
    Find empty slot and set it up. */
/*
 * looking for free ecm filter
 */
   for ( i = 0, ecm_filter = 0xff; i < sizeof(tmp_slot); ++i )
   {
      if (tmp_slot[i] != 1)
      {
         ecm_filter = i;
         break;
      }
   }
   if (ecm_filter != 0xff) /* free ecm filter found */
   {
      for (i = 0; i < HD_MAX_STREAMS; ++i)
      {
         if (ecm_stream[i].pid == (NDS_USHORT)HD_INVALID_PID)
         {
            Status = XHDICA_DefineEcmPid(x_connection, ecm_filter, pid,
               ECM_ODD_TABLE_ID, ECM_EVEN_TABLE_ID);
            if (Status == CA_OK)
            {
               ecm_stream[i].pid = pid;
               ecm_stream[i].x_connection = x_connection;
               ecm_stream[i].filter_num = ecm_filter;
               /* We have no addresses of ecm buffers, so nex 2 calls must be removed
               HDICA_ReleaseEcmBuffer ((NDS_BYTE)i, HDICA_EVEN_BUFFER );
               HDICA_ReleaseEcmBuffer ((NDS_BYTE)i, HDICA_ODD_BUFFER );
               */
               XHDICA_DefineEcmFilter (x_connection, ecm_stream[i].filter_num,
                  HDICA_ECM_RECEPTION_ENABLE |
                  HDICA_ECM_FILTER_CONTROL_ENABLE_ODD_RECEPTION |
                  HDICA_ECM_FILTER_CONTROL_ENABLE_EVEN_RECEPTION);
            }
            return ((NDS_STATUS) HD_OK);
         }
      }
   }
   return ((NDS_STATUS) HD_RESOURCE_FAIL);
}

NDS_STATUS HDX_StopEcm(NDS_ULONG x_connection, NDS_USHORT pid)
{
   int i;

   /* Found which slot the requested pid has occupied. Then release it. */
   for (i = 0; i < HD_MAX_STREAMS; ++i)
   {
      if (ecm_stream[i].x_connection == x_connection &&
         ecm_stream[i].pid == pid)
      {
         XHDICA_DefineEcmFilter (x_connection, ecm_stream[i].filter_num,
            HDICA_ECM_RECEPTION_DISABLE |
            HDICA_ECM_FILTER_CONTROL_DISABLE_ODD_RECEPTION |
            HDICA_ECM_FILTER_CONTROL_DISABLE_EVEN_RECEPTION);

         ecm_stream[i].pid = HD_INVALID_PID;
         ecm_stream[i].x_connection = (NDS_USHORT)HD_INVALID_CONNECTION;
         ecm_stream[i].filter_num = 0xff;
         break;
      }
   }

   return ((NDS_STATUS) HD_OK);
}


NDS_STATUS HDX_EcmProcessingFinished(NDS_ULONG x_connection,
                                     NDS_USHORT ecm_pid,
                                     NDS_BYTE *ecm_buf,
                                     NDS_ODDEVEN pack)
{
   int i;

   /* Find which slot the requested pid has occupied. */
   for (i = 0; i < HD_MAX_STREAMS; ++i)
   {
      if (ecm_stream[i].x_connection == x_connection &&
         ecm_stream[i].pid == ecm_pid)
      {
         XHDICA_ReleaseEcmBuffer (x_connection,
            ecm_stream[i].filter_num,
            (NDS_BYTE)((pack == EVEN)?HDICA_EVEN_BUFFER:HDICA_ODD_BUFFER),
            ecm_buf);
         break;
      }
   }
   return ((NDS_STATUS) HD_OK);
}



/**************************************************************************/
/* XCORECA_EcmReceived: Notify the Verifier that an ECM has been received.*/
/*                 The parameters for this routine are delivered from the */
/*                 CA HDI driver.                                         */
/*                                                                        */
/* Input:                                                                 */
/*     Pointer to an ECM driver message, the payload of the message is:   */
/*       * Receive status                                                 */
/*       * ECM buffer pair number                                         */
/*       * ECM buffer                                                     */
/*                                                                        */
/* Output:                                                                */
/*                                                                        */
/* Returns:   Status indicating success or failure.                       */
/**************************************************************************/
NDS_STATUS XCORECA_EcmReceived (NDS_ULONG x_connection,
                                XECM_MSG *ecm_msg,
                                NDS_ULONG hi_counter,
                                NDS_ULONG lo_counter)
{
   int i, ecm_filter_num;
   NDS_BYTE tmp_tag[8];
   /* Check the request existence */
   ecm_filter_num = (int)ecm_msg->ecm_filter_num;

   if (ecm_msg->rcv_status == ECM_OK)
   {
      for (i = 0; i < HD_MAX_STREAMS; ++i)
      {
         if (ecm_stream[i].x_connection == x_connection &&
            ecm_stream[i].filter_num == ecm_msg->ecm_filter_num &&
            ecm_stream[i].pid != HD_INVALID_PID)
         {
            int jj;
            for (jj = 0; jj < 4; jj++)
            {
               tmp_tag[3 - jj] = (NDS_BYTE)((hi_counter)>>(8*jj));
               tmp_tag[7 - jj] = (NDS_BYTE)((lo_counter)>>(8*jj));
            }
            HDX_EcmArrived (x_connection,
               ecm_stream[i].pid,
               ecm_msg->ecm_buf_ptr,
               (ecm_msg->ecm_polarity == HDICA_EVEN_BUFFER)? EVEN: ODD,
               (NDS_BYTE *)tmp_tag,
               sizeof (tmp_tag));
            return ((NDS_STATUS) CA_OK);  /* Success */
         }
      }
   }
   return ((NDS_STATUS) CA_ECM_WAS_NOT_USED);
} /* CORECA_EcmReceived */

NDS_STATUS HDX_ECMCorruptionSettings (NDS_BYTE CorruptDataByte,
                                           NDS_BYTE FromByte)
{
   return (XHDICA_ECMCorruptionSettings (CorruptDataByte, FromByte));
}
NDS_STATUS HDX_EnableECMCorruption (NDS_ULONG x_connection,
                                    NDS_USHORT pid,
                                    NDS_BYTE enable_corruption)
{
   return (XHDICA_EnableECMCorruption (x_connection, pid, enable_corruption));
}

NDS_STATUS HDX_SecondaryScramblingKey (NDS_ULONG x_connection,
                                       NDS_BYTE operation,
                                       NDS_BYTE *key_ptr)
{
#ifdef DEBUG_OUTPUT_ON			/* Debug output enabled */
#ifdef ECM_FLOW_CONTROL			/* Feature control level */
   {
      NDS_BYTE prn_buf[100];
      int len, i;
      len = sprintf((char *)prn_buf, "NDS. HDX_SecondaryScramblingKey: conn %d, operation = %d, key = ",
         x_connection, (int)operation);
      for (i = 0; i < 8; i++)
      {
         len += sprintf((char *)&prn_buf[len], "%02x ", key_ptr[i]);
      }
      CaDebugPrintLine(prn_buf);
   }
#endif
#endif
   return XHDICA_SecondaryScramblingKey (x_connection, operation, key_ptr);
}
