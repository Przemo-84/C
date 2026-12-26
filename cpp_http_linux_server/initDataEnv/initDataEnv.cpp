#include <iostream>
#include <fstream>
#include <stdio.h>
#include <cstdlib>
#include <stdlib.h>
#include "initDataEnv.h"
#include <string.h>
#include <filesystem>
#include <cerrno>


using namespace std;

int initDataEnv(char * fileName, char * listenPort)
{

	dataConnections dataConnect;
	fstream pl;

	printf("initDataEnv wykonano.........\n");

	memset(&dataConnect, 0, sizeof(dataConnections));

	char* last;

	errno = 0;

	long port = strtol(listenPort, &last, 10);

	if (errno == ERANGE ||
		last == listenPort ||
		*last != '\0' ||
		port < 1 ||
		port > 65535)
	{
		printf("Nieprawidłowy numer portu.\n");
		return -1;
	}

	dataConnect.port = (int)port;

	pl.open(fileName, ios_base::in | ios_base::out | ios_base::binary | ios_base::trunc);

	if (!pl.fail())
	{

		pl.write((char*)&dataConnect, sizeof(dataConnections));
		pl.close();
		printf("Dane zostały zapisane do pliku  ' %s '", fileName);

		filesystem::permissions(
			fileName,
			filesystem::perms::owner_read | filesystem::perms::owner_write,
			filesystem::perm_options::replace
		);

	}
	else
	{
		printf("Nie można utworzyć pliku z konfiguracja");
		return -2;
	}

	return 0;
}