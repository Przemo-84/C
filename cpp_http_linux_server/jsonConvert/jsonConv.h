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

	#define MAX_PARSER_RECURSIVE_DEPP_COUNT 4

#endif

enum VALUE_TYPE { UNDEFINED, STRING, NUMBER, BOOLEAN, OBJECT, ARRAY };

struct array_value
{

	VALUE_TYPE item_type;
	char array_value[MAX_ARRAY_VALUE_SIZE];
	bool is_fraction;
	void * jsonObject;
	void * next;
};

struct key_item
{
	char keyName[MAX_KEY_NAME_SIZE];
	char value[MAX_VALUE_SIZE];
	vector<array_value> arrayValues;
	bool is_boolean_value;
	bool is_array_value;
	bool is_digit_value;
	bool is_fraction; 
	void * next;
};

struct json_object
{
	vector<key_item> key_items;
};

struct value_item
{
	VALUE_TYPE value_type;
	char* value;
	vector<array_value> * arrayValues;
	bool booleanValue;
	long numberValue;
	json_object * jsonObject;
};

// All parse or stringify functions is called recursive. And when error ocurse and start_position is NULL then object is cleared and return code error. When succes then returns 0 and nesesery to free objects by clear functions   

int clearJsonObjectsPointers(json_object* jsonObject); //clear recursive json_object and free all allocated buffers and arrays and other json objects

int clearJsonObjectsArrays(vector<array_value> * arrayValues); //clear recursive json array and free all allocated buffers and arrays and other json objects

int parse_json_array(char * buffer, int bufferLen, int * start_position, vector<array_value> * array_values, unsigned int * stackLevel = NULL); // function parse only array. If start_position = NULL function clear objects if error ocurse. If success return 0 

int parse_json(char * buffer, int bufferLen, int * start_position, json_object * jsonObject, unsigned int * stackLevel = NULL); // function parse buffer to json object. If start_position = NULL function clear objects if error ocurse. If success return 0 

int stringify_json_array(vector<array_value>* arrayValues, char * buffer, int bufferLen, int * start_position); // function stringify only array. If start_position = NULL function clear objects if error ocurse. If success return 0 

int stringify_json(json_object * jsonObject, char * buffer, int bufferLen, int * start_position); // function stringify json object. If start_position = NULL function clear objects if error ocurse. If success return 0  

int get_json_value(json_object * jsonObject, char * keyName, value_item * out_valueItem); // return value if found by keyName and retunr to out_valueItem object


