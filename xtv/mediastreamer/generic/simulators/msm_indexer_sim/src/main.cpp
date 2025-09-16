#include "msm_indexer_sim.hpp"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <assert.h>

void PrintEntry(INDEXER_ENTRY *entry, char *prefix);

static const char * MENU = 
    "/********************************************/\n"
    "/* 1. Open file\n"
    "/* 2. Close file\n"
    "/* 3. Add sublicense\n"
    "/* 4. Get next sublicneses from packet\n"
    "/* 5. Get next sublicneses after packet\n"
    "/* 6. Get prev sublicneses before packet\n"
    "/* 7. Get prev sublicneses from packet\n"
    "/* 8. Exit\n"
    "/********************************************/\n";

static void* file_handle = NULL;


 void HandleOpen(void)
{
    char file_name_buff[65];
    file_name_buff[64] = 0x0;
    int elements_read;
    bool res;
    if (file_handle != NULL)
    {
	printf("Please close the current file before openning a new file\n");
	return;
    }
    printf("Please enter file name (maximum 64 characters, enter a dot to abort)\n");
    elements_read = scanf("%64s", file_name_buff);       
    if (elements_read == EOF || elements_read == 0 || strcmp(file_name_buff, ".") == 0)
    {
	printf("Aborting...\n");
	return;
    }
    res = MSM_INDEXER_SIM_SERVER::OpenLicense(&file_handle, file_name_buff, strlen(file_name_buff));
    if (!res)
    {
	printf("Failed to open file '%s'\n", file_name_buff);
	file_handle = NULL;
    }
    else
    {
	printf("Managed to open file '%s'\n", file_name_buff);
    }
}

void HandleClose(void)
{
    if (file_handle != NULL)
    {
	MSM_INDEXER_SIM_SERVER::CloseLicense(file_handle);
	file_handle = NULL;
	printf("Managed to close the file\n");
    }
    else
    {
	printf("Are you trying to fool me?! Please open a file first..\n");
    }
}


 void HandleExit(void)
{
    printf("Exiting...\n");
    exit(0);
}

 void HandleGetNextSublicensesFromPacket(void)
{
    int count;
    int elements_read;
    uint32_t from_packet_l;
    uint32_t from_packet_h;
    uint64_t from_packet;
    INDEXER_ENTRY *entries;
    uint16_t entries_returned_length;
    bool res;
    char prefix_buff[16];
    int i;
    if (file_handle == NULL)
    {
	printf("Are you trying to fool me?! Please open a file first..\n");
	return;
    }
    printf("Enter query params <count from_packet_l from_packet_h>\n");
    elements_read = scanf("%d %d %d", &count, &from_packet_l, &from_packet_h);
    if (elements_read == EOF || elements_read != 3)
    {
	printf("Failed to read query the parameters\n");
	return;
    }
    if (count == 0)
    {
	printf("Failed to read query the parameters, count equals zero\n");
	return;
    }
    from_packet = from_packet_h;
    from_packet = (from_packet<<32) + from_packet_l; 
    entries = (INDEXER_ENTRY*)malloc(sizeof(INDEXER_ENTRY)*count);
    res = MSM_INDEXER_SIM_SERVER::GetNextSublicensesFromPacket(
	file_handle, 
        from_packet,
        count,
        entries,
        &entries_returned_length);

    if (!res)
    {
	printf("Failed to read from file\n");
    }
    else
    {
	printf("Managed to read from file. Returned entries count =%d\n", entries_returned_length);
	for (i=0; i<entries_returned_length; i++)
	{
	    sprintf(prefix_buff, "<entry #%d> ", i);
	    PrintEntry(&entries[i], prefix_buff);
	}	
    }

    free (entries);
}


 void HandleGetNextSublicensesAfterPacket(void)
{
    int count;
    int elements_read;
    uint32_t after_packet_l;
    uint32_t after_packet_h;
    uint64_t after_packet;
    INDEXER_ENTRY *entries;
    uint16_t entries_returned_length;
    bool res;
    char prefix_buff[16];
    int i;
    if (file_handle == NULL)
    {
	printf("Are you trying to fool me?! Please open a file first..\n");
	return;
    }
    printf("Enter query params <count after_packet_l after_packet_h>\n");
    elements_read = scanf("%d %d %d", &count, &after_packet_l, &after_packet_h);
    if (elements_read == EOF || elements_read != 3)
    {
	printf("Failed to read query the parameters\n");
	return;
    }
    if (count == 0)
    {
	printf("Failed to read query the parameters, count equals zero\n");
	return;
    }

    after_packet = after_packet_h;
    after_packet = (after_packet<<32) + after_packet_l; 
    entries = (INDEXER_ENTRY*)malloc(sizeof(INDEXER_ENTRY)*count);
    res = MSM_INDEXER_SIM_SERVER::GetNextSublicensesAfterPacket(
	file_handle, 
        after_packet,
        count,
        entries,
        &entries_returned_length);
    if (!res)
    {
	printf("Failed to read from file\n");
    }
    else
    {
	printf("Managed to read from file. Returned entries count =%d\n", entries_returned_length);
	for (i=0; i<entries_returned_length; i++)
	{
	    sprintf(prefix_buff, "<entry #%d> ", i);
	    PrintEntry(&entries[i], prefix_buff);
	}	
    }
    free (entries);
}


