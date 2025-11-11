#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "ccl_bidid.h"
#include "settings.h"
#include "session.h"
#include "dictionary.h"
#include "protocol.h"

extern ccl_platform_t *gPlatformIf;
extern char *gCustomerKey;
extern int mHasInitialized;

/* Bid Id watermark */
#define CCL_BIDID_WATER_MARK "195dd"
/* Bid Id version */
#define CCL_BIDID_VERSION "01"
/* Bid Id Platform type */
#define CCL_BIDID_C_PLATFORM_TYPE "C"
/* Publisher Id/Customerkey length in Bid Id */
#define CCL_PUBLISHER_ID_LEN 4

/* Enum for Bid Id type*/
typedef enum {
    CCL_BIDID_CONTENT_ID,
    CCL_BIDID_CLIENT_ID,
    CCL_BIDID_CHANNEL_ID,
    CCL_BIDID_SESSION_ID
} CCL_BIDID_TYPE_T;

void ccl_generate_bidid(const ccl_bidid_input_info_t *input,
                            const char *customer_key, const char *client_id,
                            const ccl_session_t *session, ccl_bidid_data_t *bidid_data);

ccl_bidid_gen_status_t get_bidid_header(const ccl_bidid_input_info_t *input, const char *customer_key,
                                                int id_count, char *bidid_header);
/* Get Bid Id body */
int get_bidid_body(const ccl_bidid_input_info_t *input, const char *client_id,
                   const ccl_session_t *session, char *bidid_body);

/* Get the Id data to be used in Bid Id body */
int get_id_entry(const char *id, const CCL_BIDID_TYPE_T id_type, char *bidid_body);

char* convert_bidid_to_dck_value(const char *bidid);

/* Creates the Bid Id and associates with session if session instance is available */
ccl_bidid_data_t ccl_create_bidid(ccl_session_t *session, const ccl_bidid_input_info_t *input)
{
    ccl_bidid_data_t bidid_data = {0};
    bidid_data.status = CCL_BIDID_EMPTY_RESULT;
    memset(bidid_data.bidid, 0x00, sizeof(char) * CCL_BIDID_MAX_SIZE);

    if (!mHasInitialized) {
        fprintf(stderr, "ccl_create_bidid: ccl_init has not been called or failed\n");
        return bidid_data;
    }

    if (NULL == gPlatformIf || NULL == gCustomerKey) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "ccl_create_bidid: error\n");
        return bidid_data;
    }

    /* Generate Bid Id */
    ccl_generate_bidid(input, gCustomerKey, ccl_get_client_id(),
                            session, &bidid_data);

    /* If session is available then associate Bid Id with video session */
    if (NULL != session) {
        char *dck_value = convert_bidid_to_dck_value(bidid_data.bidid);
        if (NULL != dck_value) {
            ccl_session_set_bidid(session, dck_value);
            free(dck_value);
        }
    }

    return bidid_data;
}

/* Generate Bid Id */
void ccl_generate_bidid(const ccl_bidid_input_info_t *input,
                            const char *customer_key, const char *client_id,
                            const ccl_session_t *session, ccl_bidid_data_t *bidid_data)
{
    int pos = 0;
    char temp[17] = {0};
    char bidid_body[CCL_BIDID_MAX_SIZE] = {0};
    char bidid_header[CCL_BIDID_MAX_SIZE] = {0};

    /* Create Bid Id body */
    int id_count = get_bidid_body(input, client_id, session, bidid_body);

    /* Create Bid Id header */
    ccl_bidid_gen_status_t gen_status = get_bidid_header(input, customer_key,
                                                        id_count, bidid_header);
    if(CCL_BIDID_GEN_SUCCESS != gen_status) {
        /* Check the error and return accordingly */
        if(CCL_BIDID_EMPTY_RESULT == gen_status) {
            bidid_data->status = CCL_BIDID_EMPTY_RESULT;
            strncpy(bidid_data->bidid, "1", CCL_BIDID_MAX_SIZE);
            ccl_console_log(CCL_LOG_LEVEL_ERROR, "ccl_generate_bidid: empty result\n");
        }else if (CCL_BIDID_CUSTOMER_KEY_INVALID == gen_status) {
            bidid_data->status = CCL_BIDID_CUSTOMER_KEY_INVALID;
            strncpy(bidid_data->bidid, "4", CCL_BIDID_MAX_SIZE);
            ccl_console_log(CCL_LOG_LEVEL_ERROR, "ccl_generate_bidid: invalid customer key\n");
        }
        return;
    }

    /* Copy watermark */
    memcpy(&bidid_data->bidid[pos], CCL_BIDID_WATER_MARK, 5);
    pos += 5;
    /* Copy Bid Id version */
    memcpy(&bidid_data->bidid[pos], CCL_BIDID_VERSION, 2);
    pos += 2;
    /* Copy Bid Id header length */
    snprintf(temp, 17, "%02x", (int)strlen(bidid_header));
    memcpy(&bidid_data->bidid[pos], temp, 2);
    pos += 2;
    /* Copy Bid Id header */
    memcpy(&bidid_data->bidid[pos], bidid_header, strlen(bidid_header));
    pos += strlen(bidid_header);
    /* Copy Bid Id body */
    memcpy(&bidid_data->bidid[pos], bidid_body, strlen(bidid_body));
    pos += strlen(bidid_body);
    bidid_data->bidid[pos] = '\0';

    /* Set Bid Id status */
    bidid_data->status = CCL_BIDID_GEN_SUCCESS;

    return;
}

