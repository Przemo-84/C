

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


rooting_callback_status send_json(int s2, sockaddr_in sa2, request * req, pthread_t currentThread)
{
	req_resp resp;

	rooting_callback_status rcs;
	char req_respJson[100];

	memset(req_respJson, 0, 100);
	int req_respJson_size;

	req_resp_header rh[] = {
		{"Access-Control-Allow-Origin", "*"},
		{"Access-Control-Allow-Methods", "*"},
		{"Access-Control-Allow-Headers", "*"},
		{"Connection", "close"}
	};

	memset((void*) & rcs, 0, sizeof(rooting_callback_status));

	rcs.status = REQUEST_STATUS_SUCCESS;
	rcs.returnValue = 0;

	int rhSize = sizeof(rh) / sizeof(req_resp_header);
	//memset(&resp, 0, sizeof(resp));

	for (int i = 0; i < rhSize; i++)
		http_server::addreq_respHeader_item(&resp, rh[i].header_key, (int)strlen(rh[i].header_key), rh[i].header_value, (int)strlen(rh[i].header_value));

	http_server::setreq_respContentType(&resp, APPLICATION_JSON);

	req_respJson_size = sprintf(req_respJson, "{\"key1\": \"value1\",\"key2\": \"value2\",\"key3\": \"value3\"}");

	http_server::addreq_respBuffer(&resp, req_respJson, req_respJson_size);

	int ret = http_server::send_req_resp(s2, &resp);

	rcs.returnValue = ret;

	if (ret == -4 || ret == -5)
		rcs.status = REQUEST_STATUS_SEND_FAILED;
	else if (ret <= 0)
		rcs.status = REQUEST_STATUS_FAILED;

	return rcs;
}

rooting_callback_status get_json(int s2, sockaddr_in sa2, request* req, pthread_t currentThread)
{
	req_resp resp;

	req_resp_header req_resp_h;

	rooting_callback_status rcs;

	char jsonBuffer[25000];

	char req_respJson[100];

	int req_respJson_size = 0;

	json_object jo{};

	memset((void*)&req_resp_h, 0, sizeof(req_resp_header));

	memset(jsonBuffer, 0, sizeof(jsonBuffer));
	memset(req_respJson, 0, 100);

	req_resp_header rh[] = {
		{"Access-Control-Allow-Origin", "*"},
		{"Access-Control-Allow-Methods", "*"},
		{"Access-Control-Allow-Headers", "*"},
		{"Connection", "close"}
	};


	memset((void*)&rcs, 0, sizeof(rooting_callback_status));

	rcs.status = REQUEST_STATUS_SUCCESS;
	rcs.returnValue = 0;

	int rhSize = sizeof(rh) / sizeof(req_resp_header);
	//memset(&resp, 0, sizeof(resp));

	for (int i = 0; i < rhSize; i++)
		http_server::addreq_respHeader_item(&resp, rh[i].header_key, (int)strlen(rh[i].header_key), rh[i].header_value, (int)strlen(rh[i].header_value));


	if ((strcmp(req->method, "POST") == 0) && http_server::getRequestHeader(req->headers, req->requestHeaders_count, &req_resp_h, (char*)"Content-Type", 12))
	{
		if (strncmp(req_resp_h.header_value, "application/json",(size_t)16) == 0)
		{
			if (req_resp_h.header_value[16] != ';' && req_resp_h.header_value[16] != '\0' && req_resp_h.header_value[16] != ' ')
			{
				req_respJson_size = sprintf(req_respJson, "{\"json_object\": \"false contnet type\"}");
				http_server::setreq_respStatus(&resp, 400);
				http_server::setreq_respMessage(&resp, (char*)"Bad Request", 11);
			}
			else
			{
				int i = parse_json(req->bodyBuffer, req->bodyBuffer_size, NULL, &jo);

				if (i == 0)
				{
					i = stringify_json(&jo, jsonBuffer, sizeof(jsonBuffer), NULL);

					if (i == 0)
					{
						int l = (int)strlen(jsonBuffer);
						http_server::addreq_respBuffer(&resp, jsonBuffer, l);
					}
					else
					{
						req_respJson_size = sprintf(req_respJson, "{\"json_object\": \"false stringify\"}");
						http_server::setreq_respStatus(&resp, 500);
						http_server::setreq_respMessage(&resp, (char*)"Internal Server Error", 21);
					}

					clearJsonObjectsPointers(&jo);
				}
				else
				{
					req_respJson_size = sprintf(req_respJson, "{\"json_object\": \"false parser\"}");
					http_server::setreq_respStatus(&resp, 400);
					http_server::setreq_respMessage(&resp, (char*)"Bad Request", 11);
				}
			}
		}
		else
		{
			req_respJson_size = sprintf(req_respJson, "{\"json_object\": \"false contnet type\"}");
			http_server::setreq_respStatus(&resp, 400);
			http_server::setreq_respMessage(&resp, (char*)"Bad Request", 11);
		}
	}
	else
	{
		req_respJson_size = sprintf(req_respJson, "{\"json_object\": \"false method\"}");
		http_server::setreq_respStatus(&resp, 400);
		http_server::setreq_respMessage(&resp, (char*)"Bad Request", 11);
	}

	http_server::setreq_respContentType(&resp, APPLICATION_JSON);

	if (resp.status == 400 || resp.status == 500)
		http_server::addreq_respBuffer(&resp, req_respJson, req_respJson_size);

	int ret = http_server::send_req_resp(s2, &resp);

	rcs.returnValue = ret;

	if (ret == -4 || ret == -5)
		rcs.status = REQUEST_STATUS_SEND_FAILED;
	else if (ret <= 0)
		rcs.status = REQUEST_STATUS_FAILED;

	return rcs;
}

