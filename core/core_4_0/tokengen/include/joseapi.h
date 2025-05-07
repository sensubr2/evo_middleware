
/**********************************************************************
 * *
 * * Copyright Synamedia, All rights reserved.
 * *
 * ***********************************************************************
 * *
 * *  Project Name               :  JOSE - JSON Object Signing & Encryption
 * *  Task/Module Name           :  JOSE
 * *  File Name                  :  joseapi.h
 * *  Author                     :  hnavilar@synamedia
 * *  Description                :  Interface for generating token and validation
 * *                                of the generated token using JOSE
 * *
 * **********************************************************************/

#include <stdbool.h>

// If user wants a specific configuration with which we need to generate the token
/*
typedef JOSE_CONFIG {
  int alg;
  int encrypting_alg;
  char* key;
  char* text;
} jose_config;

*/


// Error Values
typedef enum ERROR_VAL {
  JOSE_OK,
  JOSE_INVALID_ARG,
  JOSE_INVALID_TOKEN,
  JOSE_TIMEOUT_ERROR,
  JOSE_MEM_ERROR,
  JOSE_JSON_ERROR,
  JOSE_UNKNOWN_ERROR
} jose_error_code;



// Supported Encrypting Alg
// RSA, EC and Octet String (Symmetric)

// Initialize JOSE module
void JOSE_Initialize(void);


/**
 *  API for generating token with Default Values. The generated token
 *  will be given back as pointer to token.
 *  By default uses HS256 ENC with default KEY and text as
 *  device-id+TIme combination. This helps in validating with time also
 *
 *  Note: caller is responsible for freeing the buffer token.
 *
 *  \param[out]    This id will be used to identify the corresponding token
 *  \param[out]    pointer to buffer which has token
 *  \returns true  if it is able to generate the token
 *                 false otherwise.
 **/

bool JOSE_GenerateDefSymmitricToken(int * jid, char ** jtoken, int * jerr);

/**
 *  API for validating the token.
 *
 *  \param[in]     ID for which we need to validate token
 *  \param[in]     Whether to check if its with in time
 *  \param[out]    Error number if there is an error
 *  \returns true  if validation is successful
 *                 false otherwise.
 **/
bool JOSE_ValidateToken(int jid, char * token, bool timebound, int * jerr );
