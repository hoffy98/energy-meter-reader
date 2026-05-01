/**
 * @file EchoHandlers.cpp
 * @author hoffy98
 * @brief 
 * @date 2026-05-01
 */
#include "EchoHandlers.h"

void echo_handler(const HTTP::Request& request, HTTP::Response& response)
{
    response.body = request.body;
    response.status = HTTP_200_OK;
}