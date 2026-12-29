#include <iostream>
#include <stdio.h>
#include <cstdlib>
#include <stdlib.h>
#include "initDataEnv.h"
#include <string.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <cerrno>


using namespace std;

int initDataEnv(char * fileName, char * listenPort)
{

	dataConnections dataConnect;
	int fd = 0;

	mode_t mode = S_IRUSR | S_IWUSR;

	printf("initDataEnv wykonano.........\n");

	if (listenPort == nullptr || *listenPort == '\0')
	{
		printf("Nieprawidłowy numer portu.\n");
		return -1;
	}

	for (int i = 0; i < (int)strlen(listenPort); i++)
	{
		if (listenPort[i] < '0' || listenPort[i] > '9')
		{
			printf("Nieprawidłowy numer portu.\n");
			return -1;
		}
	}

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

	fd = open(fileName, O_RDWR | O_CREAT | O_TRUNC | O_NOFOLLOW, mode);

	if (fd < 0)
	{
		printf("Nie można utworzyć pliku.\n");
		return -2;
	}
	
	if (fchmod(fd, mode) != 0)
	{
		close(fd);
		printf("Nie można utworzyć pliku.\n");
		return -2;
	}

	ssize_t writeCount = write(fd, (const void*)&dataConnect, sizeof(dataConnect));

	if (writeCount <= 0 || writeCount != sizeof(dataConnect))
	{
		printf("Nie można zapisać danych do pliku.\n");
		close(fd);
		return -2;
	}

	if (close(fd) != 0)
	{
		printf("Błąd zamykania pliku konfiguracji.\n");
		return -2;
	}

	printf("Dane zaostały zapisane do pliku %s.\n", fileName);
		
	

	return 0;
}