
extern	int	printf(char *format, ...);

/*  #include "MhwNetworkGenereConfig.e" */


int byte_order = 0x1;
/*
 * si BORDER == 0 => MSB first
 * si BORDER == 1 => LSB first
 */
#define BORDER ((*((char*)&byte_order)) == 0)

int	main(argc, argv)
int	argc;
char	**argv;
{
	printf("#ifndef	_MHWNETWORKCONFIG_H_\n");
	printf("#define	_MHWNETWORKCONFIG_H_\n");

	printf("\n/*\n");
	printf(" * ===================================================================\n");
	printf(" * Ce fichier est généré automatiquement, il ne doit pas être modifier\n");
	printf(" * ===================================================================\n");
	printf(" */\n");

	printf ("#define   NET_LITTLE_ENDIAN  1234    /* LSB first: i386, vax*/\n");
	printf ("#define   NET_BIG_ENDIAN     4321    /* MSB first: 68000, ibm, net */\n");

	if (BORDER)
	  printf("#define   NET_BYTE_ORDER      NET_BIG_ENDIAN\n");
	else
	  printf("#define   NET_BYTE_ORDER      NET_LITTLE_ENDIAN\n");


	printf("\n#ifndef	_GENERE_MHWNETWORK\n");

#if	(defined(_KERNEL))
	printf("#define	_KERNEL\n");
#else
	printf("#undef	_KERNEL\n");
#endif

#if	(defined(__BSD_VISIBLE))
	printf("#define	__BSD_VISIBLE\n");
#else
	printf("#undef	__BSD_VISIBLE\n");
#endif

#if	(defined(INET))
	printf("#define	INET\n");
#else
	printf("#undef	INET\n");
#endif

#if	(defined(__FreeBSD__))
	printf("#define	__FreeBSD__	%d\n", __FreeBSD__);
#else
	printf("#undef	__FreeBSD__\n");
#endif

#if	(defined(_MHW_MAXFILES))
	printf("#define	_MHW_MAXFILES	%d\n", _MHW_MAXFILES);
#else
	printf("#undef	_MHW_MAXFILES\n");
#endif

#if	(defined(NO_AUTH_FILES))
	printf("#define	NO_AUTH_FILES\n");
#else
	printf("#undef	NO_AUTH_FILES\n");
#endif

#if	(defined(ROUTING_TABLE))
	printf("#define	ROUTING_TABLE\n");
#else
	printf("#undef	ROUTING_TABLE\n");
#endif

#if   (defined(PORTABLE_CKSUM))
      printf("#define PORTABLE_CKSUM\n");
#else
      printf("#undef  PORTABLE_CKSUM\n");
#endif

	printf("#undef	ICMPPRINTFS\n");
#if !(defined (MODE_DEBUG))
	printf("#undef	NET_DEBUG\n");
#endif

#if	(defined(NO_MODEM))
	printf("#define	NO_MODEM\n");
#else
	printf("#undef	NO_MODEM\n");
#endif

	printf("#endif	/* _GENERE_MHWNETWORK */\n");
	printf("\n");
	printf("#endif	/* _MHWNETWORKCONFIG_H_ */\n");

	return(0);
}
