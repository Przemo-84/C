
#include "httpServer.h"
#include <sys/time.h>
#include <sys/ioctl.h>
#include <sys/poll.h>
#include <chrono>
#include <cerrno>
#include <atomic>
#include "../headers/mainApp.h"

#define _CRTDBG_MAP_ALLOC

#ifndef HELP_FUNCS

    #include "../helpFunc/helpFuncs.h"

#endif


#ifndef JSON_CONVERT_FUNCS

    #include"../jsonConvert/jsonConv.h"

#endif


#ifndef ROOTER_FUNCS

    #include "routerFunc.h"

#endif

using namespace chrono;

#define timestamp_miliseconds duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();



const int mimeTypesCount = 4;
const int httpProtocolsCount = 4;
const int methodsCount = 9;

char * methods_[methodsCount] = {(char*)"GET", (char*)"POST", (char*)"PUT", (char*)"OPTIONS", (char*)"HEAD", (char*)"TRACE", (char*)"DELETE", (char*)"PATH", (char*)"CONNECT"};
char * httpProtocols[httpProtocolsCount] = { (char*)"HTTP/1.0", (char*)"HTTP/1.1", (char*)"HTTP/2.0", (char*)"HTTP/3.0" };
char * mimeTypes[mimeTypesCount] = {(char *)"", (char*)"text/plain", (char*)"text/html", (char*)"application/json"};

rootingCallback rootingCallbackFunctions[] = {
	{"GET", "/",(rooting_functionPointer)&send_serverStatus},
    {"GET", "/getJson",(rooting_functionPointer)&send_json},
    {"POST", "/",(rooting_functionPointer)&get_json}
};

int rootingCallbackFunctions_size = sizeof(rootingCallbackFunctions) / sizeof(rootingCallback);

queue<requestThread > rT_queue;

atomic<bool> is_init(false);


http_server::http_server()
{
    printf("\033[22;36m");

	printf("Http_server utworzono.....\n\n");

    printf("\033[22;0m");

}

http_server::~http_server()
{
    printf("\033[22;36m");

	printf("Http_server dezaktywowano.....\n\n");

    printf("\033[22;0m");

}

int http_server::init_server(int port, const char * address)
{
    pthread_t pt;
    is_init.store(true, std::memory_order_relaxed);
    int on = 1;
    sigset_t mask;

    sigemptyset(&mask);
    sigaddset(&mask, SIGQUIT);
    sigaddset(&mask, SIGINT);
    sigaddset(&mask, SIGTERM);

    if (pthread_sigmask(SIG_BLOCK, &mask, nullptr) != 0)
        return 1;

    signalFd = signalfd(-1, &mask, SFD_NONBLOCK | SFD_CLOEXEC);

    if (signalFd == -1)
        return 1;

    memset(&sa1, 0, sizeof(sa1));

    s1 = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

    if (s1 < 0)
    {
        close(s1);
        return 1;
    }

   int result = setsockopt(s1, SOL_SOCKET, SO_REUSEADDR, (char*)&on, sizeof(on));

   if (result < 0)
   {
       close(s1);
       return 1;
   }
  
    result = ioctl(s1, FIONBIO, (char*)&on);

    if (result < 0)
    {
        close(s1);
        return 1;
    }

    sa1.sin_family = AF_INET;
    sa1.sin_port = htons((uint16_t)port);
    sa1.sin_addr.s_addr = inet_addr(address);
   /* sa1.sin_addr.s_addr = htonl(INADDR_ANY);*/

    if (bind(s1, (sockaddr*)&sa1, sizeof(sa1)) != 0)
    {
        close(s1);
        if (errno == EADDRINUSE)
            return 2;

        return 1;
    }

   result =  listen(s1, SOMAXCONN);

   if(result < 0){
       close(s1);
       return 1;
   }

    for (int i = 0; i < THREAD_POOL_COUNT; i++)
    {
        threadData * threadD = (threadData*)calloc(1, sizeof(threadData));

        sprintf(threadD->threadName, "Thread_id %d", i + 1);
        threadD->httpServer = (void*)this;

        if (pthread_create(&pt, NULL, http_server::processRequest, (void*)threadD) != 0)
        {
            close(s1);
            s1 = -1;
            free(threadD);
         
            clearThreads(true);
            return 3;
        }

        processRequest_thread.push_back(pt);
    }

    try 
    {
        listen_thread = new thread(http_server::listenSocket, this, s1, signalFd);
    }
    catch (std::system_error&)
    {
        close(s1);
        s1 = -1;
        listen_thread = nullptr;
        clearThreads(true);
        return 4;
    }

    return 0;
}

//bool http_server::is_requestThread_empty() { return !rT.empty();}


int http_server::listenSocket(http_server * httpServer, int s1_, int sfd)
{
    sockaddr_in sa2;
    int s2=0;
    unsigned int len = 0;

    int timeout = 1000; // miliseconds

 
    requestThread  rT;

    struct pollfd fds[2] = { {s1_, POLLIN,0},{sfd, POLLIN,0} };

    while (1)
    {
        memset(&sa2, 0, sizeof(sa2));

        len = sizeof(sa2);

        int result = poll(fds, 2, timeout);

        if (!is_init.load(std::memory_order_relaxed))
        {
            close(s1_);
            break;
        }

        if (result > 0)
        {
  
            if (fds[1].revents & POLLIN)
            {
                close(s1_);
                break;
            }
            else if (fds[0].revents & POLLIN)
            {
                s2 = accept(s1_, (sockaddr*)&sa2, &len);

                if (s2 >= 0)
                {
                    if (!is_init.load(std::memory_order_relaxed))
                    {
                        close(s2);
                        close(s1_);
                        break;
                    }

                    memset(&rT, 0, sizeof(requestThread));

                    rT.sr.socket = s2;
                    memcpy(&rT.sr.sAddr, &sa2, sizeof(sa2));

                    unique_lock<mutex> processReqMutex(httpServer->requestThread_queueMutex);


                    while (is_init.load(std::memory_order_relaxed) && MAX_ACCEPT_SOCKETS_COUNT > 0 && rT_queue.size() >= MAX_ACCEPT_SOCKETS_COUNT)
                    {
                        httpServer->cv_requestBuffer.wait(processReqMutex);
                    }

                    if (!is_init.load(std::memory_order_relaxed))
                    {
                        processReqMutex.unlock();

                        close(s2);
                        close(s1_);

                        break;
                    }
                   
                    rT_queue.push(rT);
               
                    processReqMutex.unlock();
                    httpServer->cv_threads.notify_one();
                
                }
                 
            }
      
        }
    
    }

    return 0;
}



