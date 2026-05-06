/**
 * @file EchoHandlers.h
 * @author hoffy98
 * @brief 
 * @date 2026-05-01
 */
#pragma once
#include <Kite/HTTP/Server/Endpoint.h>

void echo_handler(const Kite::HTTP::Request& request, Kite::HTTP::Response& response);