/**
 * @file Response.h
 * @author hoffy98
 * @brief
 * @date 2026-05-01
 */
#pragma once
#include <kite/ByteStream.h>
#include <string>
#include <unordered_map>
#include "Http/Server.h"

namespace HTTP
{

struct Response
{
    http_status status;
    std::unordered_map<std::string, std::string> headers;
    Kite::ByteStream body;
};

} // namespace HTTP