void * http_server::processRequest(void * args)
{
    threadData  * threadD = (threadData*)args;
    http_server * httpS = (http_server*)threadD->httpServer;
    pthread_t currentThread = pthread_self();
    request * req = NULL;
    int ret = 0;
    char* host = NULL;
    int recvLen = 0;
    char buffer[MAX_REQ_BUFFER];

    string contenLength_str("content-length");

    while (1)
    {

        unique_lock<mutex> requestThread_queueMutex(httpS->requestThread_queueMutex);

        httpS->cv_threads.wait(requestThread_queueMutex, [] { if (!rT_queue.empty() || !is_init.load(std::memory_order_relaxed)) return true; else return false; });


        if (rT_queue.empty())
            break;

        
        requestThread rT = (requestThread)(rT_queue.front());

        rT_queue.pop();

        if (!is_init.load(std::memory_order_relaxed))
        {
            close(rT.sr.socket);

            break;
        }

        requestThread_queueMutex.unlock();

        httpS->cv_requestBuffer.notify_one();
          
        //printf("\033[22;96m\nThread Name : %s | request buffer size = %d\033[22;0m\n", threadD->threadName, (int)rT_queue.size());

        //cout.flush();

        int s2 = rT.sr.socket;

        pollfd recvFd[] = { {s2, POLLIN, 0},{httpS->signalFd, POLLIN , 0} };
        const auto deadline = steady_clock::now() + milliseconds(MAX_READ_SOCKET_TIMEOUT);
        int reqStatus = 1; // 0 complete, 1 timeout, 2 bad request, 3 too large, 4 disconnected/error

        while (true)
        {
            const auto now = steady_clock::now();
            if (now >= deadline)
                break;

            const auto remaining = deadline - now;
            auto timeout = duration_cast<milliseconds>(remaining);
            if (timeout < remaining)
                timeout += milliseconds(1);

            ret = poll(recvFd, 2, static_cast<int>(timeout.count()));

            if (ret == 0)
                break;

            if (ret < 0)
            {
                if (errno == EINTR)
                    continue;

                reqStatus = 4;
                break;
            }

            if (recvFd[1].revents & POLLIN)
            {
                close(s2);
                reqStatus = -1;
                break; 
            }

            if (recvFd[0].revents & POLLNVAL)
            {
                reqStatus = 4;
                break;
            }

            if (steady_clock::now() >= deadline)
                break;

            // A peer may close its write side while data is still queued.
            if (!(recvFd[0].revents & (POLLIN | POLLHUP | POLLERR)))
                continue;

            recvLen = static_cast<int>(recv(s2, buffer, sizeof(buffer), MSG_DONTWAIT));
            if (recvLen < 0 && errno == EINTR)
                continue;

            if (recvLen < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)
                && !(recvFd[0].revents & (POLLHUP | POLLERR)))
                continue;

            if (recvLen <= 0)
            {
                reqStatus = 4;
                break;
            }

            if (recvLen + rT.sr.recvLen >= MAX_REQ_BUFFER)
            {
                reqStatus = 3;
                break;
            }

            memcpy(&rT.sr.buffer[rT.sr.recvLen], buffer, (size_t)recvLen);
            rT.sr.recvLen += recvLen;
            rT.sr.buffer[rT.sr.recvLen] = '\0';

            ULONG search_pointer = (ULONG)strstr(rT.sr.buffer, "\r\n\r\n");

            if (search_pointer > 0)
            {
                ULONG endBufferPointer = (ULONG)&rT.sr.buffer[rT.sr.recvLen - 1];

                int currentdHeaders_index = (int) (endBufferPointer - search_pointer);

                int bodyBufferIndex = (int)(rT.sr.recvLen - (currentdHeaders_index + 1)) + 4;

                string buffer_str(rT.sr.buffer, bodyBufferIndex - 4);

                unsigned int contentLength_str_size = 10;
                char * contentLength_str = (char*) calloc(sizeof(char), (size_t)(contentLength_str_size + 1));

                int retCode = getHeaderValue((char*)buffer_str.c_str(), (int) buffer_str.length(), (char*)"content-length\0", contentLength_str, &contentLength_str_size);

                bool isHeader = false;

                if (retCode == -1)
                {
                    free(contentLength_str);
                    contentLength_str = (char*)calloc(sizeof(char), contentLength_str_size + 1);
                    retCode = getHeaderValue((char*)buffer_str.c_str(), (int)buffer_str.length(), (char*)"content-length\0", contentLength_str, &contentLength_str_size);
                }

                if (retCode > 0)
                {

                    if ((int)strlen(contentLength_str) <= 0)
                        reqStatus = 2;
                    else
                    {
                        for (int i = 0; i < (int)strlen(contentLength_str); i++)
                        {
                            if (contentLength_str[i] < '0' || contentLength_str[i] > '9')
                            {
                                reqStatus = 2;
                                break;
                            }
                        }
                    }

                    if (reqStatus == 2)
                    {
                        free(contentLength_str);
                        break;
                    }

                    isHeader = true;

                    constexpr size_t CONTENT_LENGTH_PREFIX_SIZE = sizeof("content-length:") - 1;

                    char * buff_ex = (char*) buffer_str.c_str();

                    retCode = getHeaderValue(&buff_ex[retCode + contentLength_str_size + CONTENT_LENGTH_PREFIX_SIZE], ((int)buffer_str.length() - (retCode + (int)contentLength_str_size + (int) CONTENT_LENGTH_PREFIX_SIZE)), (char*)"content-length\0", contentLength_str, & contentLength_str_size);
                    
                    if (retCode > 0 || retCode == -1)
                    {
                        free(contentLength_str);
                        reqStatus = 2;
                        break;
                    }
                }

                if (isHeader)
                {
                    char * last;

                    errno = 0;

                    long contentLength = strtol(contentLength_str, &last, 10);

                    if (errno == ERANGE || contentLength > INT_MAX || contentLength < INT_MIN)
                        reqStatus = 3;
                    else if (last == contentLength_str)
                        reqStatus = 2;
                    else if (*last != '\0')
                        reqStatus = 2;

                    free(contentLength_str);

                    if (reqStatus == 2 || reqStatus == 3)
                        break;

                    int bodyLength = rT.sr.recvLen - bodyBufferIndex;

                    if (bodyLength == contentLength)
                    {
                        reqStatus = 0;
                        break;
                    }
                    else if (contentLength < bodyLength)
                    {
                        reqStatus = 2;
                        break;
                    }
                    else if (contentLength > MAX_REQ_BUFFER - bodyBufferIndex - 1)
                    {
                        reqStatus = 3;
                        break;
                    }
                }
                else
                {
                    free(contentLength_str);

                    if (search_pointer + 3 != ((ULONG)rT.sr.buffer) + rT.sr.recvLen - 1)
                    {
                        reqStatus = 2;
                        break;
                    }

                    reqStatus = 0;
                    break;
                }

            }

        }

        //printf("\n\033[35mRequest status = %d\033[0m\n\n", reqStatus);

        //cout.flush();

        if (reqStatus == -1)
            break;

        if (reqStatus == 1)
        {
            send_serverError(s2, 408, (char*)"Request Timeout", 15, NULL, false);
            close(s2);
        }
        else if (reqStatus == 2)
        {
            send_serverError(s2, 400, (char*)"Bad Request", 11, NULL, false);
            close(s2);
        }
        else if (reqStatus == 3)
        {
            send_serverError(s2, 413, (char*)"Content Too Large", 17, NULL, false);
            close(s2);
        }
        else if (reqStatus == 4)
        {
            close(s2);
        }
        else if (reqStatus == 0)
        {
            req = (request*)calloc(1, sizeof(request));

            req->bodyBuffer = NULL;
            req->headers = NULL;
            req->params = NULL;

            //printf("\033[22;033m");
            //printf("\n\n");
            //printf("%s", rT.sr.buffer);
            //printf("\033[22;0m");
            //printf("\n\n");
            //printf("Thread Name : %s", threadD->threadName);
            //printf("\n\n");

            cout.flush();

            req->max_requestHeaders_count = MAX_REQUEST_HEADERS;

            req->max_requestParams_count = MAX_REQUEST_PARAMS;

            ret = requestParse(rT.sr.buffer, rT.sr.recvLen, req);

            if (ret != 0)
            {
                send_serverError(rT.sr.socket, 400, (char*)"Bad Request", 11, NULL, false);

                clearRequestPointers(req);

                free(req);
                req = NULL;

                close(rT.sr.socket);

            }
            else
            {
                host = inet_ntoa(rT.sr.sAddr.sin_addr);
                strcpy(req->host, host);

                httpS->requestRoute(rT.sr.socket, rT.sr.sAddr, req, currentThread);

            }

            
        }

    }

    //printf("\033[22;36m\nExit Thread name : %s\n\033[0m", threadD->threadName);
    //cout.flush();
 
    free(args);
    args = NULL;

    return NULL;
}

