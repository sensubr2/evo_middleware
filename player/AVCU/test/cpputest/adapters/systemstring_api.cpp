#include "systemstring.h"

#include <new>
#include <string>
#include <string.h>
#include <algorithm>

SYSTEM_STATUS SYSTEMSTRING_Create(const uint8_t         *encodedString,
        uint8_t               byteLength,
        SYSTEMSTRING_Encoding encoding,
        SYSTEMLANG_ISO639     language,
        bool                  clonable,
        SYSTEMSTRING_Handle   *handle)
{
    *handle = new std::string((const char *)encodedString);

    return SYSTEMSTRING_STATUS_OK;
}

SYSTEM_STATUS SYSTEMSTRING_CreateLong(const uint8_t         *encodedString,
        uint16_t              byteLength,
        SYSTEMSTRING_Encoding encoding,
        SYSTEMLANG_ISO639     language,
        bool                  clonable,
        SYSTEMSTRING_Handle   *handle)
{
    *handle = new std::string((const char *)encodedString);

    return SYSTEMSTRING_STATUS_OK;
}

SYSTEM_STATUS SYSTEMSTRING_GetBytes(SYSTEMSTRING_Handle handle,
        SYSTEMSTRING_Encoding encoding,
        uint32_t              maxLength,
        uint32_t              *actualLength,
        uint8_t               *buffer)
{
    std::string * p_string = static_cast<std::string *>(handle);

    *actualLength = std::min((uint32_t)(p_string->length()), maxLength);
    strncpy((char *)buffer,  p_string->c_str(), maxLength);

    return SYSTEMSTRING_STATUS_OK;
}

SYSTEM_STATUS SYSTEMSTRING_GetByteLength(SYSTEMSTRING_Handle handle,
        SYSTEMSTRING_Encoding encoding,
        uint32_t              *byteLength)
{
    std::string * p_string = static_cast<std::string *>(handle);

    *byteLength = p_string->length();

    return SYSTEMSTRING_STATUS_OK;
}

SYSTEM_STATUS SYSTEMSTRING_Destroy(SYSTEMSTRING_Handle handle)
{
    std::string * p_string = static_cast<std::string *>(handle);

    delete p_string;

    return SYSTEMSTRING_STATUS_OK;
}
