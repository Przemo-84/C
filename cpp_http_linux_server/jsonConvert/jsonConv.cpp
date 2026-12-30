
#ifndef JSON_CONVERT_FUNCS

	#include "jsonConv.h"
	#include <ctype.h>
	#include <regex>
	#include <locale>
	#include <codecvt>


#endif


int clearJsonObjectsPointers(json_object * jsonObject)
{
	key_item ki;

	while (!jsonObject->key_items.empty())
	{
		ki = jsonObject->key_items.front();

		if (ki.next != NULL)
		{
			clearJsonObjectsPointers((json_object*)ki.next);

			delete((json_object*)ki.next);
		}

		if (!ki.arrayValues.empty())
			clearJsonObjectsArrays(&ki.arrayValues);

		

		jsonObject->key_items.erase(jsonObject->key_items.begin());
	}


	return 0;
}

int clearJsonObjectsArrays(vector<array_value> * arrayValues)
{
	array_value av;

	while (!arrayValues->empty())
	{
		av = arrayValues->front();

		if (av.next != NULL && av.item_type == ARRAY)
		{
			clearJsonObjectsArrays((vector<array_value> *)av.next);

			delete((vector<array_value> *)av.next);
		}
		else if (av.jsonObject != NULL && av.item_type == OBJECT)
		{
			clearJsonObjectsPointers((json_object*)av.jsonObject);
			
			delete((json_object*)av.jsonObject);
		}

		arrayValues->erase(arrayValues->begin());
	}


	return 0;
}

// Internal unicode parser helper.

static int parse_unicode(char * buffer, int bufferLen, int * start_position, char * out_buffer, int * out_buffer_pos, int out_buffer_size)
{
	int retVal = 0;
	int pos = *start_position;
	int i = 0;
	bool is_surogats = false;
	char unicode_str[10], surogat_ch[5];
	
	const uint16_t min_h_surogat = 0xD800;
	const uint16_t max_h_surogat = 0xDBFF;
	
	const uint16_t min_l_surogat = 0xDC00;
	const uint16_t max_l_surogat = 0xDFFF;

	memset((void *)unicode_str, 0, 10);
	memset((void*)surogat_ch, 0, 5);

	while (1)
	{
		if (bufferLen < pos + 5 || out_buffer_size < *out_buffer_pos + 5)
			retVal = -1;
		else
		{
			for (i = 0; i < 4; i++)
			{
				if (!std::isxdigit(buffer[pos]))
				{
					retVal = -2;
					break;
				}

				surogat_ch[i] = buffer[pos++];
			}
		}

		if (retVal != 0)
			break;

		unsigned int surogat = (unsigned int)stoi(surogat_ch, 0, 16);

		if (!is_surogats)
		{
			if (surogat >= min_l_surogat && surogat <= max_l_surogat)
			{
				retVal = -2;
				break;
			}
			memcpy((void*)unicode_str, (void*)surogat_ch, (size_t)4);

			memset((void*)surogat_ch, 0, 4);

			if (surogat >= min_h_surogat && surogat <= max_h_surogat)
			{
				if (bufferLen < pos + 5 || is_surogats)
				{
					retVal = -3;
					break;
				}

				if (bufferLen < pos + 6)
				{
					retVal = -4;
					break;
				}

				if (buffer[pos] != '\\' || buffer[pos + 1] != 'u')
				{
					retVal = -5;
					break;
				}

				is_surogats = true;

				pos += 2;

				continue;
			}
			else
				break;
		}
		else
		{
			if (surogat < min_l_surogat || surogat > max_l_surogat)
			{
				retVal = -6;
				break;
			}
				memcpy((void*)&unicode_str[4], (void*)surogat_ch, (size_t)4);
				break;
		}
	}

	if (retVal == 0)
	{
		unsigned long int u_code_dec = static_cast<unsigned long int> (stoul(unicode_str, 0, 16));
		int ret = 0;
		char unicode_cstr[4] = { 0 };
		uint32_t codepoint = 0;

		if (u_code_dec > 0)
		{

			codepoint = is_surogats ? (uint32_t)((((u_code_dec >> 16) - 0xD800) << 10) + ((u_code_dec & 0xffff) - 0xDC00) + 0x10000) : (uint32_t)u_code_dec;
			
			to_utf8(unicode_cstr, codepoint, ret);
		}
		else
			ret = 1;

		if (ret > 0)
		{

			memcpy((void*)&out_buffer[*out_buffer_pos], (void*)unicode_cstr, ret);

			*out_buffer_pos += (int)ret;
		}

		*start_position = pos-1;
	}
	
	return retVal;
}

// Internal json value parser helper.