int http_server::requestParse(char * buffer, int bufferLen, request * req)
{
    int pos = 0;
    int i,j;
    int is_badMethod = true;
    int is_badProtocol = true;
    int headersCount = req->max_requestHeaders_count;
    int paramsCount = req->max_requestParams_count;


    if (req->max_requestHeaders_count <= 0 || req->max_requestParams_count <= 0)
        return -1;

    if (req->headers != NULL)
        free(req->headers);

    if (req->params != NULL)
        free(req->params);

    memset(req, 0, sizeof(request));

    req->max_requestHeaders_count = headersCount;
    headersCount = 0;

    req->max_requestParams_count = paramsCount;
    paramsCount = 0;
    
    req->headers = (req_resp_header*)malloc(sizeof(req_resp_header) * req->max_requestHeaders_count);

    memset(req->headers, 0, sizeof(req_resp_header) * req->max_requestHeaders_count);

    req->params = (url_params*)malloc(sizeof(url_params) * req->max_requestParams_count);

    memset(req->params, 0, sizeof(url_params) * req->max_requestParams_count);

    //-----------------method  parsing-------------------

    for (i = 0; i < MAX_HEADER_ITEM_SISE - 1; i++)
    {
        if (buffer[i] == ' ')
            break;

        if (buffer[i] > 65 && buffer[i] <= 90)
        {
            req->method[i] = buffer[i];

            pos++;

            if (pos + 1 > bufferLen)
                return 1;
        }
        else
            return 2;
    }

    /*  if (buffer[pos] != ' ')
          return 2;*/

    for (i = 0; i < methodsCount; i++)
    {
        if (strcmp(methods_[i], req->method) == 0)
        {
            is_badMethod = false;
            break;
        }

    }

    if (is_badMethod)
        return 3;

    while (buffer[pos] == ' ')
    {
        pos++;

        if (pos + 1 > bufferLen)
            return 4;
    }

    if (buffer[pos] != '/')
        return 5;


    //-----------------url  parsing-------------------


    req->path[0] = '/';
    i = 1;

    while (buffer[pos] != ' ' && buffer[pos] != '?')
    {
        pos++;

        if (pos + 1 > bufferLen)
            return 6;

        if (buffer[pos] == '\r' || buffer[pos] == '\n')
            return 7;

        if (buffer[pos] != ' ' && buffer[pos] != '?' && i < (int)sizeof(req->path))
        {
            if (i < MAX_HEADER_ITEM_SISE - 1)
            {
                req->path[i] = buffer[pos];
                i++;
            }
        }

    
    }

    //-----------------url params  parsing-------------------

    if (buffer[pos] == '?')
    {
        do
        {
            for (i = 0; i < MAX_PARAM_NAME_SIZE - 1; i++)
            {
                pos++;

                if (pos + 1 > bufferLen)
                    return 8;

                if (buffer[pos] == '=')
                {
                    if (i == 0)
                        return 9;
                    else
                        break;
                }

                if ((buffer[pos] >= 65 && buffer[pos] <= 90) || (buffer[pos] >= 97 && buffer[pos] <= 122) || (buffer[pos] >= 48 && buffer[pos] <= 57))
                    req->params[paramsCount].param_name[i] = buffer[pos];
                else if (buffer[pos] == '-' || buffer[pos] == '_' || buffer[pos] == '%')
                    req->params[paramsCount].param_name[i] = buffer[pos];
                else
                    return 10;
            }

            if (buffer[pos] != '=')
                return 8;

            for (i = 0; i < MAX_PARAM_VALUE_SIZE - 1; i++)
            {
                pos++;

                if (pos + 1 > bufferLen)
                    return 9;

                if (buffer[pos] == 38 || buffer[pos] == 32)
                {
                    if (i == 0)
                        return 10;
                    else
                        break;
                }

                req->params[paramsCount].param_value[i] = buffer[pos];
            }

            paramsCount++;

            if (paramsCount >= req->max_requestParams_count)
            {
                while (buffer[pos] != ' ')
                {
                    pos++;

                    if (pos + 1 > bufferLen)
                        return 11;
                }

                break;
            }

        }while (buffer[pos] != ' ');

        req->requestParams_count = paramsCount;
    }

    while (buffer[pos] == ' ')
    {
        pos++;

        if (pos + 1 > bufferLen)
            return 12;
    }


    //-----------------protocol  parsing-------------------

    if (buffer[pos] != 'H')
        return 13;

    req->protocol[0] = 'H';



    for (i = 1; i < MAX_HEADER_ITEM_SISE - 1; i++)
    {
        pos++;

        if (pos + 1 > bufferLen)
            return 14;

        if (buffer[pos] == ' ')
            return 15;

        if (buffer[pos] == '\n')
        {
            if (pos + 1 > bufferLen)
                return 16;
            if (buffer[pos - 1] != '\r')
                return 17;
            else
                break;
        }
        else if (buffer[pos] != '\r')
            req->protocol[i] = buffer[pos];
    }

    for (i = 0; i < httpProtocolsCount; i++)
    {
        if (strcmp(req->protocol, httpProtocols[i]) == 0)
        {
            is_badProtocol = false;
            break;
        }
    }
    
    if(is_badProtocol)
        return 18;


    //-----------------headers  parsing-------------------

    pos++;

    while (pos + 1 <= bufferLen)
    {

        if (buffer[pos] == '\n')
        {
            
            if (buffer[pos - 1] != '\r')
                return 19;

            if (pos > 3)
            {
                if (buffer[pos - 3] == '\r' && buffer[pos - 2] == '\n')
                    break;
            }
            pos++;
        }
        else if (buffer[pos] == '\r')
            pos++;
        else
        {
            if (req->max_requestHeaders_count < headersCount + 1)
            {
                while (buffer[pos] != '\n')
                {
                    pos++;
                    if (pos + 1 > bufferLen)
                        return 20;
                }
                continue;
            }

            for (i = 0; i < MAX_HEADER_KEY_SIZE - 1; i++)
            {
                if ((buffer[pos] >= 65 && buffer[pos] <= 90) || (buffer[pos] >= 97 && buffer[pos] <= 122))
                    req->headers[headersCount].header_key[i] = buffer[pos];
                else if (buffer[pos] == '-')
                {
                    if (i > 0)
                    {
                        req->headers[headersCount].header_key[i] = '-';
                      
                        while (buffer[pos] == '-')
                            pos++;

                        if ((buffer[pos] >= 65 && buffer[pos] <= 90) || (buffer[pos] >= 97 && buffer[pos] <= 122))
                        {
                            if (i >= MAX_HEADER_KEY_SIZE - 2)
                                return 21;

                            req->headers[headersCount].header_key[i+1] = buffer[pos];
                            pos++;
                            i++;
                            continue;
                        }
                        else
                            return 22;

                    }
                    else i--;
                }
                else if (buffer[pos] == ' ')
                {
                    j = 1;

                    while (buffer[pos + j] == ' ')
                        j++;

                    if (buffer[pos + j] != ':')
                        return 23;

                    pos += j;

                    break;
                }
                else if (buffer[pos] == ':')
                {
                    if (i == 0)
                        return 24;
                    
                    break;
                }

                pos++;

                if (pos + 1 > bufferLen)
                    return 25;
            }

            for (i = 0; i < MAX_HEADER_VALUE_SIZE - 1; i++)
            {
                pos++;

                if (buffer[pos] == ' ' && i == 0)
                {
                    while (buffer[pos] == ' ')
                    {
                        pos++;

                        if (pos + 1 > bufferLen)
                            return 26;
                    }
                }

                if (pos + 1 > bufferLen)
                    return 27;

                if (buffer[pos] == '\n')
                {
                    if (buffer[pos - 1] != '\r')
                        return 28;

                    headersCount++;
                    
                    break;
                }

                if (buffer[pos] != '\r')
                    req->headers[headersCount].header_value[i] = buffer[pos];
            }
        }
    }

    req->requestHeaders_count = headersCount;

    //-----------------body  parsing-------------------

    pos++;

    if (pos  < bufferLen)
    {
        req->bodyBuffer_size = bufferLen - pos;

        req->bodyBuffer = (char*)calloc(1, req->bodyBuffer_size + 2);

        memcpy((void*)req->bodyBuffer, (void*)&buffer[pos], req->bodyBuffer_size);
    }

    return 0;
}

