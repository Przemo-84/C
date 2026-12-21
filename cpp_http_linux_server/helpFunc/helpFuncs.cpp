#include "helpFuncs.h"

bool caseInsensitiveCharCompare(char a, char b)
{
	return tolower(a) == tolower(b);
}

int caseInsensitiveSubstringSearch(const string& str, const string& substr)

{
    auto it = search(str.begin(), str.end(), substr.begin(), substr.end(), caseInsensitiveCharCompare);

    if (it != str.end()) 
        return (int)(it - str.begin());
    else 
        return -1;

}

int getContentLengthHeaderValue(char * buff, int startPos, int buff_len)
{
    char contentLength_buff[10];
    int contentLength_pos = 0;

    memset(contentLength_buff, 0, 10);

    if (startPos >= buff_len)
        return -1;

    int pos = startPos;

    while (buff[pos] != ':')
    {
        if (buff[pos] != ' ' && buff[pos] != '\t')
            return -1;

        pos++;
        
        if (pos >= buff_len)
            return -1;
    }

    pos++;

    if (pos >= buff_len)
        return -1;

    while (buff[pos] == ' ' || buff[pos] == '\t')
    {
        pos++;

        if (pos >= buff_len)
            return -1;
    }

    while (buff[pos] != '\r')
    {
        if (contentLength_pos > 9)
            return -1;

        if (buff[pos] >= 48 && buff[pos] <= 57)
        {
            
            contentLength_buff[contentLength_pos] = buff[pos];
            contentLength_pos++;
        }
        else
            return -1;

        pos++;
    }

    if (pos + 1 >= buff_len)
        return -1;
    else if (buff[pos + 1] != '\n')
        return -1;

    return atoi(contentLength_buff);

}

int ito_a(int value, char * buff, int maxBuffer_size)
{
    int pos = 0;
    int currVal = value;
    int rest = 0;
   
    if (value < 0 || buff == NULL || maxBuffer_size <= 0)
        return -1;

    char * currBuff = (char*)calloc(1, maxBuffer_size);
    
    do
    {
        rest = currVal % 10;
        currVal = currVal / 10;

        if (pos + 1 > maxBuffer_size)
        {
            free(currBuff);
            return -2;
        }
        
        currBuff[pos] = (char)('0' + rest);

        pos++;

    } while (currVal > 0);

    int len = (int)strlen(currBuff);

    for (int i = 1; i <= len; i++)
        buff[i-1] = currBuff[len - i];

    free(currBuff);

    return len;

}
