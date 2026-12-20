# -----------------------------------------------------------------------------
# This file is part of corelib - The emulator core framework
#
# Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
# This FILE is dual-licensed. You are free to choose between:
#
#     - The GNU General Public License v3 (or any later version)
#     - The Mozilla Public License v2
#
# SPDX-License-Identifier: GPL-3.0-or-later OR MPL-2.0
# -----------------------------------------------------------------------------

# The framework is compiled into each emulator core, inside the core's own
# namespace (see CORE_NAMESPACE in the core's CoreConfig.h). Usage:
#
#   include(<path to corelib>/corelib.cmake)
#   add_corelib(<core target>)

function(add_corelib target)

  set(dir ${CMAKE_CURRENT_FUNCTION_LIST_DIR})

  target_include_directories(${target} PUBLIC ${dir})

  target_sources(${target} PRIVATE
    ${dir}/CmdQueue.cpp
    ${dir}/Configurable.cpp
    ${dir}/CoreComponent.cpp
    ${dir}/CoreObject.cpp
    ${dir}/Defaults.cpp
    ${dir}/MsgQueue.cpp
    ${dir}/Thread.cpp
  )

endfunction()
