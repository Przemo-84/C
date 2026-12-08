

#include "routerFunc.h"

#include <sys/types.h>
#include <sys/stat.h>
//#include <stdio.h>
//#include <stdlib.h>
#include <dirent.h>
#include <filesystem>
#include <curl/curl.h>

//#ifndef JSON_CONVERT_FUNCS
//
//#include"../jsonConvert/jsonConv.h"
//
//#endif


using namespace std;

//#ifndef HTTP_SERVER_CLSASS
//
//#include "httpServer.h"
//
//#endif

dataConnections * dataConn = NULL;

http_server * httpServer_ = NULL;

sql_module * sqlmodule = NULL;


// Method Options End oints6


int routerFunc_setDataPointers(dataConnections * dataC, http_server * server, sql_module * sqlm)
{
	if (dataC != NULL)
		dataConn = dataC;


	if (server != NULL)
		httpServer_ = server;

	if (sqlm != NULL)
		sqlmodule = sqlm;
	
	return 0;
}


rooting_callback_status send_json(int s2, sockaddr_in sa2, request * req)
{
	response resp;

	rooting_callback_status rcs;

	req_resp_header rh[] = {
		{"Access-Control-Allow-Origin", "*"},
		{"Access-Control-Allow-Methods", "*"},
		{"Access-Control-Allow-Headers", "*"},
		{"Connection", "keep-alive"},
		{"Keep-Alive", "timeout=5"},
	};

	memset((void*) & rcs, 0, sizeof(rooting_callback_status));

	rcs.status = REQUEST_STATUS_SUCCESS;
	rcs.returnValue = 0;

	int rhSize = sizeof(rh) / sizeof(req_resp_header);
	//memset(&resp, 0, sizeof(resp));

	for (int i = 0; i < rhSize; i++)
		http_server::addResponseHeader_item(&resp, rh[i].header_key, (int)strlen(rh[i].header_key), rh[i].header_value, (int)strlen(rh[i].header_value));

	http_server::setResponseContentType(&resp, APPLICATION_JSON);
	http_server::addResponseJSON_item(&resp, (char*)"key1", 4, (char*)"value1", 6);
	http_server::addResponseJSON_item(&resp, (char*)"key2", 4, (char*)"value2", 6);
	http_server::addResponseJSON_item(&resp, (char*)"key3", 4, (char*)"value3", 6);

	int ret = http_server::sendResponse(s2, &resp);

	rcs.returnValue = ret;

	if (ret <= 0)
		rcs.status = REQUEST_STATUS_FAILED;

	return rcs;
}

rooting_callback_status get_json(int s2, sockaddr_in sa2, request* req)
{
	response resp;

	req_resp_header req_resp_h;

	rooting_callback_status rcs;

	memset((void*)&req_resp_h, 0, sizeof(req_resp_header));

	req_resp_header rh[] = {
		{"Access-Control-Allow-Origin", "*"},
		{"Access-Control-Allow-Methods", "*"},
		{"Access-Control-Allow-Headers", "*"},
		{"Connection", "keep-alive"},
		{"Keep-Alive", "timeout=5"},
	};


	memset((void*)&rcs, 0, sizeof(rooting_callback_status));

	rcs.status = REQUEST_STATUS_SUCCESS;
	rcs.returnValue = 0;

	int rhSize = sizeof(rh) / sizeof(req_resp_header);
	//memset(&resp, 0, sizeof(resp));

	for (int i = 0; i < rhSize; i++)
		http_server::addResponseHeader_item(&resp, rh[i].header_key, (int)strlen(rh[i].header_key), rh[i].header_value, (int)strlen(rh[i].header_value));


	if ((strcmp(req->method, "POST") == 0) && http_server::getRequestHeader(req->headers, req->requestHeaders_count, &req_resp_h, (char*)"Content-Type", 12))
	{
		if (strcmp(req_resp_h.header_value, "application/json") == 0)
		{
			json_object jo;

			memset((void*)&jo, 0, sizeof(json_object));

			int pos = 0;

			int i = parse_json(req->bodyBuffer, req->bodyBuffer_size, &pos, &jo);

			if (i == 0)
			{
				char jsonBuffer[1500];
				memset((void*)jsonBuffer, 0, 1500);

				pos = 0;
				i = stringify_json(&jo, jsonBuffer, 1500, &pos);

				if (i == 0)
				{
					http_server::addResponseBuffer(&resp, jsonBuffer, (int)strlen(jsonBuffer));
				}
				else
					http_server::addResponseJSON_item(&resp, (char*)"json_object", 11, (char*)"false stringify", 15);
			}
			else
				http_server::addResponseJSON_item(&resp, (char*)"json_object", 11, (char*)"false parser", 12);	
		}
		else
			http_server::addResponseJSON_item(&resp, (char*)"json_object", 11, (char*)"false contnet type", 18);
	}
	else
		http_server::addResponseJSON_item(&resp, (char*)"json_object", 11, (char*)"false method", 12);

	http_server::setResponseContentType(&resp, APPLICATION_JSON);
	

	int ret = http_server::sendResponse(s2, &resp);

	rcs.returnValue = ret;

	if (ret <= 0)
		rcs.status = REQUEST_STATUS_FAILED;

	return rcs;
}

