
extern	int	printf(char *format, ...);

/*  #include "MhwNetwork_No_Mdm.c.e" */


int	main(argc, argv)
int	argc;
char	**argv;
{
	printf("#ifndef	_MHWNETWORK_NO_MDM_H_\n");
	printf("#define	_MHWNETWORK_NO_MDM_H_\n");

	printf("\n/*\n");
	printf(" * ===================================================================\n");
	printf(" * Ce fichier est généré automatiquement, il ne doit pas être modifier\n");
	printf(" * ===================================================================\n");
	printf(" */\n");

	printf("\n#ifndef	_GENERE_MHWNETWORK\n");

	printf("#define NO_MODEM\n");

	printf("#endif	/* _GENERE_MHWNETWORK */\n");

	printf("\n");
	printf("#endif	/* _MHWNETWORK_NO_MDM_H_ */\n");

	return(0);
}
