/**
 * @file EchoResources.cpp
 * @author hoffy98
 * @brief
 * @date 2026-05-01
 */
#include <Kite/HTTP/Server/Resource.h>
#include "HTTP/Handlers/EchoHandlers.h"

KITE_HTTP_RESOURCE_DEFINE(echo, POST, "/echo", "text/plain", echo_handler);