rooting_callback_status send_serverStatus(int s2, sockaddr_in sa2, request * req, pthread_t currentThread)
{
	req_resp resp;

	rooting_callback_status rcs;

	memset((void*) & rcs, 0, sizeof(rooting_callback_status));

	rcs.status = REQUEST_STATUS_SUCCESS;
	rcs.returnValue = 0;

	req_resp_header rh[] = {
		{"Access-Control-Allow-Origin", "*"},
		{"Access-Control-Allow-Methods", "*"},
		{"Access-Control-Allow-Headers", "*"},
		{"Connection", "close"}
	};
	
	char htmlBody[1500];

	memset(htmlBody, 0, 1500);

	sprintf(htmlBody, "<HTML>\r\n<HEAD>\r\n<TITLE>\r\nHttp Linux Server\r\n</TITLE><meta name=\"viewport\" content=\"width=device-width, height=device-height, initial-scale=1.0\">\r\n</HEAD>\r\n<BODY>\r\n<br/><span style=\"position : relative; display: block; left: 20%%; width: 70%%; text-align:left; font-family: \'Tahoma\'; font-weight: bold; font-size:24px; letter-spacing:1px; word-spacing: 2px\">\r\nWelcome to Http linux Server!\r\n</span><br/><br/><span style=\" position: relative; display: block; left: 20%%; width: 70%%; text-align:left; font-family: \'Tahoma\'; font-size: 18px; letter-spacing:1px; word-spacing: 3px\">If you see this page, the Http Linux server is successfully installed and working. Further configuration is required.<br/><br/>\r\n</span></BODY>\r\n</HTML>\r\n");

	int rhSize = sizeof(rh) / sizeof(req_resp_header);
	//memset(&resp, 0, sizeof(resp));

	for(int i = 0; i < rhSize; i++)
		http_server::http_server::addreq_respHeader_item(&resp, rh[i].header_key, (int)strlen(rh[i].header_key), rh[i].header_value, (int)strlen(rh[i].header_value));

	http_server::setreq_respContentType(&resp, TEXT_HTML);
	http_server::addreq_respBuffer(&resp, htmlBody, (int)strlen(htmlBody));

	int ret = http_server::send_req_resp(s2, &resp);

	rcs.returnValue = ret;
	
	if (ret == -4 || ret == -5)
		rcs.status = REQUEST_STATUS_SEND_FAILED;
	else if (ret <= 0)
		rcs.status = REQUEST_STATUS_FAILED;

	return rcs;
}

rooting_callback_status send_serverError(int s2, int code, char * message, int messageSize, char * allow_origin, bool allow_credentials)
{

	req_resp resp;

	rooting_callback_status rcs;

	memset((void*) & rcs, 0, sizeof(rooting_callback_status));

	rcs.status = REQUEST_STATUS_SUCCESS;
	rcs.returnValue = 0;

	req_resp_header rh[] = {
		{"Access-Control-Allow-Origin", ""},
		{"Access-Control-Allow-Credentials", ""},
		{"Access-Control-Allow-Methods", "*"},
		{"Access-Control-Allow-Headers", "*"},
		{"Connection", "close"}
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
		http_server::http_server::addreq_respHeader_item(&resp, rh[i].header_key, (int)strlen(rh[i].header_key), rh[i].header_value, (int)strlen(rh[i].header_value));

	http_server::setreq_respStatus(&resp, code);
	http_server::setreq_respMessage(&resp, message, messageSize);
	http_server::setreq_respContentType(&resp, TEXT_HTML);

	char htmlBody[1500];

	memset(htmlBody, 0, 1500);

	sprintf(htmlBody, "<HTML>\r\n<HEAD>\r\n<TITLE>\rHttp linux server\r\n</TITLE><meta name=\"viewport\" content=\"width=device-width, height=device-height, initial-scale=1.0\">\r\n</HEAD>\r\n<BODY>\r\n<br/><span style=\"position : relative; display: block; left: 20%%; width: 60%%; text-align:center; font-family: \'Tahoma\'; font-weight: bold; font-size:24px; letter-spacing:1px; word-spacing: 2px\">\r\nWelcome to Http Linux Server!\r\n</span><br/><br/><span style=\" position: relative; display: block; left: 20%%; width: 60%%; text-align:center; font-family: \'Tahoma\'; font-size: 18px; letter-spacing:1px; word-spacing: 3px\">Error Code: %d %s<br/><br/>\r\n</span></BODY>\r\n</HTML>\r\n", code, message);

	http_server::addreq_respBuffer(&resp, htmlBody, (int)strlen(htmlBody));

	int ret = http_server::send_req_resp(s2, &resp);

	rcs.returnValue = ret;

	if (ret == -4 || ret == -5)
		rcs.status = REQUEST_STATUS_SEND_FAILED;
	else if (ret <= 0)
		rcs.status = REQUEST_STATUS_FAILED;

	return rcs;
}






