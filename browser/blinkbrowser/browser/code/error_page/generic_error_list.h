// Copyright (c) Cisco Systems Inc. 2015
//
// P R O P R I E T A R Y  &  C O N F I D E N T I A L
//
// The copyright of this code and related documentation together with any other
// associated intellectual property rights are vested in Cisco Systems and may
// not be used except in accordance with the terms of the license that you have
// entered into with Cisco Systems Inc.. Use of this material without an express
// license from Cisco Systems Inc. shall be an infringement of copyright and any
// other intellectual property rights that may be incorporated with this
// material.

// Format: ERR(error_name, error_type, error_code)
// error_type:
//        1. Network Error
//        2. SSL Error
//        3. HTTP Error*
// * HTTP error are not listed here. Refer
// http://en.wikipedia.org/wiki/List_of_HTTP_status_codes#4xx_Client_Error
// http://en.wikipedia.org/wiki/List_of_HTTP_status_codes#5xx_Server_Error

#ifndef BROWSER_CODE_ERROR_PAGE_GENERIC_ERROR_LIST_H_
#define BROWSER_CODE_ERROR_PAGE_GENERIC_ERROR_LIST_H_
// The remote server refused the connection (the server is not
// accepting requests)
ERR(CONNECTION_REFUSED, 1, 1)

// The remote server closed the connection prematurely, before the entire
// reply was received and processed
ERR(REMOTE_HOST_CLOSED, 1, 2)

// The remote host name was not found (invalid hostname)
ERR(HOST_NOT_FOUND, 1, 3)

// The connection to the remote server timed out
ERR(TIMEOUT, 1, 4)

// The operation was canceled via calls to abort() or close() before it was
// finished.
ERR(OPERATION_CANCELED, 1, 5)

// The SSL/TLS handshake failed and the encrypted channel could not be
// established.
ERR(SSL_HAND_SHAKE_FAILED, 1, 6)

// The connection was broken due to disconnection from the network, however
// the system has initiated roaming to another access point. The request should
// be resubmitted and will be processed as soon as the connection is
// re-established.
ERR(TEMPORARY_NETWORK_FAILURE, 1, 7)

// an unknown network-related error was detected
ERR(UNKNOWN_NETWORK, 1, 99)

// The connection to the proxy server was refused (the proxy server is not
// accepting requests)
ERR(PROXY_CONNECTION_REFUSED, 1, 101)

// The proxy server closed the connection prematurely, before the entire reply
// was received and processed
ERR(PROXY_CONNECTION_CLOSED, 1, 102)

// The proxy host name was not found (invalid proxy hostname)
ERR(PROXY_NOT_FOUND, 1, 103)

// The connection to the proxy timed out or the proxy did not reply in time to
// the request sent
ERR(PROXY_TIMEOUT, 1, 104)

// The proxy requires authentication in order to honour the request but did not
// accept any credentials offered (if any)
ERR(PROXY_AUTHENTICATION_REQUIRED, 1, 105)

// an unknown proxy-related error was detected
ERR(UNKNOWN_PROXY, 1, 199)

// The access to the remote content was denied (similar to HTTP error 401)
ERR(CONTENT_ACCESS_DENIED, 1, 201)

// The operation requested on the remote content is not permitted
ERR(CONTENT_OPERATION_NOT_PERMITTED, 1, 202)

// The remote content was not found at the server (similar to HTTP error 404)
ERR(CONTENT_NOT_FOUND, 1, 203)

// The remote server requires authentication to serve the content but the
// credentials provided were not accepted (if any)
ERR(AUTHENTICATION_REQUIRED, 1, 204)

// The request needed to be sent again, but this failed for example because the
// upload data could not be read a second time.
ERR(CONTENT_RESEND, 1, 205)

// an unknown error related to the remote content was detected
ERR(UNKNOWN_CONTENT, 1, 299)

// The Network Access API cannot honor the request because the protocol is
// not known
ERR(PROTOCOL_UNKNOWN, 1, 301)

// The requested operation is invalid for this protocol
ERR(PROTOCOL_INVALID_OPERATION, 1, 302)

// a breakdown in protocol was detected (parsing error, invalid or
// unexpected responses, etc.)
ERR(PROTOCOL_FAILURE, 1, 399)

// The issuer certificate could not be found
ERR(UNABLE_TO_GET_ISSUER_CERTIFICATE, 2, 1)

// The certificate signature could not be decrypted
ERR(UNABLE_TO_DECRYPT_CERTIFICATE_SIGNATURE, 2, 2)

// The public key in the certificate could not be read
ERR(UNABLE_TO_DECODE_ISSUER_PUBLIC_KEY, 2, 3)

// The signature of the certificate is invalid
ERR(CERTIFICATE_SIGNATURE_FAILED, 2, 4)

// The certificate is not yet valid
ERR(CERTIFICATE_NOT_YET_VALID, 2, 5)

// The certificate has expired
ERR(CERTIFICATE_EXPIRED, 2, 6)

// The certificate's not before field contains an invalid time
ERR(INVALID_NOT_BEFORE_FIELD, 2, 7)

// The certificate's not after field contains an invalid time
ERR(INVALID_NOT_AFTER_FIELD, 2, 8)

// The certificate is self-signed, and untrusted
ERR(SELF_SIGNED_CERTIFICATE, 2, 9)

// The root certificate of the certificate chain is self-signed, and untrusted
ERR(SELF_SIGNED_CERTIFICATE_IN_CHAIN, 2, 10)

// The issuer certificate of a locally looked up certificate could not be found
ERR(UNABLE_TO_GET_LOCAL_ISSUER_CERTIFICATE, 2, 11)

// No certificates could be verified
ERR(UNABLE_TO_VERIFY_FIRST_CERTIFICATE, 2, 12)

// Certificate failed
ERR(CERTIFICATE_REVOKED, 2, 13)

// One of the CA certificates is invalid
ERR(INVALID_CA_CERTIFICATE, 2, 14)

// The basicConstraints path length parameter has been exceeded
ERR(PATH_LENGTH_EXCEEDED, 2, 15)

// The supplied certificate is unsuitable for this purpose
ERR(INVALID_PURPOSE, 2, 16)

// The root CA certificate is not trusted for this purpose
ERR(CERTIFICATE_UNTRUSTED, 2, 17)

// The root CA certificate is marked to reject the specified purpose
ERR(CERTIFICATE_REJECTED, 2, 18)

// The current candidate issuer certificate was rejected because its subject
// name did not match the issuer name of the current certificate
ERR(SUBJECT_ISSUER_MISMATCH, 2, 19)

// The current candidate issuer certificate was rejected because its issuer
// name and serial number was present and did not match the authority key
// identifier of the current certificate
ERR(AUTHORITY_ISSUER_SERIAL_NUMBER_MISMATCH, 2, 20)

// The peer did not present any certificate
ERR(NO_PEER_CERTIFICATE, 2, 21)

// The host name did not match any of the valid hosts for this certificate
ERR(HOST_NAME_MISMATCH, 2, 22)

// SSL is not supported
ERR(NO_SSL_SUPPORT, 2, 23)

// The peer certificate is blacklisted
ERR(CERTIFICATE_BLACKLISTED, 2, 24)

// Unknown error - the errorcode is not specified
ERR(UNKNOWN_CERT, 2, -1)

#endif  // BROWSER_CODE_ERROR_PAGE_GENERIC_ERROR_LIST_H_
