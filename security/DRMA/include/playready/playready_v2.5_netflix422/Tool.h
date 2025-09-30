/*
 * (c) 1997-2012 Netflix, Inc.  All content herein is protected by
 * U.S. copyright and other applicable intellectual property laws and
 * may not be copied without the express permission of Netflix, Inc.,
 * which reserves all rights.  Reuse of any of this content for any
 * purpose without the permission of Netflix, Inc. is strictly
 * prohibited.
 */

#include <string>
#include <vector>

#include <drmmanager.h>
#include <drmstrings.h>
#include <curl/curl.h>


/**
 *  @class TestTool TestTool.h
 *
 */
class Tool {
 public:
  
  static Tool *create();

  void findPlayReadyHeader(const DRM_WCHAR *f_pwszFileName, std::vector<uint8_t>& drmHeader);

  virtual ~Tool();
  
  /**
   * Generates a DRM challenge. The challenge data is stored in the
   * challenge argument.
   */
  DRM_RESULT generateChallenge(const std::vector<uint8_t>& systemSpecificData,
  						  std::vector<unsigned char>& challenge);
  
  /**
   * Stores the license in the DRM license store. The resulting
   * license object will be stored in the license container.
   */
  DRM_RESULT storeLicense(const std::vector<unsigned char>& data);
  
  /**
   * Clears the license from the store.
   */
  DRM_RESULT clearLicense();

  CURLcode getLicense(const std::vector<unsigned char>& challenge, std::vector<unsigned char>& license);

  DRM_CONST_STRING dstrDataStoreFile;

 private:
  
  Tool();

  void cleanup();

  /**
   * Code to extract DrmHeader out of content file.
   */
  void copyBytes(FILE* fp, unsigned char *header, unsigned int numBytes);  
  int compareUuid(const unsigned char* u1, const unsigned char* u2);
  void readUuid(FILE* fp, unsigned char* uuid);
  unsigned int getUint(FILE* fp);
  void seekFilePos(FILE* fp, int numBytes);
  unsigned int findBox(FILE* fp, const char* type);


  /**
   * Initialize DrmContext
   */
  DRM_RESULT initDrmContext();

  DRM_APP_CONTEXT *appContext;
  DRM_BYTE *appContextOpaqueBuffer;
  DRM_BYTE *pbRevocationBuffer;
};