int http_server::req_respParse(char * buffer, int bufferLen, req_resp * resp)
{
    int i = 0, j = 0, pos = 0;
    char statusCode[3];
    req_resp_header rh;

    char _buffer[2000];
    memset(_buffer, 0, 2000);
    memcpy(_buffer, buffer, bufferLen);

    int retVal = 0;

    if (buffer == NULL || resp ==  NULL || bufferLen <= 0)
        return 1;

    memset(statusCode, 0, 3);

    //protocol parse

    for (i = 0; i < 25; i++)
    {
        if (buffer[pos] == ' ')
            break;
        else if (buffer[pos] == '\r' || buffer[pos] == '\n')
            return 2;

        resp->protocol[i] = buffer[pos];

        pos++;
        if (pos + 1 > bufferLen)
            return 3;

    }

    if (buffer[pos] != ' ')
        return 4;

    for (i = 0; i < 4; i++)
    {
        retVal = 5;

        if (strcmp(resp->protocol, httpProtocols[i]) == 0)
        {
            retVal = 0;
            break; 
        }
    }

    if (retVal != 0)
        return retVal;

    while (buffer[pos] == ' ' || buffer[pos] == '\t')
    {
        pos++;

        if (pos + 1 > bufferLen)
            return 6;
    }
   

    //status code parse

    for (i = 0; i < 3; i++)
    {
       
        if (buffer[pos] < 48 || buffer[pos] > 57)
            return 7;

        statusCode[i] = buffer[pos];

        pos++;

        if (pos + 1 > bufferLen)
            return 8;
    }

    if (buffer[pos] != ' ')
        return 9;

    resp->status = atoi(statusCode);

    while (buffer[pos] == ' ' || buffer[pos] == '\t')
    {
        pos++;

        if (pos + 1 > bufferLen)
            return 10;
    }


    if (buffer[pos] == '\r' || buffer[pos] == '\n')
        return 11;

    i = 0;

    while (buffer[pos] != '\r')
    { 
        if (buffer[pos] >= 65 && buffer[pos] <= 90)
            resp->message[i] = buffer[pos];
        else if (buffer[pos] >= 97 && buffer[pos] <= 122)
            resp->message[i] = buffer[pos];
        else if (buffer[pos] == '_' || buffer[pos] == '-' || buffer[pos] == ' ')
            resp->message[i] = buffer[pos];
        else
            return 12;

        pos++;
        i++;

        if (pos + 1 > bufferLen)
            return 13;
    }

    if (pos + 2 > bufferLen)
        return 14;
    
    if (buffer[pos + 1] != '\n')
        return 15;

    pos += 2;

    if (pos > bufferLen)
        return 16;

    // headers parse

    while (pos + 1 <= bufferLen)
    {

        if (buffer[pos] == '\n')
        {

            if (buffer[pos - 1] != '\r')
                return 17;

            if (pos > 3)
            {
                if (buffer[pos - 3] == '\r' && buffer[pos - 2] == '\n')
                    break;
            }
            pos++;
        }
        else if (buffer[pos] == '\r')
            pos++;
        else
        {
            memset(&rh, 0, sizeof(req_resp_header));

            for (i = 0; i < MAX_HEADER_KEY_SIZE; i++)
            {
                if ((buffer[pos] >= 65 && buffer[pos] <= 90) || (buffer[pos] >= 97 && buffer[pos] <= 122))
                    rh.header_key[i] = buffer[pos];
                else if (buffer[pos] == '-')
                {
                    if (i > 0)
                    {
                        rh.header_key[i] = '-';

                        while (buffer[pos] == '-')
                            pos++;

                        if ((buffer[pos] >= 65 && buffer[pos] <= 90) || (buffer[pos] >= 97 && buffer[pos] <= 122))
                        {
                            if (i >= MAX_HEADER_KEY_SIZE)
                                return 18;

                            rh.header_key[i + 1] = buffer[pos];
                            pos++;
                            i++;
                            continue;
                        }
                        else
                            return 19;

                    }
                    else i--;
                }
                else if (buffer[pos] == ' ')
                {
                    j = 1;

                    while (buffer[pos + j] == ' ')
                        j++;

                    if (buffer[pos + j] != ':')
                        return 20;

                    pos += j;

                    break;
                }
                else if (buffer[pos] == ':')
                {
                    if (i == 0)
                        return 21;

                    break;
                }

                pos++;

                if (pos + 1 > bufferLen)
                    return 22;
            }

            for (i = 0; i < MAX_HEADER_VALUE_SIZE; i++)
            {
                pos++;

                if (buffer[pos] == ' ' && i == 0)
                {
                    while (buffer[pos] == ' ')
                    {
                        pos++;

                        if (pos + 1 > bufferLen)
                            return 23;
                    }
                }

                if (pos + 1 > bufferLen)
                    return 24;

                if (buffer[pos] == '\n')
                {
                    if (buffer[pos - 1] != '\r')
                        return 25;

                    break;
                }

                if (buffer[pos] != '\r')
                    rh.header_value[i] = buffer[pos];
            }

            if (strcmp(rh.header_key, "Content-Type") == 0)
            {
                for (i = 0; i < mimeTypesCount; i++)
                {
                    if (strncmp(rh.header_value, mimeTypes[i], strlen(mimeTypes[i])) == 0)
                    {
                        resp->contentType = i;
                        break;
                    }
                }
            }
            resp->req_respHeaders.push_back(rh);
        }
    }

    //-----------------body  parsing-------------------

    pos++;

    if (pos < bufferLen)
    {
        resp->bodyBuffer_size = bufferLen - pos;

        resp->bodyBuffer = (char*)calloc(1, resp->bodyBuffer_size + 2);

        memcpy((void*)resp->bodyBuffer, (void*)&buffer[pos], resp->bodyBuffer_size);
    }
    
    return 0;
}