static int parse_value(char * buffer, int bufferLen, int * start_position, key_item & keyIt)
{
	int retVal = 0;
	bool  is_space = false;
	bool is_value_first_slash = false;
	int pos = *start_position;
	int i = 0;

	for (i = 0; i < MAX_VALUE_SIZE;)
	{
		if (keyIt.is_digit_value)
		{
			if (buffer[pos] >= 48 && buffer[pos] <= 57 && !is_space)
				keyIt.value[i++] = buffer[pos];
			else if (buffer[pos] == ',' || buffer[pos] == '}' || buffer[pos] == '\r' || buffer[pos] == '\n')
				break;
			else if (buffer[pos] == '.')
			{
				if (keyIt.is_exponent)
				{
					retVal = -31;
					break;
				}
				if (!keyIt.is_fraction)
				{
					keyIt.value[i++] = buffer[pos];
					keyIt.is_fraction = true;
				}
				else
				{
					retVal = -32;
					break;
				}
			}
			else if (buffer[pos] == 'e' || buffer[pos] == 'E')
			{
				if (keyIt.is_exponent || i == 0)
				{
					retVal = -12;
					break;
				}

				if (buffer[pos - 1] == '.')
				{
					retVal = -13;
					break;
				}

				keyIt.value[i++] = buffer[pos];
				keyIt.is_exponent = true;

			}
			else if (buffer[pos] == '-')
			{
				if (i == 0)
					keyIt.value[i++] = buffer[pos];
				else if (buffer[pos - 1] == 'e' || buffer[pos - 1] == 'E')
					keyIt.value[i++] = buffer[pos];
				else
				{
					retVal = -32;
					break;
				}
			}
			else if (buffer[pos] == '+')
			{
				if (i == 0)
				{
					retVal = -13;
					break;
				}
				else if (buffer[pos - 1] != 'e' && buffer[pos - 1] != 'E')
				{
					retVal = -12;
					break;
				}
				keyIt.value[i++] = buffer[pos];

			}
			else if (buffer[pos] == ' ' || buffer[pos] == '\t' || buffer[pos] == '\r' || buffer[pos] == '\n')
				is_space = true;
			else
			{
				retVal = 35; break;
			}
		}
		else
		{
			if (buffer[pos] == '\r' || buffer[pos] == '\n' || (unsigned char)buffer[pos] < 0x20)
			{
				retVal = 36; break;
			}
			else if (buffer[pos] == '\\' && !is_value_first_slash)
			{
				is_value_first_slash = true;
				
			}
			else if (buffer[pos] == '"')
			{
				if (is_value_first_slash)
				{
					keyIt.value[i++] = buffer[pos];
					is_value_first_slash = false;
				}
				else
				{
					pos++;
					if (pos >= bufferLen)
						retVal = -35;
					break;
				}
			}
			else if (is_value_first_slash)
			{
				switch (buffer[pos])
				{
					case 'u':
						if (i + 2 > MAX_VALUE_SIZE)
						{
							retVal = 37;
							break;
						}
						//keyIt.value[i++] = '\\';
						//keyIt.value[i++] = buffer[pos++];
						pos++;


						retVal = parse_unicode(buffer, bufferLen, &pos, keyIt.value, &i, MAX_VALUE_SIZE);

						if (retVal != 0)
							return retVal;

						break;

					case '\\':
						keyIt.value[i++] = '\\';

						break;
					case 'n':
						keyIt.value[i++] = '\n';
						break;

					case 't':
						keyIt.value[i++] = '\t';
						break;

					case 'r':
						keyIt.value[i++] = '\r';
						break;

					case 'b':
						keyIt.value[i++] = '\b';
						break;

					case 'f':
						keyIt.value[i++] = '\f';
						break;

					case '/':
						keyIt.value[i++] = '/';
						break;

					default:
						return retVal = 37;
				}

				is_value_first_slash = false;

			}
			else
				keyIt.value[i++] = buffer[pos];
		
		
		}

		pos++;

		if (pos >= bufferLen)
		{
			retVal = 38; break;
		}

	}

	keyIt.value_size = (unsigned int)i;

	if (keyIt.is_digit_value)
	{
		if (keyIt.value[i - 1] < '0' || keyIt.value[i - 1] > '9')
			retVal = 39;
		else if (keyIt.value[0] == '.' || keyIt.value[0] == '+')
			retVal = 39;
		else if (keyIt.value[0] == '0' && keyIt.value_size > 1)
		{
			if (keyIt.value_size < 3)
				retVal = 39;
			else if (keyIt.value[1] != '.' && keyIt.value[1] != 'e' && keyIt.value[1] != 'E')
				retVal = 39;
		}
		else if (keyIt.value[0] == '-' && keyIt.value[1] == '0')
		{
			if (keyIt.value_size > 2)
			{
				if (keyIt.value_size < 4)
					retVal = 39;
				else if (keyIt.value[2] != '.' && keyIt.value[2] != 'e' && keyIt.value[2] != 'E')
					retVal = 39;
			}
		}
		else if ((keyIt.value[0] == '-') && (keyIt.value[1] < '1' || keyIt.value[1] > '9'))
			retVal = 39;
	}

	*start_position = pos;

	return retVal;
}

// Internal json array parser helper.

