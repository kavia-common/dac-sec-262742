# If not stated otherwise in this file or this component's LICENSE file the
# following copyright and licenses apply:
#
# Copyright 2021 Liberty Global Service B.V.
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
# http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.
#
# Author: Lindsay Rea <lrea.contractor@libertyglobal.com>
#         Damian Wrobel <dwrobel@ertelnet.rybnik.pl>
#

cmake_minimum_required(VERSION 3.16)

project(libmntfsimg VERSION 1.0.0 LANGUAGES CXX)

option(RDK_LOGGER_ENABLED "Use RDK loggers for logging" ON)
option(AMI_ENABLED "Enable AMI functionality" ON)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(THREADS_PREFER_PTHREAD_FLAG ON)

find_package(PkgConfig)
find_package(Threads REQUIRED)
include(GNUInstallDirs)

set (REQUIRES_PUBLIC gudev-1.0)
set (REQUIRES_PRIVATE devmapper glib-2.0)
set (REQUIRES ${REQUIRES_PUBLIC} ${REQUIRES_PRIVATE})
pkg_check_modules(PKG_MODULES REQUIRED ${REQUIRES})

if (${RDK_LOGGER_ENABLED})
    set(RDK_LOGGER_LIBRARIES "rdkloggers" CACHE STRING "")
    set(RDK_LOGGER_CFLAGS_OTHER "-DUSE_RDK_LOGGER")
    find_path(RDK_LOGGER_INCLUDE_DIRS "rdk_debug.h" PATH_SUFFIXES "include")
    message(STATUS "Using RDK logger for logging (header: ${RDK_LOGGER_INCLUDE_DIRS})")
    # rdklogger does not have .pc config file
    set(PKGCONF_LIBS_PRIVATE "-l${RDK_LOGGER_LIBRARIES}")
endif()

if (${AMI_ENABLED})
    set(AMI_CFLAGS_OTHER "-DAMI_ENABLED")
endif()

# libmntfsimg {
set(SONAME "mntfsimg")

add_library(${SONAME} SHARED
    src/mntfsimg.cpp
    src/mntfsimg_monitor.cpp)

set(${SONAME}_PUBLIC_HEADERS
    src/mntfsimg.hpp
    src/mntfsimg_monitor.hpp
)

set_target_properties(
    ${SONAME}     PROPERTIES
    VERSION       ${PROJECT_VERSION}
    SOVERSION     ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    PUBLIC_HEADER "${${SONAME}_PUBLIC_HEADERS}"
)

target_compile_options(${SONAME} PRIVATE -Wall -Wextra -Werror -Wno-unused-parameter
    ${PKG_MODULES_CFLAGS_OTHER} ${RDK_LOGGER_CFLAGS_OTHER} ${AMI_CFLAGS_OTHER}
)

target_include_directories(${SONAME} PRIVATE
    ${PKG_MODULES_INCLUDE_DIRS} ${RDK_LOGGER_INCLUDE_DIRS}
)

link_directories(${SONAME}
    ${PKG_MODULES_LIBRARY_DIRS} ${RDK_LOGGER_LIBRARY_DIRS}
)

target_link_libraries(${SONAME} PRIVATE
    Threads::Threads ${PKG_MODULES_LIBRARIES} ${RDK_LOGGER_LIBRARIES} ${EXTRA_LD_FLAGS}
)

list(JOIN  REQUIRES_PUBLIC " " PKGCONF_REQUIRES_PUBLIC)
list(JOIN  REQUIRES_PRIVATE " " PKGCONF_REQUIRES_PRIVATE)

foreach(LIB ${CMAKE_CXX_IMPLICIT_LINK_LIBRARIES})
    set(PKGCONF_LIBS_PRIVATE "${PKGCONF_LIBS_PRIVATE} -l${LIB}")
endforeach()

configure_file(${SONAME}.pc.in ${SONAME}.pc @ONLY)

install (
    TARGETS                   ${SONAME}
    LIBRARY       DESTINATION ${CMAKE_INSTALL_LIBDIR}
    PUBLIC_HEADER DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

install(
    FILES       ${CMAKE_BINARY_DIR}/${SONAME}.pc
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/pkgconfig
)
# } libmntfsimg

# mntfsimg_test {
set(TEST_EXE "mntfsimg_test")

add_executable(${TEST_EXE} test/mntfsimg_test.cpp)

target_compile_options(${TEST_EXE} PRIVATE -Wall -Wextra -Werror -Wno-unused-parameter
    ${PKG_MODULES_CFLAGS_OTHER}
)

target_include_directories(${TEST_EXE} PRIVATE
    src ${PKG_MODULES_INCLUDE_DIRS}
)

link_directories(${TEST_EXE} ${PKG_MODULES_LIBRARY_DIRS})

target_link_libraries(${TEST_EXE}
    mntfsimg ${PKG_MODULES_LIBRARIES} ${RDK_LOGGER_LIBRARIES} ${EXTRA_LD_FLAGS}
)

install (TARGETS ${TEST_EXE} RUNTIME DESTINATION bin)
# } mntfsimg_test
