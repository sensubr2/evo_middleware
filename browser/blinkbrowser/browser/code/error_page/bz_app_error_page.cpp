/**********************************************************************
*
* Copyright (c) Cisco Systems Inc. 2015
*
* P R O P R I E T A R Y  &  C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with any other
* associated intellectual property rights are vested in Cisco Systems and may
* not be used except in accordance with the terms of the license that you have
* entered into with Cisco Systems Inc.. Use of this material without an express
* license from Cisco Systems Inc. shall be an infringement of copyright and any
* other intellectual property rights that may be incorporated with this
* material.
*
***********************************************************************
*
* Project Name     : blaze
* Task/Module Name :
* File Name        : bz_app_error_page.cpp
* Author           : Arun
* Description      : Custom error page implementation.
*
***********************************************************************/
#include "browser/code/error_page/bz_app_error_page.h"

#include <sstream>
#include <memory>

#include "browser/code/bz_app_browser_config.h"
#include "browser/code/log/bz_app_debug.h"
#include "browser/code/utils/bz_file_util.h"

#include "blaze/public/api/net_errors.h"
#include "blaze/public/api/url.h"
#include "blaze/public/api/webview.h"

namespace {
// Generte enumerations from the list.
enum {
// 0         1         2         3
// 01234567890123456789012345678901
//     error code         |error type
#define ERR_TYPE(error) (int32_t)(error >> 24)
#define ERR_CODE(error) (int16_t)(error & 0xffff)
#define ERR_VAL(type, code) (int32_t)((type << 24) | (0xffff & code))

#define ERR(name, type, code) ERR_##name = ERR_VAL(type, code),
#include "browser/code/error_page/generic_error_list.h"
#undef ERR
};

std::string GenericErrorToString(int error) {
  const char* error_str;
  switch (error) {
// Generate error string for debugging purpose.
#define ERR(name, type, code) \
    case ERR_ ## name : \
      error_str = # name; \
      break;
// TODO(rucgupta): In next refactoring remove the cpplint warning
#include "browser/code/error_page/generic_error_list.h"
#undef ERR
    default:
      error_str = "UNKNOWN";
  }

  std::stringstream error_string;
  error_string << "ERR_" << error_str << "("
               << ERR_TYPE(error) << "." << ERR_CODE(error)
               << ")";
  return error_string.str();
}

int ToGenericErrorCode(int error) {
  const struct {
    int error;
    int gen_error;
  }error_map[] = {
    {blaze::ERR_CONNECTION_REFUSED, ERR_CONNECTION_REFUSED},
    {blaze::ERR_CONNECTION_CLOSED, ERR_REMOTE_HOST_CLOSED},
    {blaze::ERR_NAME_NOT_RESOLVED, ERR_HOST_NOT_FOUND},
    {blaze::ERR_CONNECTION_TIMED_OUT, ERR_TIMEOUT},
    {blaze::ERR_CONNECTION_ABORTED, ERR_OPERATION_CANCELED},
    {blaze::ERR_SSL_HANDSHAKE_NOT_COMPLETED, ERR_SSL_HAND_SHAKE_FAILED},
    {blaze::ERR_TEMPORARILY_THROTTLED, ERR_TEMPORARY_NETWORK_FAILURE},
    {blaze::ERR_PROXY_CONNECTION_FAILED, ERR_PROXY_CONNECTION_REFUSED},
    {blaze::ERR_PROXY_AUTH_REQUESTED, ERR_PROXY_AUTHENTICATION_REQUIRED},
    {blaze::ERR_UNEXPECTED_PROXY_AUTH, ERR_PROXY_AUTHENTICATION_REQUIRED},
    {blaze::ERR_PROXY_AUTH_REQUESTED_WITH_NO_CONNECTION,
                                             ERR_PROXY_AUTHENTICATION_REQUIRED},
    {blaze::ERR_PROXY_AUTH_UNSUPPORTED, ERR_UNKNOWN_PROXY},
    {blaze::ERR_MANDATORY_PROXY_CONFIGURATION_FAILED, ERR_UNKNOWN_PROXY},
    {blaze::ERR_PROXY_CERTIFICATE_INVALID, ERR_UNKNOWN_PROXY},
    {blaze::ERR_HTTPS_PROXY_TUNNEL_RESPONSE, ERR_UNKNOWN_PROXY},
    // TODO(arunprasadr): Use once it is available
    // {blaze::ERR_PROXY_HTTP_1_1_REQUIRED, ERR_PROXY_NOT_FOUND},
    {blaze::ERR_NETWORK_ACCESS_DENIED, ERR_CONTENT_ACCESS_DENIED},
    {blaze::ERR_CONNECTION_FAILED, ERR_CONTENT_OPERATION_NOT_PERMITTED},
    {blaze::ERR_FILE_NOT_FOUND, ERR_CONTENT_NOT_FOUND},
    {blaze::ERR_MISSING_AUTH_CREDENTIALS, ERR_AUTHENTICATION_REQUIRED},
    {blaze::ERR_UNKNOWN_URL_SCHEME, ERR_PROTOCOL_UNKNOWN},
    {blaze::ERR_METHOD_NOT_SUPPORTED, ERR_PROTOCOL_INVALID_OPERATION},
    {blaze::ERR_INVALID_RESPONSE, ERR_PROTOCOL_FAILURE},
    {blaze::ERR_CERT_ERROR_IN_SSL_RENEGOTIATION,
                                          ERR_UNABLE_TO_GET_ISSUER_CERTIFICATE},
    {blaze::ERR_SSL_CLIENT_AUTH_SIGNATURE_FAILED,
                                   ERR_UNABLE_TO_DECRYPT_CERTIFICATE_SIGNATURE},
    {blaze::ERR_SSL_BAD_PEER_PUBLIC_KEY,
                                        ERR_UNABLE_TO_DECODE_ISSUER_PUBLIC_KEY},
    {blaze::ERR_CERT_CONTAINS_ERRORS, ERR_CERTIFICATE_SIGNATURE_FAILED},
    {blaze::ERR_CERT_DATE_INVALID, ERR_CERTIFICATE_NOT_YET_VALID},
    {blaze::ERR_CERT_INVALID, ERR_CERTIFICATE_EXPIRED},
    {blaze::ERR_CERT_REVOKED, ERR_CERTIFICATE_REVOKED},
    // TODO(arunprasadr): Use once it is available
    // {blaze::ERR_SSL_ERROR_INVALID_CA_CERTIFICATE, ERR_PATH_LENGTH_EXCEEDED},
    {blaze::ERR_FILE_PATH_TOO_LONG, ERR_PATH_LENGTH_EXCEEDED},
    {blaze::ERR_CERT_AUTHORITY_INVALID, ERR_CERTIFICATE_UNTRUSTED},
    {blaze::ERR_CERT_COMMON_NAME_INVALID, ERR_HOST_NAME_MISMATCH},
  };

  for (const auto& e : error_map) {
    if (e.error == error)
      return e.gen_error;
  }

  // Control will reach here only if we are not able to exactly map
  // Chromium error against Generic error. So, it is better to map to unknown
  // error categories according to error code's nature.
  //
  // Ranges:
  //     0- 99 System related errors
  //   100-199 Connection related errors
  //   200-299 Certificate errors
  //   300-399 HTTP errors
  //   400-499 Cache errors
  //   500-599 ?
  //   600-699 FTP errors
  //   700-799 Certificate manager errors
  //   800-899 DNS resolver errors

  // We know Blaze error code is always < 0. Convert to absolute value for
  // better readability.
  error = -error;
  // All unmapped values from system, connection, DNS resolver errors
  // are mapped to ERR_UNKNOWN_NETWORK.
  if ((error > 0 && error <= 99) ||
      (error >= 100 && error <= 199) ||
      (error >= 800 && error <= 899)) {
    return ERR_UNKNOWN_NETWORK;
  }

  // All unmaped values from HTTP error are mapped to ERR_UNKNOWN_CONTENT.
  if ((error >= 300 && error <= 399) || (error >= 400 && error <= 499) ||
      (error >= 600 && error <= 699)) {
    return ERR_UNKNOWN_CONTENT;
  }

  // All unmapped values from Certificate and Certificate manager errors are
  // mapped to ERR_UNKNOWN_SSL.
  if ((error >= 200 && error <= 299) || (error >= 700 && error <= 799)) {
    return ERR_UNKNOWN_CERT;
  }
  return ERR_UNKNOWN_NETWORK;
}

blaze::URL GetErrorPageBaseURL(const std::string& path, int type, int error,
                               const blaze::URL& failing_url,
                               const std::string& lang,
                               int extended_error_code) {
  // URL Format: error_page.html?errorCode=1.1&lang=eng&extendedErrorCode=-102
  //                &errorURL=http%3A//google.com
  // *errorURL is percentage encoded.
  std::stringstream base_url;
  if (path.empty()) {
    base_url << "data:default_error_page";
  } else {
    base_url << "file://" << path;
  }
  base_url << "?errorCode=" << type << "." << error;
  base_url << "&lang=" << lang;
  base_url << "&extendedErrorCode=" << extended_error_code;
  std::string encoded_failing_url;
  blaze::URL::EncodeURIComponent(failing_url.ToString(), &encoded_failing_url);
  base_url << "&errorURL=" << encoded_failing_url;
  return blaze::URL(base_url.str());
}

bool GetErrorPageContents(const std::string& file_path,
                          std::string* error_page_content) {
  if (file_path.empty()) {
    BZAPP_LOG() << "Error page file path is empty";
    return false;
  }

  size_t file_size;
  if (!BzFileUtil::GetFileSize(file_path, &file_size)) {
    BZAPP_ERR() << "Unable get error page file size. path:" << file_path;
    return false;
  }

  std::unique_ptr<char[]> contents(new char[file_size]);
  if (!contents.get()) {
    BZAPP_ERR() << "Unable to allocated memory, size:" << file_size
                << " path:" << file_path;
    return false;
  }

  if (!BzFileUtil::ReadAll(file_path, contents.get(), file_size)) {
    BZAPP_ERR() << "Unable to read contents of file. path:" << file_path;
    return false;
  }

  *error_page_content = std::string(contents.get(), file_size);
  return true;
}

// To show simple error page if project doesn't provided one.
void GetDefaultErrorPageContents(int error_code, const std::string& kind,
                                 const blaze::URL& failing_url,
                                 std::string* error_page_content) {
  std::stringstream error_body;
  error_body << "<body bgcolor=\'white\'>";
  error_body << "<h2>" << failing_url.ToString();
  error_body << " is not available due to " << kind << " error </h2>";

  // net and ssl error code will be always negative.
  if (error_code <= 0)
    error_body << "Error code:" << blaze::NetErrorToString(error_code);
  else
    error_body << "Error code:" << error_code;
  *error_page_content = error_body.str();
}

}  // namespace