/* Get Bid Id header */
ccl_bidid_gen_status_t get_bidid_header(const ccl_bidid_input_info_t *input, const char *customer_key,
                                        const int id_count, char *bidid_header)
{
    ccl_bidid_gen_status_t gen_status = CCL_BIDID_GEN_SUCCESS;
    char c_stream_type = 'U';
    char platform_type[] = CCL_BIDID_C_PLATFORM_TYPE;
    int pos = 0;
    char temp[17] = {0};

    memset(bidid_header, 0x00, sizeof(char) * CCL_BIDID_MAX_SIZE);

    /* Get the stream type character */
    switch (input->stream_type) {
        case CCL_BIDID_STREAM_TYPE_UNKNOWN:
        c_stream_type = 'U';
        break;
        case CCL_BIDID_STREAM_TYPE_VOD:
        c_stream_type = 'V';
        break;
        case CCL_BIDID_STREAM_TYPE_LIVE:
        c_stream_type = 'L';
        break;
        case CCL_BIDID_STREAM_TYPE_DVR:
        c_stream_type = 'D';
        break;
        case CCL_BIDID_STREAM_TYPE_LIVE_LINEAR:
        c_stream_type = 'R';
        break;
        case CCL_BIDID_STREAM_TYPE_CATCHUP:
        c_stream_type = 'C';
        break;
    }

    /* Check if any of the Id's/Keys are present */
    if(0 == id_count && c_stream_type == 'U') {
        return CCL_BIDID_EMPTY_RESULT;
    }

    /* Check if customerkey/publisherId is valid */
    if(NULL != customer_key && strlen(customer_key) >= CCL_PUBLISHER_ID_LEN) {
        int customer_key_len = (int)strlen(customer_key);
        strncpy(&bidid_header[pos], &customer_key[customer_key_len - CCL_PUBLISHER_ID_LEN],
                CCL_PUBLISHER_ID_LEN);
        pos += 4;
    } else {
        return CCL_BIDID_CUSTOMER_KEY_INVALID;
    }

    /* Add Bid Id header values */
    bidid_header[pos++] = platform_type[0];
    bidid_header[pos++] = c_stream_type;
    snprintf(temp, 17, "%01x", id_count);
    bidid_header[pos++] = temp[0];
    bidid_header[pos++] = '\0';

    return gen_status;
}

