/*****************************************************************************
*  Description         :    Performs the conversion of HDI Caller ID events
*                      :    into the format required for an API Caller ID event
*                           Info on Caller ID is defined in TIA-777-A
*
******************************************************************************/

/* ANS includes */
#include <time.h>
#include <string.h>

/* general includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "device.h"
#include "hditype.h"
#include "hdievent.h"

/* API inlcudes */
#include "apitype.h"
#include "apimodem.h"
#include "apixdbg.h"
#include "apirtc.h"

/* intermodule includes */
#include "rtc.h"
#include "coredbg.h"
#include "enqutils.h"


#ifdef ENABLE_CALLER_ID_SUPPORT

#define MESSAGE_TYPE_SDMF               (0x04)
#define MESSAGE_TYPE_SDMF_MSG_WAITING   (0x06)         
#define MESSAGE_TYPE_MDMF               (0x80)
#define MESSAGE_TYPE_MDMF_MSG_WAITING   (0x82)  

/* SDMF call waiting has a fixed length of 3 */
#define SDMF_MSG_WAITING_DATA_LEN (3U)

/* Space for Message Type and Message Length bytes */
#define MESSAGE_HEADER_LENGTH   (2)
#define CALLER_ID_MESSAGE_LENGTH   (59)

/* General indexes into the message where info is found */
#define MESSAGE_TYPE_INDEX    (0)
#define MESSAGE_LENGTH_INDEX  (1)
#define MESSAGE_START_INDEX   (2)

/* Indexes specific to SDMF messages */
#define SDMF_MESSAGE_TIME_DATE_LEN  (8U)
#define SDMF_MESSAGE_DATE_INDEX     (2)
#define SDMF_MESSAGE_TIME_INDEX     (6)
#define SDMF_MESSAGE_NUMBER_INDEX   (10)

/* Identifies the Parameter Type in MDMF messages */
#define MDMF_PARAMETER_DATE                     (0x01)
#define MDMF_PARAMETER_NUMBER                   (0x02)
#define MDMF_PARAMETER_DIAL_NUMBER              (0x03)
#define MDMF_PARAMETER_REASON_NO_NUMBER         (0x04)
#define MDMF_PARAMETER_REASON_FOR_REDIRECTION   (0x05)
#define MDMF_PARAMETER_CALL_QUALIFIER           (0x06)
#define MDMF_PARAMETER_NAME                     (0x07)
#define MDMF_PARAMETER_REASON_NO_NAME           (0x08)
#define MDMF_PARAMETER_MSG_WAITING              (0x0B)

/* Min length of the date bytes */
#define MDMF_PARAMETER_DATE_MIN_LEN (8)

/* offsets within different parameters blocks in MDMF messages */
#define MDMF_INDEX_DATE_OFFSET   (0)
#define MDMF_INDEX_TIME_OFFSET   (4)
#define MDMF_DATE_TIME_LENGTH    (10)

/* the location of the start of the data */
#define MDMF_DATA_OFFSET         (2)

/* offset within a Number parameter block where the block length is located */
#define MDMF_INDEX_MESSAGE_TYPE_OFFSET      (0)
#define MDMF_INDEX_NUMBER_LENGTH_OFFSET     (1)

/* Used at the beginning of a name or number field to indicate Private or Out Of Area */
#define MESSAGE_SECTION_NO_CODE_FOUND (0)
#define MESSAGE_SECTION_PRIVATE       ('P')
#define MESSAGE_SECTION_OUT_OF_AREA   ('O')

/* The length of the data 59 as defined in the HDI - 1 for the message type and 1 for the length */
#define MAX_CALLER_ID_DATA_LEN  (CALLER_ID_MESSAGE_LENGTH - MESSAGE_HEADER_LENGTH)

/* array size * 2 for compression */
#define MAX_CALLER_ID_NUMBER_COMPRESSED_STORAGE_SIZE    (MAX_CALLER_ID_NUMBER_SIZE * 2U)

/* The max len of the reason string */
#define MAX_CALLER_ID_REASON_LEN (10)

/* call waiting indicator bytes */
#define SDMF_CALLER_ID_MSGWAITING_ON_INDICATOR  (0x42U)
#define SDMF_CALLER_ID_MSGWAITING_OFF_INDICATOR (0x6FU)

