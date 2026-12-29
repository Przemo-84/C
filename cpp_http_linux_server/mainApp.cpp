#include <iostream>
#include <fstream>
#include <stdio.h>
#include <cstdlib>
#include <unistd.h>
#include <string.h>
#include <pthread.h>
#include <signal.h>
#include <sys/poll.h>
#include <chrono>
#include <map>
#include <limits>

#include<exception>


#define NITEMS(arr)  (sizeof((arr)) / sizeof((arr)[0]))


#ifndef DATA_CONECTIONS

    #include "headers/mainApp.h"

#endif

#ifndef HTTP_SERVER_CLSASS

    #include "httpServer/httpServer.h"

#endif


#ifndef SQL_MODULE_FUNCTIONS

    #include "sql_module/sql_module.h"

#endif



#include "initDataEnv/initDataEnv.h"


#ifndef ROOTER_FUNCS

#include "./httpServer/routerFunc.h"

#endif

#ifndef JSON_CONVERT_FUNCS

#include "./jsonConvert/jsonConv.h"

#endif


#define printRetCodeMessage(retCode)\
{                                                                                                                               \
    switch(retCode)                                                                                                             \
    {                                                                                                                           \
    case 1: printf("\033[22;32mNie udało się połączyć z bazą danych kod 1 - henv allloc handle error\n\n\033[22;0m"); break;    \
    case 2: printf("\033[22;32mNie udało się połączyć z bazą danych kod 2 - hdbc allloc handle error\n\n\033[22;0m"); break;    \
    case 3: printf("\033[22;32mNie udało się połączyć z bazą danych kod 3 - SqlDriverConnect error\n\n\033[22;0m"); break;   \
    case 0: printf("\033[22;36mPołączono się z bazą danych workin7_db\n\n\033[22;0m"); break;                                   \
    }                                                                                                                           \
};

using namespace std;

http_server * httpServer = NULL;

sql_module * sqlModule = NULL;

bool mainApp_close = false;

pthread_t mainApp_thread;

condition_variable time_cv;