int http_server::clearRequestPointers(request * req)
{
    if (req != NULL)
    {
        if (req->bodyBuffer != NULL)
        {
            free(req->bodyBuffer);
            req->bodyBuffer = NULL;
        }

        if (req->params != NULL)
        {
            free(req->params);
            req->params = NULL;
        }

        if (req->headers != NULL)
        {
            free(req->headers);
            req->headers = NULL;
        }
    }
    else
        return 1;

    return 0;
}

int http_server::clearreq_respPointers(req_resp * resp)
{
    if (resp != NULL)
    {
        while (!resp->jsonBody.empty())
            resp->jsonBody.pop();

        if (!resp->req_respHeaders.empty())
            resp->req_respHeaders.clear();

        if(resp->bodyBuffer != NULL)
        {
            free((void *)resp->bodyBuffer);
            resp->bodyBuffer_size = 0;
            resp->bodyBuffer = NULL;
        }
    }

    return 0;
}

bool http_server::getRequestHeader(req_resp_header* in_requestHeaders, int in_headersSize, req_resp_header* out_requestHeader, char* keyName, int keyName_size) {

    if (in_requestHeaders == NULL || out_requestHeader == NULL || keyName == NULL || keyName_size <= 0 || in_headersSize <= 0)
        return false;

    for (int i = 0; i < in_headersSize; i++)
    {
        if (strncmp(in_requestHeaders[i].header_key, keyName, keyName_size) == 0)
        {
            memset(out_requestHeader,0,  sizeof(req_resp_header));
            strncpy(out_requestHeader->header_key, keyName, keyName_size);
            strncpy(out_requestHeader->header_value, in_requestHeaders[i].header_value, strlen(in_requestHeaders[i].header_value));

            return true;
        }
    }

    return false;
}