static int parse_array_value(char * buffer, int bufferLen, int * start_position, array_value& av, bool &is_nextValue)
{
	bool  is_space = false;
	int pos = *start_position;
	int retVal = 0;
	bool is_value_first_slash = false;
	int i = 0;

	for (i = 0; i < MAX_ARRAY_VALUE_SIZE - 1;)
	{
		if (av.item_type == NUMBER)
		{
			if (buffer[pos] >= 48 && buffer[pos] <= 57 && !is_space)
				av.array_value[i++] = buffer[pos];
			else if (buffer[pos] == '.')
			{
				if (av.is_exponent)
				{
					retVal = -11;
					break;
				}
				if (!av.is_fraction)
				{
					av.array_value[i++] = buffer[pos];
					av.is_fraction = true;
				}
				else
				{
					retVal = -12;
					break;
				}
			}
			else if (buffer[pos] == 'e' || buffer[pos] == 'E')
			{
				if (av.is_exponent || i == 0)
				{
					retVal = -13;
					break;
				}
				if (buffer[pos - 1] == '.')
				{
					retVal = -13;
					break;
				}
				av.array_value[i++] = buffer[pos];
				av.is_exponent = true;

			}
			else if (buffer[pos] == '-')
			{
				if (i == 0)
					av.array_value[i++] = buffer[pos];
				else if (buffer[pos - 1] == 'e' || buffer[pos - 1] == 'E')
					av.array_value[i++] = buffer[pos];
				else
				{
					retVal = -12;
					break;
				}
			}
			else if (buffer[pos] == '+')
			{
				if (i == 0)
				{
					retVal = -13;
					break;
				}
				else if (buffer[pos - 1] != 'e' && buffer[pos - 1] != 'E')
				{
					retVal = -12;
					break;
				}
				av.array_value[i++] = buffer[pos];

			}
			else if (buffer[pos] == ',')
			{
				is_nextValue = true;
				break;
			}
			else if (buffer[pos] == ']')
				break;
			else if (buffer[pos] == ' ' || buffer[pos] == '\t' || buffer[pos] == '\r' || buffer[pos] == '\n')
				is_space = true;
			else
			{
				retVal = 12; break;
			}

		}
		else
		{
			if (buffer[pos] == '\r' || buffer[pos] == '\n' || (unsigned char)buffer[pos] < 0x20)
			{
				retVal = 13; break;
			}
			else if (buffer[pos] == '\\' && !is_value_first_slash)
			{
				is_value_first_slash = true;
			}
			else if (buffer[pos] == '"')
			{
				if (is_value_first_slash)
				{
					av.array_value[i++] = buffer[pos];
					is_value_first_slash = false;
				}
				else
				{
					pos++;
					if (pos >= bufferLen)
						retVal = -37;

					break;
				}
			}
			else if (is_value_first_slash)
			{
				switch (buffer[pos])
				{
				case 'u':
					if (i + 2 > MAX_VALUE_SIZE)
					{
						retVal = 37;
						break;
					}
					pos++;

					retVal = parse_unicode(buffer, bufferLen, &pos, av.array_value, &i, MAX_VALUE_SIZE);

					if (retVal != 0)
						return retVal;

					break;

					case '\\':
						av.array_value[i++] = '\\';
						break;

					case 'n':
						av.array_value[i++] = '\n';
						break;

					case 't':
						av.array_value[i++] = '\t';
						break;

					case 'r':
						av.array_value[i++] = '\r';
						break;

					case 'b':
						av.array_value[i++] = '\b';
						break;

					case 'f':
						av.array_value[i++] = '\f';
						break;

					case '/':
						av.array_value[i++] = '/';
						break;

					default:
						return retVal = 14;
				}

				is_value_first_slash = false;

			}
			else		
				av.array_value[i++] = buffer[pos];
		
		}

		pos++;

		if (pos + 1 > bufferLen)
		{
			retVal = 15; break;
		}
	}

	av.value_size = (unsigned int)i;

	if (av.item_type == NUMBER)
	{
		if (av.array_value[i - 1] < '0' || av.array_value[i - 1] > '9')
			retVal = 16;
		else if (av.array_value[0] == '.' || av.array_value[0] == '+')
			retVal = 16;
		else if (av.array_value[0] == '0' && av.value_size > 1)
		{
			if (av.value_size < 3)
				retVal = 16;
			else if (av.array_value[1] != '.' && av.array_value[1] != 'e' && av.array_value[1] != 'E')
				retVal = 16;
		}
		else if (av.array_value[0] == '-' && av.array_value[1] == '0')
		{
			if (av.value_size > 2)
			{
				if (av.value_size < 4)
					retVal = 16;
				else if (av.array_value[2] != '.' && av.array_value[2] != 'e' && av.array_value[2] != 'E')
					retVal = 16;
			}
		}
		else if ((av.array_value[0] == '-') && (av.array_value[1] < '1' || av.array_value[1] > '9'))
			retVal = 16;
	}

	*start_position = pos;
	return retVal;
}

// Internal recursive helper.
// Memory cleanup is handled by the root parse_json() call.

