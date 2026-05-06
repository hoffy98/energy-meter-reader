/**
 * @file Utils.h
 * @author hoffy98
 * @brief 
 * @date 2026-05-06
 */
#pragma once

/**
 * @brief Checks the return code of a function and logs an error if it is non-zero.
 * 
 * @param rc The return code to check.
 * @param msg The message to log if the return code is non-zero.
 */
#define CHECK_RETURN(rc, msg)               \
    do                                      \
    {                                       \
        if ((rc) != 0)                      \
        {                                   \
            LOG_ERR("%s: %d", (msg), (rc)); \
            return (rc);                    \
        }                                   \
    } while (0)