bool http_server::getreq_respHeader(vector<req_resp_header>* in_req_respHeaders, req_resp_header * out_requestHeader, char* keyName, int keyName_size)
{
    if (in_req_respHeaders == NULL || out_requestHeader == NULL || keyName == NULL || keyName_size <= 0)
        return false;

    for (int i = 0; i < (int)in_req_respHeaders->size(); i++)
    {
        if (strncmp(in_req_respHeaders->at(i).header_key, keyName, keyName_size) == 0)
        {
            memset(out_requestHeader, 0, sizeof(req_resp_header));
            strncpy(out_requestHeader->header_key, keyName, keyName_size);
            strncpy(out_requestHeader->header_value, in_req_respHeaders->at(i).header_value, strlen(in_req_respHeaders->at(i).header_value));

            return true;
        }
    }

    return false;
}

int http_server::clearCookies(vector<request_cookie> * cookies)
{
    if (cookies == NULL)
        return 1;

    if(!cookies->empty())
        cookies->clear();

    return 0;
}

int http_server::parseCookie(char * buffer, int bufferLen, vector<request_cookie> * req_cookies)
{
    int retVal = 0;
    int pos = 0;
    int i = 0;
    request_cookie req_c;
    bool is_next_cookie = false;

    if (buffer == NULL || req_cookies == NULL)
        return 1;
    if (bufferLen <= 3)
        return 2;

    while(1)
    { 
        is_next_cookie = false;

        memset(&req_c, 0, sizeof(request_cookie));

        for (i = 0; i < MAX_COOKIE_NAME_SIZE; i++)
        {
            if (buffer[pos] >= 65 && buffer[pos] <= 90)
                req_c.cookie_name[i] = buffer[pos];
            else if (buffer[pos] >= 97 && buffer[pos] <= 122)
                req_c.cookie_name[i] = buffer[pos];
            else if (buffer[pos] >= 48 && buffer[pos] <= 57)
                req_c.cookie_name[i] = buffer[pos];
            else if (buffer[pos] == '-' || buffer[pos] == '_')
                req_c.cookie_name[i] = buffer[pos];
            else if (buffer[pos] == '=')
            {
                pos++;

                if (pos + 1 > bufferLen)            
                    retVal = 3;    

                break;
            }
            else
            {
                retVal = 4;
                break;
            }

            pos++;
            if (pos + 1 > bufferLen)
            {
                retVal = 5;
                break;
            }
        }

        if (retVal != 0)
            break;

        for (i = 0; i < MAX_COOKIE_VALUE_SIZE; i++)
        {
            if (buffer[pos] == ';')
            {
                if (i <= 1)
                {
                    retVal = 6;
                    break;
                }

                is_next_cookie = true;

                pos++;

                if (pos + 1 > bufferLen)
                    retVal = 7;

                break;
            }
            else
                req_c.cookie_value[i] = buffer[pos];

            pos++;

            if (pos >= bufferLen)
                break;
        }

        if (retVal == 0)
            req_cookies->push_back(req_c);

        if (is_next_cookie)
        {
            while (buffer[pos] == ' ' || buffer[pos] == '\t')
            {
                pos++;
                if (pos + 1 > bufferLen)
                {
                    retVal = 9;
                    break;
                }
            }

        }
        else
            break;
    }

    if (retVal != 0)
        clearCookies(req_cookies);

    return retVal;
}