static int parse_json_array(char * buffer, int bufferLen, int * start_position, vector<array_value> * array_values, unsigned int * stackLevel)
{
	int pos = 0;
	int retVal = 0;
	array_value av;
	bool is_nextValue = false;
	unsigned int stack_level = stackLevel == NULL ? 0 : *stackLevel + 1;

	if (buffer == NULL || array_values == NULL)
		return 1;


	if (start_position != NULL)
		pos = *start_position;

	while (1)
	{
		//memset(&av, 0, sizeof(array_value));
		av = array_value{};

		while (buffer[pos] == ' ' || buffer[pos] == '\t' || buffer[pos] == '\r' || buffer[pos] == '\n')
		{
			pos++;
			if (pos + 1 > bufferLen)
			{
				retVal = 2; break;
			}
			
		}

		if (retVal != 0)
			break;


		if (buffer[pos] == '"')
		{
			pos++;

			if (pos >= bufferLen)
			{
				retVal = 3; break;
			}
			av.item_type = STRING;
		}
		else if ((buffer[pos] >= 48 && buffer[pos] <= 57) || (buffer[pos] == '-'))
			av.item_type = NUMBER;
		else if ((buffer[pos] == 't') || (buffer[pos] == 'n'))
		{
			if (pos + 5 > bufferLen)
			{
				retVal = 4; break;
			}

			if ((strncmp(&buffer[pos], "true", 4) != 0) && (strncmp(&buffer[pos], "null", 4) != 0))
			{
				retVal = 5; break;
			}
			strncpy(av.array_value, &buffer[pos], 4);
			av.item_type = BOOLEAN;
			pos += 4;
			av.value_size = 4;
		}
		else if (buffer[pos] == 'f')
		{
			if (pos + 6 > bufferLen)
			{
				retVal = 6; break;
			}

			if (strncmp(&buffer[pos], "false", 5) != 0)
			{
				retVal = 7; break;
			}
			strncpy(av.array_value, &buffer[pos], 5);
			av.item_type = BOOLEAN;
			pos += 5;
			av.value_size = 5;
		}
		else if (buffer[pos] == '[')
		{
			if (stack_level >= MAX_PARSER_RECURSIVE_DEPP_COUNT)
			{
				retVal = -1;
				break;
			}

			if (pos + 3 > bufferLen) { retVal = 8; break; }

			pos++;

			av.next = (vector<array_value> *) new vector<array_value>;

			av.item_type = ARRAY;

			array_values->push_back(av);

			retVal = parse_json_array(buffer, bufferLen, &pos, (vector<array_value> *)av.next, &stack_level);

			if (retVal == -1)
				break;

			pos++;

			if (pos + 1 > bufferLen)
			{
				retVal = 9; break;
			}

		}
		else if (buffer[pos] == '{')
		{
			if (stack_level >= MAX_PARSER_RECURSIVE_DEPP_COUNT)
			{
				retVal = -1;
				break;
			}

			av.jsonObject = (json_object*) new json_object;

			av.item_type = OBJECT;

			array_values->push_back(av);


			retVal = parse_json(buffer, bufferLen, &pos, (json_object*)av.jsonObject, &stack_level);

			if (retVal == -1)
				break;

			pos++;

			if (pos + 1 > bufferLen)
			{
				retVal = 10; break;
			}
		}
		else if (buffer[pos] == ']')
		{
			if (is_nextValue)
			{
				retVal = 11;
			}

				break;
		}
		else
		{
			retVal = 11; break;
		}

		if (retVal != 0)
			break;

		if (av.item_type == STRING || av.item_type == NUMBER)
			retVal = parse_array_value(buffer, bufferLen, &pos, av, is_nextValue);
		

		if (av.item_type != OBJECT && av.item_type != ARRAY)
			array_values->push_back(av);

		if (retVal != 0)
			break;

		while (buffer[pos] == ' ' || buffer[pos] == '\t' || buffer[pos] == '\r' || buffer[pos] == '\n')
		{
			pos++;		

			if (pos >= bufferLen)
			{
				retVal = 16; break;
			}
		}

		if (retVal != 0)
			break;

		if (buffer[pos] == ']' || buffer[pos] == ',')
		{
			if (buffer[pos] == ']')
			{
				if (start_position != NULL) *start_position = pos;
					break;
			}
			else
			{
				pos++;

				is_nextValue = true;

				if (pos + 1 > bufferLen)
				{
					retVal = 17; break;
				}
			}
		}
		else
		{
			retVal = 18; break;
		}
	}

	stack_level = stack_level;

	if (start_position != NULL)
		*start_position = pos;

	return retVal;

}