rooting_callback_status send_serverStatus(int s2, sockaddr_in sa2, request * req, pthread_t currentThread)
{
	response resp;

	rooting_callback_status rcs;

	memset((void*) & rcs, 0, sizeof(rooting_callback_status));

	rcs.status = REQUEST_STATUS_SUCCESS;
	rcs.returnValue = 0;

	req_resp_header rh[] = {
		{"Access-Control-Allow-Origin", "*"},
		{"Access-Control-Allow-Methods", "*"},
		{"Access-Control-Allow-Headers", "*"},
		{"Connection", "keep-alive"},
		{"Keep-Alive", "timeout=5"},
	};
	
	char htmlBody[1500];

	memset(htmlBody, 0, 1500);

	sprintf(htmlBody, "<HTML>\r\n<HEAD>\r\n<TITLE>\r\nHttp Linux Server\r\n</TITLE><meta name=\"viewport\" content=\"width=device-width, height=device-height, initial-scale=1.0\">\r\n</HEAD>\r\n<BODY>\r\n<br/><span style=\"position : relative; display: block; left: 20%; width: 70%; text-align:left; font-family: \'Tahoma\'; font-weight: bold; font-size:24px; letter-spacing:1px; word-spacing: 2px\">\r\nWelcome to Http linux Server!\r\n</span><br/><br/><span style=\" position: relative; display: block; left: 20%; width: 70%; text-align:left; font-family: \'Tahoma\'; font-size: 18px; letter-spacing:1px; word-spacing: 3px\">If you see this page, the Http Linux server is successfully installed and working. Further configuration is required.<br/><br/>\r\n</span></BODY>\r\n</HTML>\r\n");

	int rhSize = sizeof(rh) / sizeof(req_resp_header);
	//memset(&resp, 0, sizeof(resp));

	for(int i = 0; i < rhSize; i++)
		http_server::http_server::addResponseHeader_item(&resp, rh[i].header_key, (int)strlen(rh[i].header_key), rh[i].header_value, (int)strlen(rh[i].header_value));

	http_server::setResponseContentType(&resp, TEXT_HTML);
	http_server::addResponseBuffer(&resp, htmlBody, (int)strlen(htmlBody));

	int ret = http_server::sendResponse(s2, &resp);

	rcs.returnValue = ret;
	
	if (ret <= 0)
		rcs.status = REQUEST_STATUS_FAILED;

	return rcs;
}

rooting_callback_status send_serverError(int s2, int code, char * message, int messageSize, char * allow_origin, bool allow_credentials)
{

	response resp;

	rooting_callback_status rcs;

	memset((void*) & rcs, 0, sizeof(rooting_callback_status));

	rcs.status = REQUEST_STATUS_SUCCESS;
	rcs.returnValue = 0;

	req_resp_header rh[] = {
		{"Access-Control-Allow-Origin", ""},
		{"Access-Control-Allow-Credentials", ""},
		{"Access-Control-Allow-Methods", "*"},
		{"Access-Control-Allow-Headers", "*"},
		{"Connection", "keep-alive"},
		{"Keep-Alive", "timeout=5"},
	};

	int rhSize = sizeof(rh) / sizeof(req_resp_header);
	//memset(&resp, 0, sizeof(resp));

	if (allow_origin != NULL && strlen(allow_origin) < MAX_HEADER_VALUE_SIZE && strlen(allow_origin) > 0)
		strcpy(rh[0].header_value, allow_origin);
	else
		strcpy(rh[0].header_value, "*");

	if (allow_credentials)
		strcpy(rh[1].header_value, "true");
	else 
		strcpy(rh[1].header_value, "false");

	for (int i = 0; i < rhSize; i++)
		http_server::http_server::addResponseHeader_item(&resp, rh[i].header_key, (int)strlen(rh[i].header_key), rh[i].header_value, (int)strlen(rh[i].header_value));

	http_server::setResponseStatus(&resp, code);
	http_server::setResponseMessage(&resp, message, messageSize);
	http_server::setResponseContentType(&resp, TEXT_HTML);

	char htmlBody[1500];

	memset(htmlBody, 0, 1500);

	sprintf(htmlBody, "<HTML>\r\n<HEAD>\r\n<TITLE>\rHttp linux server\r\n</TITLE><meta name=\"viewport\" content=\"width=device-width, height=device-height, initial-scale=1.0\">\r\n</HEAD>\r\n<BODY>\r\n<br/><span style=\"position : relative; display: block; left: 20%; width: 60%; text-align:center; font-family: \'Tahoma\'; font-weight: bold; font-size:24px; letter-spacing:1px; word-spacing: 2px\">\r\nWelcome to Http Linux Server!\r\n</span><br/><br/><span style=\" position: relative; display: block; left: 20%; width: 60%; text-align:center; font-family: \'Tahoma\'; font-size: 18px; letter-spacing:1px; word-spacing: 3px\">Error Code: %d %s<br/><br/>\r\n</span></BODY>\r\n</HTML>\r\n", code, message);

	http_server::addResponseBuffer(&resp, htmlBody, (int)strlen(htmlBody));

	int ret = http_server::sendResponse(s2, &resp);

	rcs.returnValue = ret;

	if (ret <= 0)
		rcs.status = REQUEST_STATUS_FAILED;

	return rcs;
}