void HandleGetPreviousSublicensesBeforePacket(void)
{
    int count;
    int elements_read;
    uint32_t before_packet_l;
    uint32_t before_packet_h;
    uint64_t before_packet;
    INDEXER_ENTRY *entries;
    uint16_t entries_returned_length;
    bool res;
    char prefix_buff[16];
    int i;
    if (file_handle == NULL)
    {
	printf("Are you trying to fool me?! Please open a file first..\n");
	return;
    }
    printf("Enter query params <count before_packet_l before_packet_h>\n");
    elements_read = scanf("%d %d %d", &count, &before_packet_l, &before_packet_h);
    if (elements_read == EOF || elements_read != 3)
    {
	printf("Failed to read query the parameters\n");
	return;
    }
    if (count == 0)
    {
	printf("Failed to read query the parameters, count equals zero\n");
	return;
    }

    before_packet = before_packet_h;
    before_packet = (before_packet<<32) + before_packet_l; 
    entries = (INDEXER_ENTRY*)malloc(sizeof(INDEXER_ENTRY)* count);
    res = MSM_INDEXER_SIM_SERVER::GetPreviousSublicensesBeforePacket(
	file_handle, 
        before_packet,
        count,
        entries,
        &entries_returned_length);
    if (!res)
    {
	printf("Failed to read from file\n");
    }
    else
    {
	printf("Managed to read from file. Returned entries count =%d\n", entries_returned_length);
	for (i=0; i<entries_returned_length; i++)
	{
	    sprintf(prefix_buff, "<entry #%d> ", i);
	    PrintEntry(&entries[i], prefix_buff);
	}	
    }
    free (entries);
}

 void HandleGetPreviousSublicensesFromPacket(void)
{
    int count;
    int elements_read;
    uint32_t from_packet_l;
    uint32_t from_packet_h;
    uint64_t from_packet;
    INDEXER_ENTRY *entries;
    uint16_t entries_returned_length;
    bool res;
    char prefix_buff[16];
    int i;
    if (file_handle == NULL)
    {
	printf("Are you trying to fool me?! Please open a file first..\n");
	return;
    }
    printf("Enter query params <count from_packet_l from_packet_h>\n");
    elements_read = scanf("%d %d %d", &count, &from_packet_l, &from_packet_h);
    if (elements_read == EOF || elements_read != 3)
    {
	printf("Failed to read query the parameters\n");
	return;
    }
    if (count == 0)
    {
	printf("Failed to read query the parameters, count equals zero\n");
	return;
    }

    from_packet = from_packet_h;
    from_packet = (from_packet<<32) + from_packet_l; 
    entries = (INDEXER_ENTRY*)malloc(sizeof(INDEXER_ENTRY)*count);
    res = MSM_INDEXER_SIM_SERVER::GetPreviousSublicensesFromPacket(
	file_handle, 
        from_packet,
        count,
        entries,
        &entries_returned_length);
    if (!res)
    {
	printf("Failed to read from file\n");
    }
    else
    {
	printf("Managed to read from file. Returned entries count =%d\n", entries_returned_length);
	for (i=0; i<entries_returned_length; i++)
	{
	    sprintf(prefix_buff, "<entry #%d> ", i);
	    PrintEntry(&entries[i], prefix_buff);
	}	
    }
    free (entries);
}