int parse_json(char * buffer, int bufferLen, int * start_position, json_object * jsonObject, unsigned int * stackLevel)
{
	int i = 0;
	int pos = 0;
	int retVal = 0;
	json_object * joP = NULL;
	key_item keyIt {};
	bool is_nextKey = false;
	unsigned int stack_level = stackLevel == NULL ? 0 : *stackLevel + 1;

	if (start_position != NULL)
		pos = *start_position;


	if (buffer == NULL || bufferLen < 0 || jsonObject == NULL)
		return 1;

	while (buffer[pos] != '{')
	{
		if (buffer[pos] != ' ' && buffer[pos] != '\r' && buffer[pos] != '\n' && buffer[pos] != '\t')
			return 2;

		pos++;

		if (pos >= bufferLen)
			break;
	}

	pos++;


	if (pos >= bufferLen)
		return 7;

	joP = jsonObject;



	while (1)
	{
		if (buffer[pos] == '}' && !is_nextKey)
			break;
		
		while (buffer[pos] != '"')
		{
			if (buffer[pos] != ' ' && buffer[pos] != '\r' && buffer[pos] != '\n' && buffer[pos] != '\t')
			{
				retVal = 8; break;
			}

			pos++;

			if (pos >= bufferLen)
			{
				retVal = 13; break;
			}

		}

		if (joP == NULL)
		{
			retVal = 14; break;
		}

		if (retVal != 0)
			break;

		keyIt = key_item{};

		is_nextKey = false;

		for (i = 0; i < MAX_KEY_NAME_SIZE; i++)
		{
			pos++;

			if (pos >= bufferLen)
			{
				retVal = 15; break;
			}

			if (buffer[pos] >= 65 && buffer[pos] <= 90)
				keyIt.keyName[i] = buffer[pos];
			else if (buffer[pos] >= 97 && buffer[pos] <= 122)
				keyIt.keyName[i] = buffer[pos];
			else if (buffer[pos] >= 48 && buffer[pos] <= 57)
				keyIt.keyName[i] = buffer[pos];
			else if (buffer[pos] == '-')
			{
				if (i == 0)
				{
					retVal = 16; break;
				}
				if (keyIt.keyName[i - 1] == '-')
				{
					retVal = 17; break;
				}

				keyIt.keyName[i] = '-';
			}
			else if(buffer[pos] == '_')
				keyIt.keyName[i] = buffer[pos];
			else if (buffer[pos] == '"')
			{
				if (i == 0)
					retVal = 18;
				break;
			}
			else
			{
				retVal = 19;
				break;
			}
		}

		if (retVal != 0)
			break;

		pos++;

		while (buffer[pos] != ':')
		{
			if (buffer[pos] != ' ' && buffer[pos] != '\t')
			{
				retVal = 20; break;
			}

			pos++;

			if (pos >= bufferLen)
			{
				retVal = 21; break;
			}
		}

		if (retVal != 0)
			break;

		pos++;

		if (pos + 1 > bufferLen)
		{
			retVal = 20; break;
		}

		while (buffer[pos] == ' ' || buffer[pos] == '\t')
		{
			pos++;

			if (pos + 1 > bufferLen)
			{
				retVal = 21; break;
			}
		}

		if (retVal != 0)
			break;

		if (buffer[pos] == '"')
		{
			pos++;

			if (pos >= bufferLen)
			{
				retVal = 22; break;
			}
		}
		else if ((buffer[pos] >= 48 && buffer[pos] <= 57) || (buffer[pos] == '-'))
		{
			keyIt.is_digit_value = true;
		}
		else if ((buffer[pos] == 't') || (buffer[pos] == 'n'))
		{
			if (pos + 5 > bufferLen)
			{
				retVal = 23; break;
			}

			if ((strncmp(&buffer[pos], "true", 4) != 0) && (strncmp(&buffer[pos], "null", 4) != 0))
			{
				retVal = 24; break;
			}
			strncpy(keyIt.value, &buffer[pos], 4);
			keyIt.is_boolean_value = true;
			pos += 4;
			keyIt.value_size = 4;
		}
		else if (buffer[pos] == 'f')
		{
			if (pos + 6 > bufferLen)
			{
				retVal = 25; break;
			}

			if (strncmp(&buffer[pos], "false", 5) != 0)
			{
				retVal = 26; break;
			}
			strncpy(keyIt.value, &buffer[pos], 5);
			keyIt.is_boolean_value = true;
			pos += 5;
			keyIt.value_size = 5;
		}
		else if (buffer[pos] == '[')
		{
			if (stack_level >= MAX_PARSER_RECURSIVE_DEPP_COUNT)
			{
				retVal = -1;
				break;
			}

			if (pos + 3 > bufferLen) 
			{ 
				retVal = 27; break; 
			}

			pos++;

			/*keyIt.arrayValues = (vector<array_value> *) new vector<array_value>;*/

			keyIt.is_array_value = true;

			retVal = parse_json_array(buffer, bufferLen, &pos, &keyIt.arrayValues, &stack_level);

			joP->key_items.push_back(keyIt);

			if (retVal == -1)
				break;

			if (retVal != 0)
			{
				retVal = 28; break;	
			}

			pos++;

			if (pos >= bufferLen)
			{
				retVal = 29; break;
			}

		}
		else if (buffer[pos] == '{')
		{
			if (stack_level >= MAX_PARSER_RECURSIVE_DEPP_COUNT)
			{
				retVal = -1;
				break;
			}

			keyIt.next = (json_object*) new json_object;

			joP->key_items.push_back(keyIt);

			retVal = parse_json(buffer, bufferLen, &pos, (json_object*)keyIt.next, &stack_level);

			if (retVal == -1)
				break;

			pos++;

			if (pos >= bufferLen)
			{
				retVal = 30; break;
			}
		}
		else
		{
			retVal = 31; break;
		}

		if (retVal != 0)
			break;

		if (!keyIt.is_boolean_value && !keyIt.is_array_value && keyIt.next == NULL)
		{

			retVal = parse_value(buffer, bufferLen, &pos, keyIt);

			if (retVal != 0)
				break;
		}

		while (pos + 1 < bufferLen && (buffer[pos] == ' ' || buffer[pos] == '\t' || buffer[pos] == '\r' || buffer[pos] == '\n'))
			pos++;

		if (buffer[pos] == ',')
		{
			is_nextKey = true;
			pos++;
			if (pos >= bufferLen)
			{
				retVal = 39; break;
			}
		}

		if(keyIt.next == NULL && !keyIt.is_array_value)
			joP->key_items.push_back(keyIt);


		if (!is_nextKey)
		{
			while (buffer[pos] != '}' && pos < bufferLen)
			{
				if (buffer[pos] != ' ' && buffer[pos] != '\r' && buffer[pos] != '\n' && buffer[pos] != '\t')
				{
					retVal = 40; break;
				
				}

				pos++;

				if (pos >= bufferLen)
				{
					retVal = 44; break;
				}
			}
		
			break;
		}

	}

	if (retVal == 0 && start_position == NULL)
	{
		pos++;

		while (pos < bufferLen)
		{
			if (buffer[pos] != ' ' && buffer[pos] != '\r' && buffer[pos] != '\n' && buffer[pos] != '\t')
			{
				retVal = 46; break;
			}

			pos++;

		}
		
	}

	if (retVal != 0 && start_position == NULL)
	{
		clearJsonObjectsPointers(jsonObject);
	}

	stack_level = stack_level;

	if (start_position != NULL)
		*start_position = pos;
	
	return retVal;
}


