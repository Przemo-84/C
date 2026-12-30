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
#include <signal.h>
#include <sys/signalfd.h>


#ifndef HTTP_SERVER_CLSASS

	#define HTTP_SERVER_CLSASS

#endif

#define MAX_REQ_BUFFER 25000

#define MAX_RESP_BUFFER 25000

#define MAX_HEADER_ITEM_SISE 50

#define MAX_HEADER_KEY_SIZE 250

#define MAX_HEADER_VALUE_SIZE 1000

#define MAX_REQUEST_HEADERS 200

#define MAX_PARAM_NAME_SIZE 50

#define MAX_PARAM_VALUE_SIZE 1000

#define MAX_REQUEST_PARAMS 200

#define MAX_COOKIE_NAME_SIZE 50

#define MAX_COOKIE_VALUE_SIZE 200

#define MAX_REQ_RESP_MESSAGE_SIZE 150

#define THREAD_POOL_COUNT 10

#define MAX_ACCEPT_SOCKETS_COUNT 200 // if 0 then no limit is set

#define MAX_READ_SOCKET_TIMEOUT 6000 // ms per complete request

#define MAX_SEND_SOCKET_TIMEOUT 6000 // ms per complete write


#define NULL_BODY 0
#define TEXT_PLAIN 1
#define TEXT_HTML 2
#define APPLICATION_JSON 3


using namespace std;

struct socket_request
{
	int socket;
	int recvLen;
	char buffer[MAX_REQ_BUFFER];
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
	char method[MAX_HEADER_ITEM_SISE];
	char path[MAX_HEADER_ITEM_SISE];
	char protocol[MAX_HEADER_ITEM_SISE];
	char host[MAX_HEADER_ITEM_SISE];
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

struct req_resp
{
	char method[MAX_HEADER_ITEM_SISE] = "";
	char path[MAX_HEADER_ITEM_SISE] = "";
	url_params * params = nullptr;
	int requestParams_count = 0;
	char protocol[25]="HTTP/1.1\0";
	int status = 200;
	char message[MAX_REQ_RESP_MESSAGE_SIZE] = "OK\0";
	int contentType = 0; // 0 null body; 1 - text/plain; 2 - text/html; 3 - application/json
	vector<req_resp_header> req_respHeaders;
	queue<json_body> jsonBody;
	int bodyBuffer_size = 0;
	char * bodyBuffer = NULL;
};

enum status_codes { REQUEST_STATUS_SUCCESS, REQUEST_STATUS_FAILED, REQUEST_STATUS_PENDING, REQUEST_STATUS_FORBIDDEN, REQUEST_STATUS_SEND_FAILED};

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
	char method[MAX_HEADER_ITEM_SISE];
	char path[MAX_HEADER_ITEM_SISE];
	rooting_functionPointer rfp;
};


class http_server
{

private:


public:


	thread * listen_thread = NULL;

	vector <pthread_t> processRequest_thread;

	condition_variable cv_threads;

	condition_variable cv_requestBuffer;

	mutex mutex_, request_threadMutex, requestThread_queueMutex;

	int signalFd = -1;

	sockaddr_in sa1;
	int s1 = 0;

	http_server();

	~http_server();

	int init_server(int port, const char * address);

	void clearThreads(bool is_error);

	static int listenSocket(http_server* httpServer, int s1_, int sfd);

	static void * processRequest(void* args);

	int requestRoute(int s2, sockaddr_in sa2, request* req, pthread_t currentThread);

	static int requestParse(char * buffer, int bufferLen, request *  req);
	static int req_respParse(char * buffer, int bufferLen, req_resp * req);

	static int clearRequestPointers(request * req);
	static int clearreq_respPointers(req_resp * resp);

	static bool getRequestHeader(req_resp_header * in_requestHeaders, int in_headersSize, req_resp_header * out_requestHeader, char * keyName, int keyName_size);
	static bool getreq_respHeader(vector<req_resp_header>* in_requestHeaders, req_resp_header* out_requestHeader, char* keyName, int keyName_size);

	static int parseCookie(char* buffer, int bufferLen, vector<request_cookie>* req_cookies);
	static bool getCookie(vector<request_cookie> * req_cookies, char* cookieName, char* returnValue, int returnValue_size);
	static int clearCookies(vector<request_cookie>* cookies);


	static int setreq_respStatus(req_resp * resp, int statusCode);
	static int setreq_respMessage(req_resp * resp, char * message, int messageSize);
	static int setreq_respContentType(req_resp * resp, int contentType);
	static int addreq_respBuffer(req_resp * resp, char * buffer, int bufferSize);
	static int addreq_respHeader_item(req_resp * resp, char * name, int nameSize, char * value, int valueSize);

	static int send_req_resp(int s2, req_resp * resp);


};