#define MDMF_CALLER_ID_MSGWAITING_ON_INDICATOR  (0xFFU)
#define MDMF_CALLER_ID_MSGWAITING_OFF_INDICATOR (0x00U)

STATUS CreateCallerIDPayload(PL_CALLER_ID_DETAILS *api_pl_ptr,
                             HDI_PL_CALLER_ID_DETAILS *hdi_pl_ptr);

/******************************************************************************
 *
 *  Function Name : StorePackedNumber
 *  Description   : compresses and stores an ASCII string of numbers in the API
 *                : payload.  e.g. the string "1, 2", is stored as 0x12
 *                : Terminates with either 0xXF, 0xFF or 0xXX, 0xFF; where X is 0-9
 *                : depending on whether the string length is odd or even respectively
 *  Parameters    : dest - a pointer to the API payload structure
 *                : source - a pointer to the number string to be stored
 *                : source_length - the length of the source buffer
 *                : dest_length - the length of the destination buffer
 *  Returns       : void
 *
 *****************************************************************************/
static UBYTE StorePackedNumber(UBYTE *dest, UBYTE *source, UBYTE dest_length, UBYTE source_length)
{
   UBYTE length_converted;

   /* initialise output buffer */
   /* NOTE: need to do this here for case where DIALLED number is Overwritten */
   memset (dest, NUMBER_TERMINATOR_BYTE_WIDE, dest_length);

   /* pack the ASCII string as nibbles into the byte buffer */
   /* NOTE an odd number leaves the last lo nibble untouched (0xXF) */
   length_converted = AsciiPackNumber (source, dest, source_length);

   return length_converted;
}


 /*******************************************************************************
 *
 *  Function Name : ValidateNumber
 *  Description   : Check that the string provided is in the range of Ascii
 *                : digits.
 *  Parameters    : 
 *  data    IN      A pointer to the data to be checked
 *  data_len IN     The length of the data buffer to be checked.
 *                : 
 *  Returns       : OK is all of the string is digits.
 *                  ERROR if not.
 *
 *****************************************************************************/
static STATUS ValidateNumber (UBYTE *data, UBYTE data_len)
{
   UBYTE indx;
   STATUS status_val = OK;
   
    for (indx = 0; indx < data_len; indx++)
    {
      /* is not a number */
      if (((data[indx] >= '0') && (data[indx] <= '9')) != TRUE)
      {
         status_val = ERROR;
         break;
      }
    }
   
    return status_val;
}

/*******************************************************************************
 *
 *  Function Name : FindReasonInMessage
 *  Description   : Find the reason byte in the reason string.
 *                : 
 *  Parameters    : 
 *  data IN         The string to be searched for the reason
 *  data_len IN     The length to search the data buffer
 *  reason OUT      The reason that was found or 0 (just cleared).
 *
 *  Returns       : OK if a reason is found else error
 *
 *****************************************************************************/
static STATUS FindReasonInMessage (UBYTE *data, UBYTE data_len, UBYTE *reason)
{
    UBYTE indx;
    STATUS status_val = ERROR;

    for (indx = 0; indx < data_len; indx++)
    {
        /* check for leading spaces */
        if  (data[indx] == ' ')
        {
            /* this is a valid leading character so keep looking */
        }
        else if (data[indx] == MESSAGE_SECTION_PRIVATE)
        {
            *reason = MESSAGE_SECTION_PRIVATE;
            status_val = OK;
            break;
        }
        else if (data[indx] == MESSAGE_SECTION_OUT_OF_AREA)
        {
            *reason = MESSAGE_SECTION_OUT_OF_AREA;
            status_val = OK;
            break;
        }
        else
        {
            /* non valid data so no reason code to return */
            *reason = MESSAGE_SECTION_NO_CODE_FOUND;
            status_val = ERROR;
            break;
        }
    }

    return (status_val);
}

 
 /*******************************************************************************
 *
 *  Function Name : CreateCallerIDPayload
 *  Description   : Creates an API payload structure for the Caller ID event from
 *                : the information given in the HDI payload passed. The HDI
 *                : payload's checksum is validated before the API payload is
 *                : created
 *  Parameters    : api_pl_ptr - a pointer to the API Caller ID payload
 *                  hdi_pl_ptr - a pointer to the HDI Caller ID payload
 *  Returns       : OK - if HDI payload's message checksum is correct
 *                : ERROR - if HDI payload's message checksum is incorrect
 *
 ******************************************************************************/