int main(int argc, char* argv[])
{
    fstream pl;
    dataConnections dataConnect;  

    int retCode = 0;

    setlocale(LC_ALL, "");

   
    //std::map<std::string, std::string> datConnections_map;            // is used when config file is created in standard editor
    //char * dataConnections_fields[]{ (char*)"port"};
    
    int argIndex = 1, init_args_count = 2, run_args_count = 2;
    int dataConnect_argIndex = -1;


    char dataEnv[51];


    memset(&dataConnect, 0, sizeof(dataConnections));

    memset(dataEnv, 0, sizeof(dataEnv));

    printf("\033[22;31m");


    printf("\nlinux_http_server został uruchomiony............\n\n\033[0m");


    printf("\033[22;0m");


    if (argc < 2)
    {
        printf("Nie podano żadnego argumentu\n\n");
        printf("Możliwe polecienia to :\n\n");
        printf("  W celu ustawienia nowych parametrów dla programu\n");
        printf("      --initDataEnv [nazwa_pliku_do_zapisu] [port_nasluchiwania] \n\n");
        printf("  Uruchomienia programu\n");
        printf("      --dataEnv [nazwa_zapisanego_pliku]\n\n");

        printf("\033[22;31m");
        printf("\n\nlinux_http_server został zatrzymany............\n\n\033[0m");

        return -1;
    }

    if (argc > 2 && strlen(argv[2]) >= sizeof(dataEnv))
    {
        printf("\nPodano zbyd długą nazwę pliku\nMaksymalna długość nazwy pliku to 50 znaków\n\n");

        printf("\033[22;31m");
        printf("\n\nlinux_http_server został zatrzymany............\n\n\033[0m");
        return -1;
    }

    if (strcmp(argv[1], "--dataEnv") != 0)
    {
       
        if (strcmp(argv[argIndex], "--initDataEnv") == 0)
        {
            if (argc - 1 < argIndex + init_args_count)
            {
                printf("Podano za mało argumentów\nPoprawne wywołanie to:\n\n");
                printf("      --initDataEnv [nazwa_pliku_do_zapisu] [port_nasluchiwania]\n\n");
                cout.flush();
                return -1;
            }
            
            dataConnect_argIndex = argIndex + 1;
            argIndex += init_args_count;
        }
        else
        {
            printf("\033[22;0m");
            printf("\n\nNie podano odpowiedniego argumentu....\n\n");

            printf("\033[22;31m");
            printf("\n\nlinux_http_server został zatrzymany............\n\n\033[0m");

            cout.flush();

            return -1;
        }

        if (dataConnect_argIndex > 0)
            retCode = initDataEnv(argv[dataConnect_argIndex], argv[dataConnect_argIndex + 1]);
        
        printf("\033[22;31m");
        printf("\n\nlinux_http_server został zatrzymany............\n\n\033[0m");

        cout.flush();

        return retCode;
    }
    else
    {
        if (argc != run_args_count + 1)
        {
            printf("\nPodano nieprawidłową ilość argumentów\nPoprawne wywołanie to:\n--dataEnv [nazwa_pliku]\n\n");

            printf("\033[22;31m");
            printf("\n\nlinux_http_server został zatrzymany............\n\n\033[0m");
            return -1;
        }

        if (strcmp(argv[1], "--dataEnv") != 0)
        {
            printf("Podano nieprawidłowy argument\n\n");
            printf("  Uruchomienia programu\n");
            printf("      --dataEnv [nazwa_zapisanego_pliku]\n\n");
            return -1;
        }

        argIndex = 1;

        while (argIndex < argc)
        {
            if (strcmp(argv[argIndex], "--dataEnv") == 0)
            {
                strncpy(dataEnv, argv[argIndex + 1], sizeof(dataEnv) - 1);
            }

            argIndex += run_args_count;
        }

        pl.open(dataEnv, ios_base::in | ios_base::binary);

        if (pl.fail())
        {
            printf("\nNie można otworzyć pliku z konfiguracją.\n\n");

            printf("\033[22;31m");
            printf("\n\nlinux_http_server został zatrzymany............\n\n\033[0m");

            return -2;
        }

        /*---------------  Commited block code below is used to read configuration from file created in standard editor ------------------*/

        //char value[50];
        //int i = 0;

        //int dataConnections_items = sizeof(dataConnections_fields) / sizeof(char*);

        //while(!pl.eof())
        //{
        //    memset(value, 0, 50);
        //    pl.getline(value, 50);
        //    if(i < dataConnections_items && strcmp(value, "") != 0)
        //        datConnections_map[dataConnections_fields[i]] = value;
        //    i++;
        //}

        //dataConnect.port = atoi(datConnections_map["port"].c_str());


        /*---------------  Commited block code above is used to read configuration from file created in standard editor ------------------*/


        pl.seekg(0, ios_base::end);

        if (pl.tellg() !=
            static_cast<std::streamoff>(sizeof(dataConnections)))
        {
            pl.close();

            printf("Nieprawidłowy rozmiar pliku konfiguracji.\n");

            return -2;
        }

        pl.seekg(0, ios_base::beg);

        pl.read((char*)&dataConnect, sizeof(dataConnections));
      
        if (pl.gcount() != sizeof(dataConnections))
        {
            pl.close();

            printf("\nPlik danych jest uszkodzony lub nieprawidłowy zapis.\n\n");

            printf("\033[22;31m");
            printf("\n\nlinux_http_server został zatrzymany............\n\n\033[0m");

            return -2;
        }

        pl.close();

        if (dataConnect.port < 1 || dataConnect.port > 65535)
        {
            printf("Nieprawidłowy port w pliku konfiguracji.\n");

            return -2;
        }


        httpServer = new http_server();

        /*---------------  Commited block code below is used to initialize sql module for database ------------------*/

        //sqlModule = new sql_module(dataConnect.workin7_dataBase_host, dataConnect.workin7_dataBase_name, dataConnect.workin7_dataBase_user, dataConnect.workin7_dataBase_password, dataConnect.workin7_dataBase_port);

        //retCode = sqlModule->initConnection();
        //printRetCodeMessage(retCode);

        //if (retCode != 0)
        //{
        //    sqlModule->disconnect();
        //    delete(sqlModule);

        //    delete(httpServer);

        //    printf("\033[22;31m");
        //    printf("\n\nlinux_http_server został zatrzymany............\n\n\033[0m");

        //    return 1;
        //}

        /*---------------  Commited block code above is used to initialize sql module for database ------------------*/

        routerFunc_setDataPointers(&dataConnect, httpServer, sqlModule);

        retCode = httpServer->init_server(dataConnect.port, "127.0.0.1");

        if (retCode == 0)
        {
            mainApp_commands(true);  //true -  console command enable | fasle - only Ctrl-C

            httpServer->clearThreads(false);
        }
        else if (retCode == 1)
            printf("\nNie można utworzyć socket dla nasłuchiwania\n\n");
        else if(retCode == 2)
            printf("\nNie można nawiązać połączenia na podanym porcie. Port jest prawdopodobnie zajęty\n\n");
        else if (retCode == 3)
            printf("\nNie można utworzyć puli wątków.\n\n");
        else if (retCode == 4)
            printf("\nNie można utworzyć wątku nasłuchującego.\n\n");
        

    }


    //sqlModule->disconnect();

    //delete(sqlModule);

    delete(httpServer);


    printf("\033[22;31m");
    printf("linux_http_server został zatrzymany............\n\n\033[0m");

    cout.flush();
 
    return retCode;
}


void * mainApp_commands( bool console_mode_enable)
{
    char komenda[250];
    int timeout = 1000;  //ms
    int ret = 0;

    struct pollfd fd[2] = { { httpServer->signalFd, POLLIN, 0} , {fileno(stdin), POLLIN, 0 } };

    sleep(2);

    printf("\033[22;0m");

    if(console_mode_enable)
        printf("Zamykanie programu :\nclose lub Ctrl-c\nPodaj komende : ");
    else
        printf("\nCtrl-C - zamyka program");

    cout.flush();

    while(1)
    {

       ret = 0;

        ret = poll(fd, !console_mode_enable ? 1 : 2, timeout);

        if (ret > 0)
        {
            if (fd[0].revents & POLLIN)
                return NULL;
            else if (console_mode_enable)
            {
                if (fd[1].revents & POLLIN)
                {
                    memset(komenda, 0, 250);
                    cin.getline(komenda, 250);

                    if (cin.eof() || cin.bad())
                    {
                        console_mode_enable = false;
                        printf("\nStdin niedostępne. Konsola wyłączona. Zamykanie CTR-C\n");
                        cout.flush();
                        continue;
                    }
                    if (cin.fail())
                    {
                        cin.clear();
                        cin.ignore(numeric_limits<streamsize>::max(), '\n');
                    }

                    if (strcmp(komenda, "close") == 0)
                        return nullptr;
                    else
                    {
                        printf("\033[22;0m");

                        printf("Poprawne komendy :\nclose - zamyka program\nPodaj komende : ");
                        cout.flush();
                    }
                }
                else if (fd[1].revents & POLLNVAL || fd[1].revents & POLLERR || fd[1].revents & POLLHUP)
                {
                    console_mode_enable = false;
                    printf("\nStdin niedostępne. Konsola wyłączona. Zamykanie CTR-C\n");
                    cout.flush();
                }
            }
        
        }
    }
    return NULL;
}