/* Get Bid Id body */
int get_bidid_body(const ccl_bidid_input_info_t *input, const char *client_id,
                   const ccl_session_t *session, char *bidid_body)
{
    int id_count = 0, result;
    int pos = 0;

    memset(bidid_body, 0x00, sizeof(char) * CCL_BIDID_MAX_SIZE);

    /* Check for content Id */
    if (NULL != input && NULL != input->content_id && strlen(input->content_id) > 0) {
        result = get_id_entry(input->content_id, CCL_BIDID_CONTENT_ID, &bidid_body[pos]);
        pos = (int)strlen(bidid_body);
        if (CCL_SUCCESS == result) {
            id_count++;
        }
    }

    /* Check for client Id */
    if (NULL != client_id && strlen(client_id) > 0) {
        result = get_id_entry(client_id, CCL_BIDID_CLIENT_ID, &bidid_body[pos]);
        pos = (int)strlen(bidid_body);
        if (CCL_SUCCESS == result) {
            id_count++;
        }
    }

    /* Check for channel Id */
    if (NULL != input && NULL != input->channel_id && strlen(input->channel_id) > 0) {
        result = get_id_entry(input->channel_id, CCL_BIDID_CHANNEL_ID, &bidid_body[pos]);
        pos = (int)strlen(bidid_body);
        if (CCL_SUCCESS == result) {
            id_count++;
        }
    }

    /* Check for session Id */
    if (NULL != session) {
        unsigned int session_id = session->session_id;
        unsigned char session_buf[5];
        session_buf[0] = (session_id >> 24)& 0xFF;
        session_buf[1] = (session_id >> 16) & 0xFF;
        session_buf[2] = (session_id >> 8) & 0xFF;
        session_buf[3] = session_id & 0xFF;
        session_buf[4] = '\0';
        result = get_id_entry((char *)session_buf, CCL_BIDID_SESSION_ID, &bidid_body[pos]);
        pos = (int)strlen(bidid_body);
        if (CCL_SUCCESS == result) {
            id_count++;
        }
    }

    return id_count;
}

/* Get the Id data to be used in Bid Id body */
int get_id_entry(const char *id, const CCL_BIDID_TYPE_T id_type, char *bidid_body)
{
    int result = CCL_ERROR;
    char hash_msg[CCL_BIDID_MAX_SIZE] = {0};
    unsigned char base64_msg[CCL_BIDID_MAX_SIZE] = {0};
    int length = 0, pos = 0;
    char char_id_type, temp[17] = {0};

    if (NULL == id || strlen(id) == 0) {
        return result;
    }

    /* Compute SHA1 hash */
    if(NULL != gPlatformIf && NULL != gPlatformIf->crypto_funcs.generate_hash) {
        length = gPlatformIf->crypto_funcs.generate_hash(CCL_HASH_SHA1, (unsigned char*)id,
                                    (int)strlen(id), (unsigned char*)hash_msg, CCL_BIDID_MAX_SIZE);
        if(length <= 0 || length > CCL_BIDID_MAX_SIZE) {
            ccl_console_log(CCL_LOG_LEVEL_ERROR, "get_id_entry: hash sha1 invalid output length %d\n", length);
            return CCL_ERROR;
        }
    }

    /* Compute base64 conversion */
    if(NULL != gPlatformIf && NULL != gPlatformIf->base64_encode) {
        length = gPlatformIf->base64_encode((unsigned char*)hash_msg, length, (unsigned char*)base64_msg,
                                            CCL_BIDID_MAX_SIZE);
        if(length <= 0 || length > CCL_BIDID_MAX_SIZE) {
            ccl_console_log(CCL_LOG_LEVEL_ERROR, "get_id_entry: base64 invalid output length %d\n", length);
            return CCL_ERROR;
        }
    } else {
        length = ccl_base64_encode((unsigned char*)hash_msg, length,
                                    base64_msg, CCL_BIDID_MAX_SIZE);
        if(length <= 0 || length > CCL_BIDID_MAX_SIZE) {
            ccl_console_log(CCL_LOG_LEVEL_ERROR, "get_id_entry: CCL base64 invalid output length %d\n", length);
            return CCL_ERROR;
        }
    }

    /* Replace '+' and '/' with '-' and '_' to make it URL SAFE */
    /* As per RFC 4648 Section 5                                */
    for(int i = 0; i < length; i++) {
        if(base64_msg[i] == '+') {
            base64_msg[i] = '-';
        } else if(base64_msg[i] == '/') {
            base64_msg[i] = '_';
        }
    }

    /* Remove padding */
    for (int i = length -1; base64_msg[i] == '=' && i >= 0; i--) {
        base64_msg[i] = '\0';
        length--;
    }

    /* Convert the Id conversion to lowercase */
    for(int i = 0; i < length; i++){
        base64_msg[i] = (unsigned char)tolower(base64_msg[i]);
    }

    /* Session Id is restricted to 16 bytes only */
    if (id_type == CCL_BIDID_SESSION_ID) {
        length = 16;
    }

    /* Get the character for Id type */
    switch (id_type) {
        case CCL_BIDID_CONTENT_ID:
        char_id_type = 'A';
        break;
        case CCL_BIDID_CLIENT_ID:
        char_id_type = 'B';
        break;
        case CCL_BIDID_CHANNEL_ID:
        char_id_type = 'C';
        break;
        case CCL_BIDID_SESSION_ID:
        char_id_type = 'D';
        break;
    }

    /* Copy Id data to Id entry */
    strncpy(&bidid_body[pos++], &char_id_type, 1);
    snprintf(temp, 17, "%02x", length);
    memcpy(&bidid_body[pos], temp, 2);
    pos += 2;
    memcpy(&bidid_body[pos], (char*)base64_msg, length);
    pos += length;
    bidid_body[pos] = '\0';

    return CCL_SUCCESS;
}

