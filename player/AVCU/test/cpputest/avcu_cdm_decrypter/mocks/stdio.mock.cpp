#include "CppUTestExt/MockSupport.h"
#include "CacheFileSystemAccessorImpl.hpp"

extern "C" {
	#include <stdio.h>

    FILE *STDIO_MOCK_FOPEN(const char *pathname, const char *mode)
	{
        return (FILE*)mock("stdio").actualCall("fopen")
            .withParameter("pathname", pathname)
            .withParameter("mode", mode)
            .returnPointerValueOrDefault(NULL);
	}

	size_t STDIO_MOCK_FWRITE(const void *ptr, size_t size, size_t nmemb, FILE *stream)
	{
        return mock("stdio").actualCall("fwrite")
            .withStringParameter("ptr", (const char *)ptr)
            .withParameter("size", size)
            .withParameter("nmemb", nmemb)
            .withParameter("stream", stream)
        	.returnIntValueOrDefault(0);
	}

	size_t STDIO_MOCK_FREAD(void *ptr, size_t size, size_t nmemb, FILE *stream)
	{
		const char* buffer = (const char *)mock("stdio").getData("stringToReturnFromRead").getObjectPointer();

        if (buffer != NULL)
        {
            uint32_t n = std::min((size * nmemb), strlen(buffer) + 1);
            memcpy(ptr, buffer, n);
            ((char *)ptr)[n] = '\0';
        }

        return (size_t) mock("stdio").actualCall("fread")
            .withParameter("size", size)
            .withParameter("nmemb", nmemb)
            .withParameter("stream", stream)
        	.returnIntValueOrDefault(0);
	}

	int STDIO_MOCK_FCLOSE(FILE *fp)
	{
        return mock("stdio").actualCall("fclose")
            .withParameter("fp", fp)
            .returnIntValueOrDefault(0);
	}

	int STDIO_MOCK_FSEEK(FILE *stream, long offset, int whence)
	{
        return mock("stdio").actualCall("fseek")
            .withParameter("stream", stream)
            .withParameter("offset", offset)
            .withParameter("whence", whence)
            .returnIntValueOrDefault(0);
	}

    long STDIO_MOCK_FTELL(FILE *stream)
    {
        return (long) mock("stdio").actualCall("ftell")
            .withParameter("stream", stream)
            .returnIntValueOrDefault(0);
    }
    
}