// Internal recursive helper.
// Memory cleanup is handled by the root stringify_json() call.

static int stringify_json_array(vector<array_value> * arrayValues, char * buffer, int bufferLen, int * start_position)
{
	int retVal = 0;
	array_value av;
	int pos = 0;
	int arrayValue_buffer_size = 0;

	if (start_position != NULL)
		pos = *start_position;

	if (pos + 2 > bufferLen)
	{
		return 1;
	}

	buffer[pos] = '[';
	pos++;

	for(int i = 0; i < (int)arrayValues->size(); i++)
	{
		av = arrayValues->at(i);

		if (i != 0)
		{
			if (pos + 2 > bufferLen)
			{
				retVal = 2;
				break;
			}

			buffer[pos] = ',';
			pos++;

		}

		if (av.next != NULL && av.item_type == ARRAY)
			retVal= stringify_json_array((vector<array_value> *)av.next, buffer, bufferLen, &pos);
		else if (av.jsonObject != NULL && av.item_type == OBJECT)
			retVal = stringify_json((json_object*)av.jsonObject, buffer, bufferLen, &pos);
		else
		{
			arrayValue_buffer_size = (int)av.value_size;

			if (av.item_type == STRING)
			{
				arrayValue_buffer_size += 2;

				if (pos + arrayValue_buffer_size > bufferLen)
				{
					retVal = 3;
					break;
				}

				buffer[pos] = '"';
				pos++;

				for (int i = 0; i <= (int)av.value_size; i++)
				{
					if (i == (int)av.value_size)
					{
						if (pos + 1 > bufferLen)
						{
							retVal = 4;
							break;
						}

						buffer[pos] = '"';
						pos++;

						break;
					}

					if (av.array_value[i] == '"' || av.array_value[i] == '\\' || av.array_value[i] == '\n' || av.array_value[i] == '\r' || av.array_value[i] == '\t' || av.array_value[i] == '\f' || av.array_value[i] == '\b')
					{
						buffer[pos] = '\\';

						pos++;

						if (pos + 1 > bufferLen)
						{
							retVal = 6;
							break;
						}
						switch (av.array_value[i])
						{
						case '\"':
							buffer[pos] = '"';
							break;

						case '\\':
							buffer[pos] = '\\';
							break;

						case '\n':
							buffer[pos] = 'n';
							break;

						case '\r':
							buffer[pos] = 'r';
							break;

						case '\t':
							buffer[pos] = 't';
							break;

						case '\f':
							buffer[pos] = 'f';
							break;

						case '\b':
							buffer[pos] = 'b';
							break;
						}
					}
					else if (av.array_value[i] >= 0 && av.array_value[i] <= 0x1f)
					{
						if (pos + 6 >= bufferLen)
						{
							retVal = -7;
							break;
						}

						arrayValue_buffer_size = pos;

						arrayValue_buffer_size += sprintf(&buffer[pos], (char*)"\\u00%0.2x", av.array_value[i]);
						pos = arrayValue_buffer_size - 1;

					}
					else
						buffer[pos] = av.array_value[i];

					pos++;

					if (pos + 1 > bufferLen)
					{
						retVal = 6;
						break;
					}
				}
				
			}
			else
			{
				arrayValue_buffer_size = (int)av.value_size;

				if (pos + arrayValue_buffer_size > bufferLen)
				{
					retVal = 4;
					break;
				}

				strncpy(&buffer[pos],av.array_value, (size_t)av.value_size);
				pos += arrayValue_buffer_size;
			}
		}

		if (retVal != 0)
			break;
	
	}

	if (retVal == 0)
	{

		if (pos + 2 > bufferLen)
			retVal = 5;
		else
		{

			buffer[pos++] = ']';
			buffer[pos] = '\0';
		}
	}

	if (start_position != NULL)
		*start_position = pos;

	return retVal;
}