bool http_server::getCookie(vector<request_cookie>* req_cookies, char * cookieName, char * returnValue, int returnValue_size)
{
    if (req_cookies == NULL || cookieName == NULL || returnValue == NULL || returnValue_size <= 0)
        return false;

    memset(returnValue, 0, returnValue_size);

    for (int i = 0; i < (int)req_cookies->size(); i++)
    {
        if (strcmp(req_cookies->at(i).cookie_name, cookieName) == 0)
        {
            if ((int)strlen(req_cookies->at(i).cookie_value) > returnValue_size)
                return false;
            strncpy(returnValue, req_cookies->at(i).cookie_value, strlen(req_cookies->at(i).cookie_value));

            return true;
        }
    }

    return false;
}

void http_server::clearThreads(bool is_error)
{

    if (!is_error)
    {
        printf("\033[22;36m");

        printf("\n\nCzekam na zakończenie obsługę żądań...\n\n");

        printf("\033[22;0m");

        cout.flush();
    }

    {
        lock_guard<mutex> lock(requestThread_queueMutex);

        while (!rT_queue.empty())
        {

            close(rT_queue.front().sr.socket);

            rT_queue.pop();
        }

        is_init.store(false, std::memory_order_relaxed);
    }

    cv_threads.notify_all();
    cv_requestBuffer.notify_one();


    if (listen_thread != NULL)
    {
        listen_thread->join();
        delete (listen_thread);
        listen_thread = NULL;
    }


    while (processRequest_thread.size() > 0)
    {
       int ret_ =  pthread_join(processRequest_thread.front(), nullptr);

       if (ret_ != 0)
       {
           fprintf(stderr,
               "Blad pthread_join(): %s (kod %d)\n",
               strerror(ret_), ret_);

           std::terminate();
       }

        processRequest_thread.erase(processRequest_thread.begin());

    }


    close(signalFd);
 
    printf("\033[22;36m");

    printf("Zakończono obługę rządań. Dezaktywacja programu...\n\n");

    cout.flush();
}

int http_server::setreq_respStatus(req_resp * resp, int statusCode)
{
    if (resp != NULL)
    {
        resp->status = statusCode;
    }
    else
        return -1;
    return 0;
}
int http_server::setreq_respMessage(req_resp * resp, char * message, int messageSize)
{
    if (resp != NULL)
    {
        if (message == NULL)
            return -2;
        if (messageSize > MAX_REQ_RESP_MESSAGE_SIZE)
            return -3;

        memcpy((void*)resp->message, (void*)message, messageSize);
    }
    else return -1;
    return 0;
}
int http_server::setreq_respContentType(req_resp * resp, int contentType)
{
    if (resp != NULL)
    {
        if (contentType < 0 || contentType > 3)
            return -2;

        resp->contentType = contentType;
    }
    else return -1;

    return 0;
}
int http_server::addreq_respBuffer(req_resp * resp, char * buffer, int bufferSize)
{
    if (resp != NULL)
    {
        if (buffer == NULL || bufferSize <= 0)
            return -2;

        resp->bodyBuffer = buffer;
        resp->bodyBuffer_size = bufferSize;
    }
    else return -1;

    return 0;
}
int http_server::addreq_respHeader_item(req_resp * resp, char* name, int nameSize, char* value, int valueSize)
{
    req_resp_header rs;

    if (resp != NULL && name != NULL && value != NULL && nameSize > 0 && valueSize > 0)
    {
        if (nameSize > MAX_HEADER_KEY_SIZE || valueSize > MAX_HEADER_VALUE_SIZE)
            return -2;

        memset(&rs, 0, sizeof(rs));

        memcpy(rs.header_key, name, nameSize);
        memcpy(rs.header_value, value, valueSize);

        resp->req_respHeaders.push_back(rs);
    }
    else return -1;

    return 0;
}


