#include "helpFuncs.h"
#include <cerrno>
#include <climits>
#include <cstdlib>
#include <string.h>
 

int getHeaderValue(char * buffer, unsigned int bufferLen, char * header_name, char * out_headerValue, unsigned int * in_out_headerValue_length)
{
    if (buffer == NULL || bufferLen < 0 || header_name == NULL || out_headerValue == NULL || in_out_headerValue_length == NULL || * in_out_headerValue_length < 0)
        return -2;

    int retCode = 0;

    int header_name_size = (int)strlen(header_name);

    char * buffer_ = nullptr;
    char * outer_buffer_line = nullptr;
    char* buffer_line = nullptr;

    buffer_ = (char*)calloc(sizeof(char), (size_t)bufferLen + 1);

    memcpy((void*)buffer_, (void*)buffer, (size_t)bufferLen);

    buffer_line = strtok_r(buffer_, (char*)"\r\n", &outer_buffer_line);

    while (buffer_line != NULL)
    {

        int buffer_line_length = (int)strlen(buffer_line);

        if (buffer_line_length > header_name_size)
        {
            char * header_name_value_rest = nullptr;

            char * headerName = strtok_r(buffer_line, ":", &header_name_value_rest);

            int retCmp = strcasecmp(headerName, header_name);

            if(retCmp == 0)
            { 

                char * header_value = header_name_value_rest;
                int value_white_chars = 0;

                while (*header_value == ' ' || *header_value == '\t')
                {
                    header_value++;
                    value_white_chars++;
                }

                int header_value_length = (int)strlen(header_value);
                while (header_value_length > 0 && (*(header_value + (header_value_length - 1)) == ' ' || *(header_value + (header_value_length - 1)) == '\t'))
                {
                    header_value_length--;
                    value_white_chars++;
                }


                if (header_value_length > (int) *in_out_headerValue_length)
                {
                    retCode = -1;
                    *in_out_headerValue_length = header_value_length;
                }
                else
                {
                    memcpy(out_headerValue, header_value, header_value_length);
                    retCode = (int)(headerName - buffer_);
                    *in_out_headerValue_length = header_value_length + value_white_chars;
                }

                break;
            }
      
        }

        buffer_line = strtok_r(NULL, (char*)"\r\n", &outer_buffer_line);

    }

    free(buffer_);
    return retCode;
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
