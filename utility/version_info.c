/**
 * @file version_info.h
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#include "version_info.h"
#include "section_macros.h"

// Generated at build time by git_version.cmake: GIT_TAG, GIT_HASH_BYTES.
#include "git_version.h"

struct version_info const version_info IN_SECTION(".version_info") =
{
    .version  = GIT_TAG,
    .git_hash = {GIT_HASH_BYTES},
};
