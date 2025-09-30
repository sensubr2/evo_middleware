/******************************************************************************
	Copyright 	: NDS 2010. All rights reserved.
	Author 		: Ovidiu BELDIE
	Purpose 	: Random numbers utilities
	Created		: 11/03/2010
******************************************************************************/
#include <stdio.h>
#include "util_rnd.h"
#include "util_file.h"
#include "util_net.h"
#include "utils.h"
#ifdef _TEST_
#include "CUnit/Basic.h"
#endif

#define	RAND_FILE_NAME			"/dev/urandom"

/**
 *
 */
int rnd_generate_nb(int upper_limit){
	FILE* 	dev_urand;
	char	nb_byte_seq	[sizeof(int)];
	int		rnd_nb;

	memset(nb_byte_seq, 0, sizeof(int));
	TRY_NOT_EXPECT 	( (dev_urand = fopen(RAND_FILE_NAME, "r")), 		NULL, 			-1);
	TRY_EXPECT 		(fread(nb_byte_seq, 1, (sizeof(int)), dev_urand), 	(sizeof(int)),	-2);
	fclose(dev_urand);
	rnd_nb = net_conv_bytes_to_int(nb_byte_seq, sizeof(int));
	rnd_nb = (rnd_nb < 0) ? (-rnd_nb) : rnd_nb;
	rnd_nb %= (upper_limit + 1);
	return rnd_nb;
}

