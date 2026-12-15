/**
 * @file version_info.h
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @enum index
 * Provide meaning for indexing into the version[] array.
 */
enum version_index
{
    version_index_major = 0u,
    version_index_minor = 1u,
    version_index_patch = 2u,
    version_index_rfu   = 3u
};

struct version_info
{
    char const  version[32u];
    uint8_t     git_hash[8u];
};

extern struct version_info const version_info;

#ifdef __cplusplus
}
#endif