int http_server::send_req_resp(int s2, req_resp * reqResp)
{
    char buffer[MAX_RESP_BUFFER];
    req_resp_header  rs;
    int bufferSize = 0;
    int len = 0;
    int pos = 0;
    int contentType_str_len = 0;
    char contentLength_str[10] = "";
    int methodLen = 0;
    int pathLen = 0;
    struct pollfd fds[1];

    memset(fds, 0, sizeof(fds));
        
    memset(buffer, 0, MAX_RESP_BUFFER);

    char status_str[4]="";

    methodLen = (int)strlen(reqResp->method);
    pathLen = (int)strlen(reqResp->path);

    if (methodLen > 0 && pathLen > 0)
    {
       
        bufferSize = methodLen + pathLen + (int)strlen(reqResp->protocol) + 4;

        if (bufferSize >= MAX_RESP_BUFFER)
            return -2;

        if (reqResp->params != NULL && reqResp->requestParams_count > 0)
        {
            pos = sprintf(buffer, "%s %s", reqResp->method, reqResp->path);

            for (int i = 0; i < reqResp->requestParams_count; i++)
            {
                bufferSize += (int)strlen(reqResp->params[i].param_name) + (int)strlen(reqResp->params[i].param_value)+2;

                if (bufferSize >= MAX_RESP_BUFFER)
                    return -2;

                pos += sprintf(&buffer[pos], "%c%s=%s",i == 0 ? '?' : '&', reqResp->params[i].param_name, reqResp->params[i].param_value);
               
             }

            pos += sprintf(&buffer[pos], " %s\r\n",
                reqResp->protocol);
        }
        else
        {
            sprintf(buffer, "%s %s %s\r\n", reqResp->method, reqResp->path, reqResp->protocol);
            pos = bufferSize;
        }
    }
    else
    {
        bufferSize = ito_a(reqResp->status, status_str, sizeof(status_str));

        if (bufferSize < 0)
            return -1;

        bufferSize += (int)strlen(reqResp->protocol) + (int)strlen(reqResp->message) + 4;

        if (bufferSize >= MAX_RESP_BUFFER)
            return -2;

        sprintf(buffer, "%s %d %s\r\n", reqResp->protocol, reqResp->status, reqResp->message);

        pos = bufferSize;
    }



    while (!reqResp->req_respHeaders.empty())
    {
       rs = reqResp->req_respHeaders.front();
       reqResp->req_respHeaders.erase(reqResp->req_respHeaders.begin());

       bufferSize += (int)strlen(rs.header_key) + (int)strlen(rs.header_value) + 4;

       if (bufferSize >= MAX_RESP_BUFFER)
           return -2;

        sprintf((char*)&buffer[pos], "%s: %s\r\n", rs.header_key, rs.header_value);

        pos = bufferSize;
    }

    if (reqResp->contentType > 0 && reqResp->bodyBuffer != NULL && reqResp->bodyBuffer_size > 0)
    {
        bufferSize += 36;

        contentType_str_len = (int)strlen(mimeTypes[reqResp->contentType]);
     
        bufferSize += contentType_str_len;

        len = reqResp->bodyBuffer_size > 0 ? ito_a(reqResp->bodyBuffer_size, contentLength_str, 10) : 0;

        if (len < 0)
            return -3;

        bufferSize += len;

        bufferSize += reqResp->bodyBuffer_size;

        if (bufferSize >= MAX_RESP_BUFFER)
            return -2;

        sprintf((char*)&buffer[pos], "%s: %s\r\n", "Content-Type", mimeTypes[reqResp->contentType]);
        pos += contentType_str_len + 16;

        sprintf((char*)&buffer[pos], "%s: %d\r\n\r\n", "Content-Length", reqResp->bodyBuffer_size);
        pos += len + 20;

        memcpy((void*)&buffer[pos], reqResp->bodyBuffer, reqResp->bodyBuffer_size);
        pos += reqResp->bodyBuffer_size;
    }
    else
    {
        if (pos > MAX_RESP_BUFFER - 2)
            return -2;

        memcpy(&buffer[pos], "\r\n", 2);
        pos += 2;
    }
    

    int ret = -1;

    size_t resp_total_size = (size_t)pos;
    size_t send_size = (size_t)0;

    unsigned long curr_timestamp = timestamp_miliseconds;
    unsigned long send_timestamp = curr_timestamp + MAX_SEND_SOCKET_TIMEOUT;

    fds[0].events = POLLOUT;
    fds[0].fd = s2;

    while (send_size < resp_total_size)
    {
        curr_timestamp = timestamp_miliseconds;

        if (curr_timestamp >= send_timestamp)
            return -5;

        ret = poll(fds, 1,
            (int)(send_timestamp - curr_timestamp));

        if (ret == 0)
            return -5;

        if (ret < 0)
        {
            if (errno == EINTR)
                continue;

            return -4;
        }

        if (fds[0].revents & (POLLERR | POLLHUP | POLLNVAL))
            return -4;

        if (!(fds[0].revents & POLLOUT))
            continue;

        curr_timestamp = timestamp_miliseconds;

        if (curr_timestamp >= send_timestamp)
            return -5;

        ret = (int)send(s2, &buffer[send_size], resp_total_size - send_size, MSG_NOSIGNAL | MSG_DONTWAIT);

        if (ret > 0)
        {
            send_size += ret;
            continue;
        }

        if (ret < 0 &&
            (errno == EINTR ||
                errno == EAGAIN ||
                errno == EWOULDBLOCK))
        {
            continue;
        }

        return -4;
    }
    
    return (int)send_size;
}


int http_server::requestRoute(int s2, sockaddr_in sa2, request * req, pthread_t currentThread)
{
    bool is_root = false;

    rooting_callback_status rcs;

    memset((void*) & rcs, 0, (size_t)sizeof(rooting_callback_status));

    rcs.status = REQUEST_STATUS_FAILED;
    rcs.returnValue = 0;

    for (int i = 0; i < rootingCallbackFunctions_size; i++)
    {
        if ((strcmp(rootingCallbackFunctions[i].method, req->method) == 0 && strcmp(rootingCallbackFunctions[i].path, req->path) == 0) || (strcmp(rootingCallbackFunctions[i].path ,(char*)"*") ==0 ))
        {
            rcs = (*rootingCallbackFunctions[i].rfp)(s2, sa2, req, currentThread);
            is_root = true; 
            break;
        }
    }

    if (!is_root)
        send_serverError(s2, 404, (char*)"Not Found", 9, rcs.allow_origin, rcs.allow_credentials);
    else if (rcs.status == REQUEST_STATUS_FAILED)
        send_serverError(s2, 500, (char*)"Internal Server Error", 21, rcs.allow_origin, rcs.allow_credentials);
    else if(rcs.status == REQUEST_STATUS_FORBIDDEN)
        send_serverError(s2, 403, (char *)"Forbidden", 9, rcs.allow_origin, rcs.allow_credentials);
    
    if (rcs.status != REQUEST_STATUS_PENDING)
    {

       close(s2);

       clearRequestPointers(req);

       free((void*)req);
       req = NULL;
       /* delete req;*/
    }

    return 0;
}