// static
void BzAppErrorPage::Show(blaze::WebView* view, int bz_error_code,
                          const blaze::URL& failing_url, bool is_http_error,
                          int64_t http_error_body_len) {
  BZAPP_FUNC_TRACE0();
  // Show HTTP error only if server doesn't send any error body.
  if (is_http_error && http_error_body_len > 0) {
    BZAPP_LOG() << "Ignoring HTTP error. code:" << bz_error_code
                << " len:" << http_error_body_len;
    return;
  }

  std::string error_page_content;
  const std::string error_page_path = BzAppBrowserConfig::GetErrorPagePath();
  const std::string lang = BzAppBrowserConfig::GetCurrentISO639Language();
  int type, error;
  // Don't try to convert to generic error code for HTTP.
  if (is_http_error) {
    type = 3;
    error = bz_error_code;
  } else {
    int gen_error = ToGenericErrorCode(bz_error_code);
    type = ERR_TYPE(gen_error);
    error = ERR_CODE(gen_error);
    BZAPP_LOG() << "Blaze error " << blaze::NetErrorToString(bz_error_code)
                << "(" << error << ")"
                << " is converted to " << GenericErrorToString(gen_error);
  }
  blaze::URL base_url = GetErrorPageBaseURL(error_page_path, type, error,
                                            failing_url, lang, bz_error_code);
  if (!GetErrorPageContents(error_page_path, &error_page_content)) {
    BZAPP_LOG() << "Showing default error page due to non availability of "
                << "project custom error page";
    GetDefaultErrorPageContents(bz_error_code,
                                // It is ok to show SSL error as Network error
                                // in simple error page.
                                is_http_error ? "HTTP" : "Network", failing_url,
                                &error_page_content);
  }
  view->LoadDataWithBaseURL(base_url, error_page_content, "text/html",
                            failing_url);
}