/* Associate Conviva Bid Id with video session */
ccl_bidid_associate_status_t ccl_session_associate_bidid(ccl_session_t *session,
                                                    const char *bidid)
{
    char buf[CCL_BUFSIZE];

    if (!mHasInitialized) {
        fprintf(stderr, "ccl_session_associate_bidid: ccl_init has not been called or failed\n");
        return CCL_BIDID_SDK_UNINITIALIZED;
    }

    if (NULL != session) {
        /* Obtain DCK value from Bid Id */
        char *dck_value = convert_bidid_to_dck_value((char*)bidid);
        if (NULL != dck_value && strlen(dck_value) > 0) {
            /* Set the DCK value with the video session */
            ccl_session_set_bidid(session, dck_value);
            free(dck_value);
            return CCL_BIDID_ASSOCIATE_SUCCESS;
        }
        snprintf(buf, sizeof(buf), "Invalid Bid Id during associate");
        ccl_session_log(session, "ERROR:", buf);
        return CCL_BIDID_INVALID_BIDID;
    }
    /* If session is not  */
    ccl_console_log(CCL_LOG_LEVEL_ERROR, "ccl_session_associate_bidid: invalid session\n");
    return CCL_BIDID_INVALID_SESSION_ID;
}

/* Convert Bid Id to DCK value */
char* convert_bidid_to_dck_value(const char *bidid) {
    /* Check for Bid Id string validity */
    if (NULL == bidid || strlen(bidid) == 0) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "convert_bidid_to_dck_value: invalid bidid\n");
        return NULL;
    }

    unsigned int bidid_length = (unsigned int)strlen(bidid);

    /* Allocate memory for DCK value */
    char *dck_value = (char *)malloc(sizeof(char) * (bidid_length+1));
    memset(dck_value, 0x00, sizeof(char) * (bidid_length + 1));
    if(bidid_length < 16 || strncmp(bidid, CCL_BIDID_WATER_MARK, 5)) {
        /* If DCK is error or invalid then copy bidid to dck_value */
        memcpy(dck_value, bidid, bidid_length+1);
        return dck_value;
    }

    /* Copy Bid Id header to DCK */
    strncpy(dck_value, bidid, 16);
    //char char_key_count = bidid[15];
    char char_key_count[2] = {0};
    char_key_count[0] = bidid[15];
    char_key_count[1] = '\0';
    int id_count = (int)strtol(char_key_count, NULL, 16);
    int pos = 16;
    int dck_pos = 16;

    /* Process all the Id's present in Bid Id */
    for (int i = 0; i < id_count  && (int)strlen(bidid) >= (pos+3); i++) {
        char id_type = bidid[pos];
        char c_id_len[3] = {0};
        c_id_len[2] = '\0';
        strncpy(c_id_len, &bidid[pos+1], 2);
        int id_len = (int)strtol(c_id_len, NULL, 16);

        /* Check for client Id and session Id. If present then remove them */
        if(id_type == 'B' || id_type == 'D') {
            dck_value[dck_pos] = bidid[pos];
            dck_value[dck_pos+1] = '0';
            dck_value[dck_pos+2] = '0';
            dck_pos += 3;
        } else {
            strncpy(&dck_value[dck_pos], &bidid[pos], id_len + 3);
            dck_pos += id_len + 3;
        }

        pos += (1+2+id_len);
    }

    dck_value[dck_pos] = '\0';

    return dck_value;
}
