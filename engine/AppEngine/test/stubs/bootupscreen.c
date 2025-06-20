#include <stdio.h>
#include <stdint.h>
#include "type.h"

#define BOOTUP_SCREEN_SIZE (0)
const unsigned short bootup_screen_size = BOOTUP_SCREEN_SIZE;
const unsigned char bootup_screen[];


TAG              gMicrochaiFGArea;
TAG              gMicrochaiBGArea;

unsigned char    *gFDRUrl = NULL;
unsigned char    gAppName[] = {"test stubbed"};

uint8_t g_epge_comp_id = 0;
