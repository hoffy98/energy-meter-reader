/**
 * @file HeaderCapture.cpp
 * @author hoffy98
 * @brief Register HTTP request headers for capture by the Zephyr HTTP server.
 *        Uncomment the headers you want to be available in the request context.
 * @date 2026-05-01
 */
#include <zephyr/net/http/server.h>

// --- Authentication ---
// HTTP_SERVER_REGISTER_HEADER_CAPTURE(Authorization,  "Authorization");
// HTTP_SERVER_REGISTER_HEADER_CAPTURE(Cookie,          "Cookie");

// --- Content ---
// HTTP_SERVER_REGISTER_HEADER_CAPTURE(ContentType,     "Content-Type");
// HTTP_SERVER_REGISTER_HEADER_CAPTURE(ContentLength,   "Content-Length");
// HTTP_SERVER_REGISTER_HEADER_CAPTURE(ContentEncoding, "Content-Encoding");

// --- Negotiation ---
// HTTP_SERVER_REGISTER_HEADER_CAPTURE(Accept,          "Accept");
// HTTP_SERVER_REGISTER_HEADER_CAPTURE(AcceptLanguage,  "Accept-Language");
// HTTP_SERVER_REGISTER_HEADER_CAPTURE(AcceptEncoding,  "Accept-Encoding");

// --- Caching ---
// HTTP_SERVER_REGISTER_HEADER_CAPTURE(CacheControl,    "Cache-Control");
// HTTP_SERVER_REGISTER_HEADER_CAPTURE(IfNoneMatch,     "If-None-Match");
// HTTP_SERVER_REGISTER_HEADER_CAPTURE(IfModifiedSince, "If-Modified-Since");

// --- Request Context ---
// HTTP_SERVER_REGISTER_HEADER_CAPTURE(Host,            "Host");
// HTTP_SERVER_REGISTER_HEADER_CAPTURE(Origin,          "Origin");
// HTTP_SERVER_REGISTER_HEADER_CAPTURE(Referer,         "Referer");
// HTTP_SERVER_REGISTER_HEADER_CAPTURE(UserAgent,       "User-Agent");

// --- CORS ---
// HTTP_SERVER_REGISTER_HEADER_CAPTURE(AccessControlRequestMethod,  "Access-Control-Request-Method");
// HTTP_SERVER_REGISTER_HEADER_CAPTURE(AccessControlRequestHeaders, "Access-Control-Request-Headers");

// --- Custom / Tracing ---
// HTTP_SERVER_REGISTER_HEADER_CAPTURE(XRequestId,      "X-Request-ID");
// HTTP_SERVER_REGISTER_HEADER_CAPTURE(XForwardedFor,   "X-Forwarded-For");