int stringify_json(json_object * jsonObject, char * buffer, int bufferLen, int * start_position)
{
	int retVal = 0;
	key_item ki;
	int pos = 0;
	int keyItem_buffer_size = 0;

	if (start_position != NULL)
		pos = *start_position;

	if (pos + 2 > bufferLen)
	{
		return 1;
	}

	buffer[pos] = '{';
	pos++;

	for(int i = 0; i < (int)jsonObject->key_items.size(); i++)
	{
		ki = jsonObject->key_items[i];


		if (i != 0)
		{
			if (pos + 2 > bufferLen)
			{
				retVal = 2;
				break;
			}

			buffer[pos] = ',';
			pos++;

		}

		keyItem_buffer_size = (int)strlen(ki.keyName) + 3;

		if (ki.arrayValues.empty() && ki.next == NULL)
		{
			if (pos + (keyItem_buffer_size + 4) > bufferLen)
			{
				retVal = 3;
				break;
			}

			if (ki.is_array_value)
			{
				sprintf(&buffer[pos], "\"%s\":[]", ki.keyName);
				pos += keyItem_buffer_size + 2;
				continue;
				
			}

			if (!ki.is_boolean_value && !ki.is_digit_value)
			{
				keyItem_buffer_size++;

				if (pos + keyItem_buffer_size >= bufferLen)
				{
					retVal = 4;
					break;
				}

				sprintf(&buffer[pos], "\"%s\":\"", ki.keyName);

				pos += keyItem_buffer_size;

				for (int i = 0; i <= (int)ki.value_size; i++)
				{
					if (i == (int)ki.value_size)
					{
						if (pos + 1 > bufferLen)
						{
							retVal = 5;
							break;
						}

						buffer[pos] = '"';
						pos++;

						break;
					}
					
					if (ki.value[i] == '"' || ki.value[i] == '\\' || ki.value[i] == '\n' || ki.value[i] == '\r' || ki.value[i] == '\t' || ki.value[i] == '\f' || ki.value[i] == '\b')
					{
						buffer[pos] = '\\';

						pos++;

						if (pos + 1 > bufferLen)
						{
							retVal = 6;
							break;
						}
						switch (ki.value[i])
						{
							case '\"':
								buffer[pos] = '"';
								break;

							case '\\' :
								buffer[pos] = '\\';
								break;

							case '\n':
								buffer[pos] = 'n';
								break;

							case '\r':
								buffer[pos] = 'r';
								break;

							case '\t':
								buffer[pos] = 't';
								break;

							case '\f':
								buffer[pos] = 'f';
								break;

							case '\b':
								buffer[pos] = 'b';
								break;
						}
					}
					else if (ki.value[i] >= 0 && ki.value[i] <= 0x1f)
					{
						if (pos + 6 >= bufferLen)
						{
							retVal = -7;
							break;
						}

						keyItem_buffer_size = pos;

						keyItem_buffer_size += sprintf(&buffer[pos],(char*)"\\u00%0.2x",ki.value[i]);
						pos = keyItem_buffer_size - 1;

					}else
						buffer[pos] = ki.value[i];

					pos++;

					if (pos + 1 > bufferLen)
					{
						retVal = 7;
						break;
					}

				}
			}
			else
			{
				keyItem_buffer_size += (int)ki.value_size;

				if (pos + keyItem_buffer_size >= bufferLen)
				{
					retVal = 8;
					break;
				}
				sprintf(&buffer[pos], "\"%s\":%s", ki.keyName, ki.value);

				pos += keyItem_buffer_size;
			}

		}
		else if (ki.next != NULL)
		{
			if (pos + keyItem_buffer_size >= bufferLen)
			{
				retVal = 9;
				break;
			}

			sprintf(&buffer[pos], "\"%s\":", ki.keyName);
			pos += keyItem_buffer_size;

			retVal = stringify_json((json_object*)ki.next, buffer, bufferLen, &pos);
		}
		else if (!ki.arrayValues.empty())
		{
			if (pos + keyItem_buffer_size >= bufferLen)
			{
				retVal = 10;
				break;
			}

			sprintf(&buffer[pos], "\"%s\":", ki.keyName);
			pos += keyItem_buffer_size;

			retVal = stringify_json_array(&ki.arrayValues, buffer, bufferLen, &pos);
		}

		if (retVal != 0)
			break;

	}

	if (retVal == 0)
	{

		if (pos + 2 > bufferLen)
			retVal = 10;
		else
		{

			buffer[pos++] = '}';
			buffer[pos] = '\0';
		}
	}

	if (start_position != NULL)
		*start_position = pos;

	return retVal;
}