void HandleSetSublicenseAscii(void)
{
    unsigned int sublicense_len;
    int elements_read;
    char buff[17];
    uint32_t packet;
    bool res;
    buff[16] = 0x0;
    if (file_handle == NULL)
    {
	printf("Are you trying to fool me?! Please open a file first..\n");
	return;
    }
    printf("Enter sublicense length (maximum 16)\n");
    elements_read = scanf("%ud", &sublicense_len);
    if (sublicense_len > 16)
    {
	printf("Failed. Invalid sublicense length\n");
	return;
    }
    printf("Enter sublicense\n");
    scanf("%16s", buff);    
    if (strlen(buff) != sublicense_len)
    {
	printf("Failed. strlen(subliecnse) != %d\n", sublicense_len);
	return;
    }
    printf("Enter packet\n");
    scanf("%d", &packet);
    res = MSM_INDEXER_SIM_SERVER::SetSublicense(file_handle, packet, (uint8_t*)buff, sublicense_len);
    if (!res)
    {
	printf("Failed to set sublicense\n");	
    }
    else
    {
	printf("Managed to set sublicense\n");
    }
}


void PrintEntry(INDEXER_ENTRY *entry, char *prefix)
{
    int i;
    printf ("%spacket = %ld, time = %ld, sublicense_length = %d\n", 
	   prefix, 
	   entry->packet, 
	   entry->time,
	   entry->sublicense_length);
    printf ("%ssublicense: ", prefix);
    for (i=0; i<entry->sublicense_length; i++)
    {
	printf ("0x%X,", entry->sublicense[i]);
    }
    printf ("\n");
}


void HandleMainMenu(void)
{
    bool print_menu = true;
    int option;
    while(1)
    {
	if (print_menu)
	{
	    printf(MENU);
	}
	print_menu = true;
	printf("Choose option (1-9)\n");
	scanf("%d", &option);
	switch(option)
	{
	    case 1:
		HandleOpen();
		break;
	    case 2:
		HandleClose();
		break;
	    case 3:
		HandleSetSublicenseAscii();
		break;
	    case 4:
		HandleGetNextSublicensesFromPacket();
		break;
	    case 5:
		HandleGetNextSublicensesAfterPacket();
		break;
	    case 6:
		HandleGetPreviousSublicensesBeforePacket();
		break;
	    case 7:
		HandleGetPreviousSublicensesFromPacket();
		break;
	    case 8:
		HandleExit();
		break;
	    default:
		printf("Unknown option\n");
		print_menu = false;
		break;
	}
    }
}

int main(int argc, char *argv[])
{
    HandleMainMenu();
    return EXIT_SUCCESS;
}

int main_t(int argc, char *argv[])
{
    int i;
    char prefix_buff[16];
    void *handle = NULL;
    uint8_t sublicense[] = {0x65, 0x72, 0x65, 0x7a, 0x00};//"erez";
    bool res;
    INDEXER_ENTRY entries[10];
    uint16_t entries_returned_length;
    printf(MENU);
    HandleOpen();
    HandleSetSublicenseAscii();
    HandleGetNextSublicensesFromPacket();
    HandleClose();    

    res = MSM_INDEXER_SIM_SERVER::OpenLicense(&handle, "EREZ", 4);
    assert(res);

    res = MSM_INDEXER_SIM_SERVER::SetSublicense(handle, 0x0, sublicense, 0x5);
    assert(res);
    res = MSM_INDEXER_SIM_SERVER::SetSublicense(handle, 0x1000, sublicense, 0x5);
    assert(res);
    res = MSM_INDEXER_SIM_SERVER::SetSublicense(handle, 0x2000, sublicense, 0x5);
    assert(res);
    res = MSM_INDEXER_SIM_SERVER::SetSublicense(handle, 0x5000, sublicense, 0x5);
    assert(res);
    res = MSM_INDEXER_SIM_SERVER::SetSublicense(handle, 0x5500, sublicense, 0x5);
    assert(res);
    res = MSM_INDEXER_SIM_SERVER::SetSublicense(handle, 0x7500, sublicense, 0x5);
    assert(res);

    MSM_INDEXER_SIM_SERVER::CloseLicense(handle);
    assert(res);


    res = MSM_INDEXER_SIM_SERVER::OpenLicense(&handle, "EREZ", 4);
    assert(res);

//    res = MSM_INDEXER_SIM_SERVER::GetFirstAssignment(handle, &entry);
    res = MSM_INDEXER_SIM_SERVER::GetPreviousSublicensesBeforePacket(
	handle, 
        0x4000,
        10,
        entries,
        &entries_returned_length);
    assert(res);

    printf("entries_returned_length=%d\n", entries_returned_length);
    for (i=0; i<entries_returned_length; i++)
    {
	sprintf(prefix_buff, "<entry #%d> ", i);
	PrintEntry(&entries[i], prefix_buff);
    }

    res = MSM_INDEXER_SIM_SERVER::CloseLicense(handle);
    assert(res);


    HandleExit();
    return EXIT_SUCCESS;
}
