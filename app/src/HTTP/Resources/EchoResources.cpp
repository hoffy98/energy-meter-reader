/**
 * @file EchoResources.cpp
 * @author hoffy98
 * @brief
 * @date 2026-05-01
 */
#include "Resource.h"
#include "HTTP/Endpoints/Handlers/EchoHandlers.h"

ADD_HTTP_RESOURCE(echo, POST, "/echo", "text/plain", echo_handler);