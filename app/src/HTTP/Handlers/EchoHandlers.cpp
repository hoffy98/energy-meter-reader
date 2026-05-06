/**
 * @file EchoHandlers.cpp
 * @author hoffy98
 * @brief 
 * @date 2026-05-01
 */
#include "EchoHandlers.h"

void echo_handler(const Kite::HTTP::Request& request, Kite::HTTP::Response& response)
{
    response.body = request.body;
    response.status = HTTP_200_OK;
}