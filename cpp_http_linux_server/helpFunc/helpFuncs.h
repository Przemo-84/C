#pragma once
#include <algorithm>
#include <iostream>
#include <cstring>
#include <string>

#ifndef HELP_FUNCS

#define HELP_FUNCS


#endif

using namespace std;

/*
         Help function to search by name[header_name] and obtain header value from http request buffer. [header_name] parameter must by char * pointer  ended '\0\
         Return :
            0 - Not Found
            -1 - output buffer is to small and in_out_headerValue_length is set to required size
            -2 - pointer in parameter is NULL
            0 > - found and retunr is indeks first header name in buffer
*/


int getHeaderValue(char * buffer, unsigned int bufferLen, char * header_name, char * out_headerValue, unsigned int * in_out_headerValue_length);

int ito_a(int value, char* buff, int maxBuffer_size);