STATUS CreateCallerIDPayload(PL_CALLER_ID_DETAILS *api_pl_ptr,
                             HDI_PL_CALLER_ID_DETAILS *hdi_pl_ptr)
{
    STATUS status = ERROR;
    UBYTE message_type;
    UBYTE message_id_type;
    UBYTE message_data_length;  /* the length of the data in the message not including the two header bytes */
    UBYTE message_part_length; /* the length of the message part in a MDMF message */
    UBYTE number_offset;
    UBYTE number_length;
    UBYTE name_length;
    UBYTE indx;
    UBYTE reason;

    /* check for NULL pointers */
    if ( (api_pl_ptr != NULL) && (hdi_pl_ptr != NULL) )
    {
       /* All messages start with Message Type then Message size */
        
        /* get the message type */
        message_type = hdi_pl_ptr->message[MESSAGE_TYPE_INDEX];
        
        /* get the message length */
        message_data_length = hdi_pl_ptr->message[MESSAGE_LENGTH_INDEX];

        /* If the data indicates a length that has been truncated by the HDI message then restrict the length */
        if (message_data_length > MAX_CALLER_ID_DATA_LEN)
        {
            message_data_length = MAX_CALLER_ID_DATA_LEN;
        }

        /* initialise the api_pl structure to be empty */
        memset (api_pl_ptr->number, NUMBER_TERMINATOR_BYTE_WIDE, MAX_CALLER_ID_NUMBER_SIZE);
        memset (api_pl_ptr->name, NULL_CHAR_TERMINATOR, MAX_CALLER_ID_NAME_SIZE);
        memset (&api_pl_ptr->message_time, 0, sizeof (NDS_TIME));
        api_pl_ptr->flags = NO_FLAGS;
        
        /* copy the session tag straight through */
        api_pl_ptr->session_tag = hdi_pl_ptr->session_tag;
        CALLER_ID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateCallerIDPayload", "Caller ID Session Tag:0X%x",api_pl_ptr->session_tag));

        /*lint -e616 */
        switch (message_type)
        {
            case MESSAGE_TYPE_SDMF:
            {
               /* The SDMF message is of a fixed size and construct */
               /* 1        Message Type
                * 1        Message Length
                * 8        Time
                * 10 - 24  Number | 1 - 10 Reason
               */
                     CALLER_ID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateCallerIDPayload", "MESSAGE_TYPE_SDMF"));

               status = OK;

               /* if we have time block */
               if (message_data_length >= (SDMF_MESSAGE_TIME_DATE_LEN))
               {
                  /* TIME processing */
                  api_pl_ptr->message_time.mjd  = ConvertToMjd (&(hdi_pl_ptr->message[SDMF_MESSAGE_DATE_INDEX]));
                  api_pl_ptr->message_time.mutc = ConvertToMutc(&(hdi_pl_ptr->message[SDMF_MESSAGE_TIME_INDEX]));

                  /* The time supplied is local; the application expects UTC. */
                  ConvertLocalTimeToUtcTime(&api_pl_ptr->message_time);
               }
               else 
               {
                  status = ERROR;
               }

               /* at least one byte of the number */
               if (message_data_length >= (SDMF_MESSAGE_TIME_DATE_LEN + 1))
               {
                  /* Number processing */

                  /* Check for number */
                  if (ValidateNumber (&(hdi_pl_ptr->message[SDMF_MESSAGE_TIME_INDEX]), message_data_length - SDMF_MESSAGE_TIME_DATE_LEN) == OK)
                  {

                     /* Check the space for the number */
                     if ((message_data_length - SDMF_MESSAGE_TIME_DATE_LEN) >= MAX_CALLER_ID_NUMBER_COMPRESSED_STORAGE_SIZE)
                     {
                        /* Use the max size */
                        number_length = MAX_CALLER_ID_NUMBER_COMPRESSED_STORAGE_SIZE;
                     }
                     else
                     {
                        /* Use the actual size */
                        number_length = message_data_length - SDMF_MESSAGE_TIME_DATE_LEN;
                     }

                     /* store the max number of digits in the compressed string */
                     /* note the last digits are the most important */
                     StorePackedNumber(&(api_pl_ptr->number[0]), 
                                       &(hdi_pl_ptr->message[MDMF_DATA_OFFSET + message_data_length - number_length]), 
                                       MAX_CALLER_ID_NUMBER_SIZE,
                                       number_length  );
                  }
                  else 
                  {
                        number_length = message_data_length - SDMF_MESSAGE_TIME_DATE_LEN;
                        
                        if (number_length > MAX_CALLER_ID_REASON_LEN)
                        {
                            number_length = MAX_CALLER_ID_REASON_LEN;
                        }
                        /* Not a valid number so must be a reason so search for the Reason */
                        status = FindReasonInMessage (&(hdi_pl_ptr->message[SDMF_MESSAGE_NUMBER_INDEX]), 
                            number_length, 
                            &reason);
                        
                        if (status == OK)
                        {
                            if (reason == MESSAGE_SECTION_PRIVATE)
                            {
                                api_pl_ptr->flags    |= CALLER_ID_NUMBER_PRIVATE_FLAG;
                                api_pl_ptr->number[0] = CALLER_ID_PRIVATE;
                            }
                            else if (reason == MESSAGE_SECTION_OUT_OF_AREA)
                            {
                                api_pl_ptr->flags    |= CALLER_ID_NUMBER_OUT_OF_AREA_FLAG;
                                api_pl_ptr->number[0] = CALLER_ID_OUT_OF_AREA;
                            }
                        }
                    }
               }
               else
               {
                  status = ERROR;
                  break;
               }

            }
            break;
                
            case MESSAGE_TYPE_SDMF_MSG_WAITING:
            {
                     CALLER_ID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateCallerIDPayload", "MESSAGE_TYPE_SDMF_MSG_WAITING"));
			
                if (message_data_length == SDMF_MSG_WAITING_DATA_LEN)
                {
                    status = ERROR;

                    /* If the three data bytes are all 0x42 the this is a call waiting ON indicator */
                    if (hdi_pl_ptr->message[2] == SDMF_CALLER_ID_MSGWAITING_ON_INDICATOR )
                    {
                        if ((hdi_pl_ptr->message[3] == SDMF_CALLER_ID_MSGWAITING_ON_INDICATOR ) && 
                            (hdi_pl_ptr->message[4] == SDMF_CALLER_ID_MSGWAITING_ON_INDICATOR ))
                        {
                            status = OK;
                            api_pl_ptr->flags |= CALLER_ID_MSG_WAITING_FLAG;
                            api_pl_ptr->flags |= CALLER_ID_MSG_WAITING_ON_FLAG;
                        }
                    }
                    /* If the three data bytes are all 0x6F the this is a call waiting OFF indicator */
                    else if  (hdi_pl_ptr->message[2] == SDMF_CALLER_ID_MSGWAITING_OFF_INDICATOR)
                    {
                        if ((hdi_pl_ptr->message[3] == SDMF_CALLER_ID_MSGWAITING_OFF_INDICATOR) && 
                            (hdi_pl_ptr->message[4] == SDMF_CALLER_ID_MSGWAITING_OFF_INDICATOR))
                        {
                            status = OK;
                            api_pl_ptr->flags |= CALLER_ID_MSG_WAITING_FLAG;
                        }
                    }
                }
                else 
                {
                    status = ERROR;
                }
                
            }
            break;
            
            case MESSAGE_TYPE_MDMF:
                     CALLER_ID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateCallerIDPayload", "MESSAGE_TYPE_MDMF"));
            case MESSAGE_TYPE_MDMF_MSG_WAITING:
            {
                     CALLER_ID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateCallerIDPayload", "MESSAGE_TYPE_MDMF_MSG_WAITING"));
                /* default to OK */
                status = OK;
                
                /* note: 'indx' is changed in the loop */
                for (indx = MESSAGE_START_INDEX; indx <= message_data_length; )
                {

                    /* get the data length and packet type */
                    message_id_type     = hdi_pl_ptr->message[indx + MDMF_INDEX_MESSAGE_TYPE_OFFSET];
                    message_part_length = hdi_pl_ptr->message[indx + MDMF_INDEX_NUMBER_LENGTH_OFFSET];

                    indx += MDMF_DATA_OFFSET;

                    /* Ensure we do not indx past the end of the buffer */
                    if ((indx + message_part_length) > CALLER_ID_MESSAGE_LENGTH)
                    {
                      message_part_length = CALLER_ID_MESSAGE_LENGTH - indx;
                    }

                    /* process depending upon parameter type */
                    switch (message_id_type)
                    {
                        case MDMF_PARAMETER_DATE:
                        {
                            CALLER_ID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateCallerIDPayload", "MDMF_PARAMETER_DATE"));

                            /* check that we have enough data to get a date */
                            if (message_part_length >= MDMF_PARAMETER_DATE_MIN_LEN)
                            {
                                api_pl_ptr->message_time.mjd = 
                                ConvertToMjd(&(hdi_pl_ptr->message[indx + MDMF_INDEX_DATE_OFFSET]));
                                api_pl_ptr->message_time.mutc =
                                        ConvertToMutc(&(hdi_pl_ptr->message[indx + MDMF_INDEX_TIME_OFFSET]));

                                /* The time supplied is local; the application expects UTC. */
                                ConvertLocalTimeToUtcTime(&api_pl_ptr->message_time);
                            }
                            else 
                            {
                                status = ERROR;
                            }

                            /* skip to next available data position in the message */
                            indx += message_part_length;
                    }
                    break;
                        
                        case MDMF_PARAMETER_DIAL_NUMBER:
                            CALLER_ID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateCallerIDPayload", "MDMF_PARAMETER_DIAL_NUMBER"));


                            /* the number needed to dial for the user to call back*/
                            /* Use this if the actual MDMF_PARAMETER_NUMBER has   */
                            /* not already been decoded. If so then ignore it as  */
                            /* there is nowhere to store it.                      */
                            /* NOTE: If this arrives first a future               */
                            /*       MDMF_PARAMETER_NUMBER will overwrite !!      */

                            if (api_pl_ptr->number[0] != NUMBER_TERMINATOR_BYTE_WIDE)
                            {
                              indx += message_part_length;
                              break;
                            }
                            /* ELSE fall through and handle as legit number */

                    case MDMF_PARAMETER_NUMBER:
                     CALLER_ID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateCallerIDPayload", "MDMF_PARAMETER_DIAL_NUMBER"));
  
                       /* The normal number delivered by the Caller ID */
                       {
                          /* Check for number */
                          if (ValidateNumber (&(hdi_pl_ptr->message[indx]), message_part_length) == OK)
                          {
                             /* Check the storage space for the number */
                             if (message_part_length >= MAX_CALLER_ID_NUMBER_COMPRESSED_STORAGE_SIZE)
                             {
                                /* Use the max size posable */
                                number_length = MAX_CALLER_ID_NUMBER_COMPRESSED_STORAGE_SIZE;
                             }
                             else
                             {
                                /* Use the actual size */
                                number_length = message_part_length;
                             }
                             
                             /* note the last digits are the most important */
                             number_offset = (indx + message_part_length) - number_length;
                             
                             /* store the max number of digits in the compressed string */
                             StorePackedNumber( &(api_pl_ptr->number[0]), 
                                                &(hdi_pl_ptr->message[number_offset]), 
                                                MAX_CALLER_ID_NUMBER_SIZE,
                                                number_length  ); 
                          }
                          
                          /* skip to next available data position in the message */
                          indx += message_part_length;
                       }
                       break;

                    case MDMF_PARAMETER_REASON_NO_NUMBER:
                        {
                            CALLER_ID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateCallerIDPayload", "MDMF_PARAMETER_REASON_NO_NUMBER"));
                            if (hdi_pl_ptr->message[indx] == MESSAGE_SECTION_PRIVATE)
                            {
                                api_pl_ptr->flags |= CALLER_ID_NUMBER_PRIVATE_FLAG;

                                /* update the reason if no number has been processed */
                                if (api_pl_ptr->number[0] == NUMBER_TERMINATOR_BYTE_WIDE)
                                {
                                     api_pl_ptr->number[0] = CALLER_ID_PRIVATE;
                                }
                            }
                            else if (hdi_pl_ptr->message[indx] == MESSAGE_SECTION_OUT_OF_AREA)
                            {
                              api_pl_ptr->flags |= CALLER_ID_NUMBER_OUT_OF_AREA_FLAG;

                              /* update the reason if no number has been processed */
                              if (api_pl_ptr->number[0] == NUMBER_TERMINATOR_BYTE_WIDE)
                              {
                                 api_pl_ptr->number[0] = CALLER_ID_OUT_OF_AREA;
                              }
                            }

                            /* skip to next available data position in the message */
                            indx += message_part_length;
                        }
                        break;

                    case MDMF_PARAMETER_NAME:
                        {
                     CALLER_ID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateCallerIDPayload", "MDMF_PARAMETER_NAME"));
                            /* check for valid characters */

                            /* check for space in destination buffer */
                            if (message_part_length > MAX_CALLER_ID_NAME_SIZE)
                            {
                                /* restrict to max length */
                                name_length = MAX_CALLER_ID_NAME_SIZE;
                            }
                            else
                            {
                                name_length = message_part_length;
                            }

                            /* memcpy into the output buffer the name        */
                            /* Length only is copied - the buffer was cleared*/
                            /* to NULL_TERMINATOR earlier (SJB)              */
                            memcpy(api_pl_ptr->name, &hdi_pl_ptr->message[indx], name_length);

                            /* skip to next available data position in the message */
                            indx += message_part_length;
                        }
                        break;

                    case MDMF_PARAMETER_REASON_NO_NAME:
                       {
                     CALLER_ID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateCallerIDPayload", "MDMF_PARAMETER_REASON_NO_NAME"));
        
                          if (hdi_pl_ptr->message[indx] == MESSAGE_SECTION_PRIVATE)
                          {
                             api_pl_ptr->flags |= CALLER_ID_NAME_PRIVATE_FLAG;
                          }
                          else if (hdi_pl_ptr->message[indx] == MESSAGE_SECTION_OUT_OF_AREA)
                          {
                             api_pl_ptr->flags |= CALLER_ID_NAME_OUT_OF_AREA_FLAG;
                          }
                          
                          /* skip to next available data position in the message */
                          indx += message_part_length;
                       }
                       break;

                    case MDMF_PARAMETER_MSG_WAITING:
                     {
                     CALLER_ID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateCallerIDPayload", "MDMF_PARAMETER_MSG_WAITING"));
                        status = ERROR;

                        /* If the three data bytes are all 0x42 the this is a call waiting ON indicator */
                        if (hdi_pl_ptr->message[indx] == MDMF_CALLER_ID_MSGWAITING_ON_INDICATOR )
                        {
                           status = OK;
                           api_pl_ptr->flags |= CALLER_ID_MSG_WAITING_FLAG;
                           api_pl_ptr->flags |= CALLER_ID_MSG_WAITING_ON_FLAG;
                        }
                        else if  (hdi_pl_ptr->message[indx] == MDMF_CALLER_ID_MSGWAITING_OFF_INDICATOR)
                        {
                        /* If the three data bytes are all 0x6F the this is a call waiting OFF indicator */
                           status = OK;
                           api_pl_ptr->flags |= CALLER_ID_MSG_WAITING_FLAG;
                        }
                        else
                        {
                        }

                        /* skip to next available data position in the message */
                        indx += message_part_length;
                     }
                     break;

                    case MDMF_PARAMETER_REASON_FOR_REDIRECTION:
                     CALLER_ID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateCallerIDPayload", "MDMF_PARAMETER_REASON_FOR_REDIRECTION"));
                        /* reserved unknown construct */
                    case MDMF_PARAMETER_CALL_QUALIFIER:
                        /* indicates that the call is a toll call */
                        {
                     CALLER_ID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateCallerIDPayload", "MDMF_PARAMETER_CALL_QUALIFIER"));
  
                            /* these are valid message sections that we do not support */
                            /* skip to next available data position in the message */
                            indx += message_part_length;
                        }
                        break;

                    default:
                        {
                           /* Skip the whole message sub-section assuming  */
                           /* it is real but unrecognised                  */
                           indx += message_part_length;

                           /* NOTE: We can't easily infer an error and we are*/
                           /* supposed to carry on and try and decode the    */
                           /* remainder if possible spec 5.2.6.3 & 5.2.5.4.1 */
                        }
                        break;                                   

                    }   /* end of switch on hdi_pl_ptr->message[indx] */
                }   /* end of loop through message */
            }   /* end of processing for MESSAGE_TYPE_MDMF */
            break;
            
            default:
            {
                /* no other messages to process - status is set to ERROR by */
                /* default */
            }
            break;              
        }   /* end of switch on message_type */
        /*lint +e616 */
    } /* end of valid payload pointers */

    return (status);
}

#endif /* ENABLE_CALLER_ID_SUPPORT */
