#pragma once
#include <algorithm>
#include <iostream>
#include <cstring>
#include <string>

#ifndef HELP_FUNCS

#define HELP_FUNCS


#endif

using namespace std;


bool caseInsensitiveCharCompare(char a, char b);

int caseInsensitiveSubstringSearch(const string& str, const string& substr);

int getContentLengthHeaderValue(char* buff, int startPos, int buff_len);