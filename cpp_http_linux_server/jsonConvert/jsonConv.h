#pragma once

#include <stdio.h>
#include <cstdlib>
#include <unistd.h>
#include <string.h>
#include <queue>
#include <vector>

#include<stack>


using namespace std;

#ifndef JSON_CONVERT_FUNCS

	#define JSON_CONVERT_FUNCS
	
	#define MAX_KEY_NAME_SIZE 250
	
	#define MAX_VALUE_SIZE 1000

	#define MAX_ARRAY_VALUE_SIZE 1000

	#define MAX_PARSER_RECURSIVE_DEPP_COUNT 45

	//---------------makros for utf8 decode/encode---------------


	#define to_utf8_8bit(out_buff, in_codepoint, out_bytes_count)\
					out_buff[0] = (char)(0x7F & in_codepoint);\
					out_bytes_count = 1;

	#define to_utf8_16bit(out_buff, in_codepoint, out_bytes_count)\
					out_buff[0] = (char)(0xC0 | (in_codepoint >> 6));\
					out_buff[1] = (char)(0x80 | (in_codepoint & 0x3F));\
					out_bytes_count = 2;

	#define to_utf8_24bit(out_buff, in_codepoint, out_bytes_count)\
					out_buff[0] = (char)(0xE0 | (in_codepoint >> 12));\
					out_buff[1] = (char)(0x80 | ((in_codepoint >> 6) & 0x3F ));\
					out_buff[2] = (char)(0x80 | (in_codepoint & 0x3F));\
					out_bytes_count = 3;

	#define to_utf8_32bit(out_buff, in_codepoint, out_bytes_count)\
					out_buff[0] = (char)(0xF0 | (in_codepoint >> 18));\
					out_buff[1] = (char)(0x80 | ((in_codepoint >> 12) & 0x3F ));\
					out_buff[2] = (char)(0x80 | ((in_codepoint >> 6) & 0x3F ));\
					out_buff[3] = (char)(0x80 | (in_codepoint & 0x3F));\
					out_bytes_count = 4;

	
	#define to_utf8(out_buff, in_codepoint, out_bytes_count)\
					if(in_codepoint <= 0x7F) {to_utf8_8bit(out_buff, in_codepoint, out_bytes_count)}\
					else if(in_codepoint <= 0x7FF) {to_utf8_16bit(out_buff, in_codepoint, out_bytes_count)}\
					else if(in_codepoint <= 0xFFFF) {to_utf8_24bit(out_buff, in_codepoint, out_bytes_count)}\
					else if(in_codepoint <= 0x10FFFF) {to_utf8_32bit(out_buff, in_codepoint, out_bytes_count)}\
					else out_bytes_count = 0;
	

#endif

enum VALUE_TYPE { UNDEFINED, STRING, NUMBER, BOOLEAN, OBJECT, ARRAY };

struct array_value
{

	VALUE_TYPE item_type;
	char array_value[MAX_ARRAY_VALUE_SIZE];
	unsigned int value_size = 0;
	bool is_fraction = false;
	bool is_exponent = false;
	void * jsonObject = nullptr;
	void * next = nullptr;
};

struct key_item
{
	char keyName[MAX_KEY_NAME_SIZE];
	char value[MAX_VALUE_SIZE];
	unsigned int value_size = 0;
	vector<array_value> arrayValues;
	bool is_boolean_value = false;
	bool is_array_value = false;
	bool is_digit_value = false;
	bool is_fraction = false;
	bool is_exponent = false;
	void * next = nullptr;
};

struct json_object
{
	vector<key_item> key_items;
};

struct value_item
{
	VALUE_TYPE value_type;
	char * value;
	vector<array_value> * arrayValues;
	bool booleanValue = false;
	long numberValue = 0;
	json_object * jsonObject;
};

// All parse or stringify functions is called recursive. And when error ocurse and start_position is NULL then object is cleared and return code error. When succes then returns 0 and nesesery to free objects by clear functions   

int clearJsonObjectsPointers(json_object* jsonObject); //clear recursive json_object and free all allocated buffers and arrays and other json objects

int clearJsonObjectsArrays(vector<array_value> * arrayValues); //clear recursive json array and free all allocated buffers and arrays and other json objects

int parse_json(char * buffer, int bufferLen, int * start_position, json_object * jsonObject, unsigned int * stackLevel = NULL); // function parse buffer to json object. If start_position = NULL function clear objects if error ocurse. If success return 0 

int stringify_json(json_object * jsonObject, char * buffer, int bufferLen, int * start_position); // function stringify json object. If start_position = NULL function clear objects if error ocurse. If success return 0  

int get_json_value(json_object * jsonObject, char * keyName, value_item * out_valueItem); // return value if found by keyName and retunr to out_valueItem object


