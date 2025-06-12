#ifndef _SSTSBUILDER_H
#define _SSTSBUILDER_H

#include "ABR.h"
#include "udpsender.h"
#include "AbrCommon.h"

#include <assert.h>
#include <fcntl.h>

#ifdef _WIN32
#include <Windows.h>
#else
#include <unistd.h>
#include <semaphore.h>
#include <sys/time.h>
#endif
#include <stdio.h>
#include <stdlib.h>


// Trickmode in progress flag
bool ss_trickmode = false;

void ss_flushContent();
void ss_turnToTS(const ABR_PES *const pes, FILE* dumpFile, int videoId, int audioId, UDP_SENDER_INFO udpSocket);

#endif  // #ifndef _SSTSBUILDER_H


