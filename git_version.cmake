###
# File: nrf/git_version.cmake
# @copyright (c) 2026, natersoz. Distributed under the Apache 2.0 license.
#
# Embed git version information into a firmware target.
#
# add_git_version(<target>) generates git_version.h at *build* time, so the
# hash is current after every commit without re-running cmake. The header is
# only rewritten when its contents change, so an unchanged tree does not
# trigger recompiles.
#
# git_version.h defines:
#   GIT_TAG         String: most recent tag (git describe --tags), or "0.0.0"
#                   when there are no tags. "-dirty" is appended when the
#                   working tree has uncommitted changes.
#   GIT_HASH_BYTES  The first 8 bytes of the commit hash as a byte list,
#                   e.g. 0x39, 0x8e, 0x75, 0x73, 0x0a, 0x1b, 0x2c, 0x3d
#
# Consumed by utility/version_info.c.
###

set(GIT_VERSION_GEN_SCRIPT ${CMAKE_CURRENT_LIST_DIR}/git_version_gen.cmake)

function(add_git_version target)
    set(gen_dir    ${CMAKE_CURRENT_BINARY_DIR}/${target}_generated)
    set(gen_header ${gen_dir}/git_version.h)

    # A custom target with no OUTPUT always runs; the script itself decides
    # whether the header needs to change.
    add_custom_target(${target}_git_version
        COMMAND ${CMAKE_COMMAND}
            -D SOURCE_DIR=${CMAKE_CURRENT_SOURCE_DIR}
            -D OUTPUT_FILE=${gen_header}
            -P ${GIT_VERSION_GEN_SCRIPT}
        BYPRODUCTS ${gen_header}
        COMMENT "Updating git version info for ${target}"
        VERBATIM
    )

    add_dependencies(${target} ${target}_git_version)
    target_include_directories(${target} PRIVATE ${gen_dir})
endfunction()