int get_json_value(json_object * jsonObject, char * keyName, value_item * out_valueItem)
{
	int pos = 0;
	int i = 0, j = 0;
	key_item * ki = NULL;
	array_value * av = NULL;
	vector<array_value> * av_v = NULL;
	int keyNameSize = (int)strlen(keyName);
	char keyN[MAX_KEY_NAME_SIZE];
	char key_array_index[MAX_KEY_NAME_SIZE];
	json_object * jo;

	const char jsonKey_exp[] = "^([a-zA-Z0-9]+(([_]+[a-zA-Z0-9]+)*([-][a-zA-Z0-9]+)*([.][a-zA-Z0-9]+)*(\\[[0-9]\\])*((\\[[1-9]\\d*])+\\.[a-zA-Z0-9]+)*)*(\\[[1-9]\\d*\\])*)$";
	/*const char jsonKey_exp[] = "^([a-zA-Z0-9]+(([_]+[a-zA-Z0-9]+)*([-][a-zA-Z0-9]+)*([.][a-zA-Z0-9]+)*((\\[[1-9]\\d*\\])+\\.[a-zA-Z0-9]+)*)*(\\[[1-9]\\d*\\])*)$";*/
	regex reqExp(jsonKey_exp, regex_constants::ECMAScript);


	if (jsonObject == NULL || keyName == NULL || out_valueItem == NULL)
		return 1;

	if (!regex_match(keyName, reqExp))
		return 2;

	jo = jsonObject;

	while (pos + 1 <= keyNameSize)
	{
		memset(keyN, 0, MAX_KEY_NAME_SIZE);
		i = 0;

		while (keyName[pos] != '.' && keyName[pos] != '[' && pos + 1 <= keyNameSize)
		{
			keyN[i] = keyName[pos];
			i++;
			pos++;
		}

		ki = NULL;

		for (j = 0; j < (int)jo->key_items.size(); j++)
		{
			if (strcmp(keyN, jo->key_items.at(j).keyName) == 0)
			{
				ki = (key_item * )&jo->key_items.at(j);
				break;
			}
		}

		if (ki == NULL)
			return 3;

		if (pos + 1 > keyNameSize)
			break;

		if (keyName[pos] == '.')
		{
			if (ki->next == NULL)
				return 4;
			else
			{
				if (pos + 2 > keyNameSize)
					return 5;

				jo = (json_object*)ki->next;
			}
		}
		else if(keyName[pos] == '[')
		{
			if (!ki->is_array_value || ki->arrayValues.empty())
				return 5;

			av_v = (vector<array_value> *) &ki->arrayValues;

			while (keyName[pos] != '.' && pos + 1 < keyNameSize)
			{
				pos++;
				
				memset(key_array_index, 0, MAX_KEY_NAME_SIZE);
				j = 0;

				while (keyName[pos] != ']')
				{
					if (j >= MAX_KEY_NAME_SIZE)
						return 6;

					key_array_index[j] = keyName[pos];

					pos++;
					j++;
				}

				j = (int)atoi(key_array_index);

				if (j > (int)av_v->size() - 1)
					return 6;

				av = (array_value*)&av_v->at(j);
			
				pos++;

				if (pos + 1 < keyNameSize)
				{
					if (keyName[pos] == '.')
					{
						if (av->item_type != OBJECT || av->jsonObject == NULL)
							return 7;

						jo = (json_object*)av->jsonObject;
					}
					else if (keyName[pos] == '[')
					{
						if (av->item_type != ARRAY || av->next == NULL)
							return 8;

						av_v = (vector<array_value> *)av->next;
					}
					
				}
				else
				{
					if (av->item_type == NUMBER)
					{
						out_valueItem->numberValue = atol(av->array_value);
						out_valueItem->value_type = NUMBER;
					}
					else if (av->item_type == BOOLEAN)
					{
						if (strcmp(av->array_value, "true") == 0)
						{
							out_valueItem->booleanValue = true;
							out_valueItem->value_type = BOOLEAN;
						}
						else if (strcmp(av->array_value, "false") == 0)
						{
							out_valueItem->booleanValue = false;
							out_valueItem->value_type = BOOLEAN;
						}
						else
							out_valueItem->value_type = UNDEFINED;
					}
					else if (av->item_type == STRING)
					{
						out_valueItem->value = (char*)av->array_value;
						out_valueItem->value_type = STRING;
					}
					else if (av->item_type == ARRAY)
					{
						out_valueItem->arrayValues = (vector<array_value>*) av->next;
						out_valueItem->value_type = ARRAY;
					}
					else if (av->item_type == OBJECT)
					{
						out_valueItem->jsonObject = (json_object*)av->jsonObject;
						out_valueItem->value_type = OBJECT;
					}

					return 0;
				}
			}

		}
		
		pos++;
	}

	if (ki != NULL)
	{
		if (ki->is_digit_value)
		{
			out_valueItem->numberValue = atol(ki->value);
			out_valueItem->value_type = NUMBER;
		}
		else if (ki->is_boolean_value)
		{
			if (strcmp(ki->value, "true") == 0)
			{
				out_valueItem->booleanValue = true;
				out_valueItem->value_type = BOOLEAN;
			}
			else if (strcmp(ki->value, "false") == 0)
			{
				out_valueItem->booleanValue = false;
				out_valueItem->value_type = BOOLEAN;
			}
			else
				out_valueItem->value_type = UNDEFINED;
		}
		else if (ki->is_array_value)
		{
			out_valueItem->arrayValues = (vector<array_value>*) &ki->arrayValues;
			out_valueItem->value_type = ARRAY;
		}
		else if (ki->next != NULL)
		{
			out_valueItem->jsonObject = (json_object*)ki->next;
			out_valueItem->value_type = OBJECT;
		}
		else
		{
			out_valueItem->value = (char*)ki->value;
			out_valueItem->value_type = STRING;
		}
	}
	else
		return 7;

	return 0;
}