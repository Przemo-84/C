#pragma once

#include <stdlib.h>
#include <iostream>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <cstdlib>
#include <bits/stdc++.h>
#include <queue>
#include <thread>
#include <algorithm>
#include <mutex>
#include <pthread.h>
#include <cstddef>



#ifndef HTTP_SERVER_CLSASS

	#define HTTP_SERVER_CLSASS

#endif

#define MAX_REQ_RESP_BUFFER 15000

#define MAX_HEADER_KEY_SIZE 250

#define MAX_HEADER_VALUE_SIZE 1000

#define MAX_REQUEST_HEADER 200

#define MAX_PARAM_NAME_SIZE 50

#define MAX_PARAM_VALUE_SIZE 1000

#define MAX_REQUEST_PARAMS 200

#define MAX_COOKIE_NAME_SIZE 50

#define MAX_COOKIE_VALUE_SIZE 200

#define MAX_RESPONSE_MESSAGE_SIZE 150

#define THREAD_POOL_COUNT 10

#define MAX_ACCEPT_SOCKETS_COUNT 100

#define MAX_REEAD_SOCKET_TIMEOUT 6000000 // max read socket timeout in microseconds(currnet timeout = 6s)


#define NULL_BODY 0
#define TEXT_PLAIN 1
#define TEXT_HTML 2
#define APPLICATION_JSON 3



using namespace std;

struct socket_request
{
	int socket;
	int recvLen;
	char buffer[MAX_REQ_RESP_BUFFER];
	sockaddr_in sAddr;
};

struct request_cookie
{
	char cookie_name[MAX_COOKIE_NAME_SIZE];
	char cookie_value[MAX_COOKIE_VALUE_SIZE];
};

struct req_resp_header
{
	char header_key[MAX_HEADER_KEY_SIZE];
	char header_value[MAX_HEADER_VALUE_SIZE];
};

struct url_params
{
	char param_name[MAX_HEADER_KEY_SIZE];
	char param_value[MAX_HEADER_VALUE_SIZE];
};


struct request
{
	char method[50];
	char path[500];
	char protocol[50];
	char host[50];
	int requestHeaders_count;
	int requestParams_count;
	int max_requestHeaders_count;
	int max_requestParams_count;
	req_resp_header * headers;
	url_params * params;
	int bodyBuffer_size;
	char * bodyBuffer;
};

struct json_body
{
	char json_key[MAX_HEADER_KEY_SIZE];
	char json_value[MAX_HEADER_VALUE_SIZE];
};

struct response
{
	char protocol[25]="HTTP/1.1\0";
	int status = 200;
	char message[MAX_RESPONSE_MESSAGE_SIZE] = "OK\0";
	int contentType = 0; // 0 null body; 1 - text/plain; 2 - text/html; 3 - applicatiuon/json
	vector<req_resp_header> responseHeaders;
	queue<json_body> jsonBody;
	int bodyBuffer_size = 0;
	char * bodyBuffer = NULL;
};

enum status_codes { REQUEST_STATUS_SUCCESS, REQUEST_STATUS_FAILED, REQUEST_STATUS_PENDING, REQUEST_STATUS_FORBIDDEN};

struct rooting_callback_status
{
	status_codes status;
	int returnValue;
	char allow_origin[MAX_HEADER_VALUE_SIZE];
	bool allow_credentials = false;
};

typedef void * PENDING_PROC(void* args);

struct processRequest_pendingArgs
{
	sockaddr_in sa2;
	void * httpServer_;
	void * sqlmodule;
	int s2;
	void * jsonOb;
	void * cookies;

	PENDING_PROC * pendingProc;
};

struct requestThread
{
	socket_request sr;
	void * httpServer;
};

struct threadData
{
	char threadName[150];
	void * httpServer;
};

typedef  rooting_callback_status (*rooting_functionPointer)(int s2, sockaddr_in sa2, request * req, pthread_t currentThread);

struct rootingCallback
{
	char method[50];
	char path[250];
	rooting_functionPointer rfp;
};


class http_server
{

private:


public:


	thread * listen_thread = NULL;
	pthread_t  * mainApp_thread;

	vector <pthread_t> processRequest_thread;

	condition_variable cv_threads;

	condition_variable cv_requestBuffer;

	mutex mutex_, request_threadMutex, requestThread_queueMutex, requsetBufferMutex;

	sockaddr_in sa1;
	int s1 = 0;

	http_server();

	~http_server();

	int init_server(int port);


	void claerThreads();

	static int listenSocket(int s1, http_server* httpServer);

	static void * processRequest(void* args);

	int requestRoute(int s2, sockaddr_in sa2, request* req, pthread_t currentThread);

	static int requestParse(char * buffer, int bufferLen, request *  req);
	static int responseParse(char * buffer, int bufferLen, response * req);

	static int clearRequestPointers(request * req);
	static int clearResponsePointers(response * resp);

	static bool getRequestHeader(req_resp_header * in_requestHeaders, int in_headersSize, req_resp_header * out_requestHeader, char * keyName, int keyName_size);
	static bool getResponseHeader(vector<req_resp_header>* in_requestHeaders, req_resp_header* out_requestHeader, char* keyName, int keyName_size);

	static int parseCookie(char* buffer, int bufferLen, vector<request_cookie>* req_cookies);
	static bool getCookie(vector<request_cookie> * req_cookies, char* cookieName, char* returnValue, int returnValue_size);
	static int clearCookies(vector<request_cookie>* cookies);


	static int setResponseStatus(response * resp, int statusCode);
	static int setResponseMessage(response * resp, char * message, int messageSize);
	static int setResponseContentType(response * resp, int contentType);
	static int addResponseBuffer(response * resp, char * buffer, int bufferSize);
	static int addResponseHeader_item(response * resp, char * name, int nameSize, char * value, int valueSize);
	static int addResponseJSON_item(response * resp, char * key, int keySize, char * value, int valueSize);

	static int sendResponse(int s2, response * resp);

	static int sendRequest(int s1, sockaddr_in sa1, request * req);

};



