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

project(libdacjwt VERSION 1.0.0 LANGUAGES CXX)

option(RDK_LOGGER_ENABLED "Use RDK loggers for logging" ON)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(PkgConfig)
include(GNUInstallDirs)

set (REQUIRES_PUBLIC kwk)
set (REQUIRES_PRIVATE cjose libcrypto jansson)
set (REQUIRES ${REQUIRES_PUBLIC} ${REQUIRES_PRIVATE})
pkg_check_modules(PKG_MODULES REQUIRED ${REQUIRES})

if (${RDK_LOGGER_ENABLED})
    set(RDK_LOGGER_LIBRARIES "rdkloggers" CACHE STRING "")
    set(RDK_LOGGER_CFLAGS_OTHER "-DUSE_RDK_LOGGER")
    find_path(RDK_LOGGER_INCLUDE_DIRS "rdk_debug.h" PATH_SUFFIXES "include")
    message(STATUS "Using RDK logger for logging (header: ${RDK_LOGGER_INCLUDE_DIRS})")
    # rdklogger does not have .pc config file
    set(PKGCONF_LIBS_PRIVATEATE "-l${RDK_LOGGER_LIBRARIES}")
endif()

include_directories(./src/)

# dacjwt {
set (SONAME "dacjwt")

add_library(${SONAME} SHARED
    src/dac_jwt_jwe.cpp
    src/dac_jwt_jwk.cpp
    src/dac_jwt_jws.cpp
)
set(${SONAME}_PUBLIC_HEADERS
    src/dac_jwt_jwe.hpp
    src/dac_jwt_jwk.hpp
    src/dac_jwt_jws.hpp
)

set_target_properties(
    ${SONAME}     PROPERTIES
    VERSION       ${PROJECT_VERSION}
    SOVERSION     ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    PUBLIC_HEADER "${${SONAME}_PUBLIC_HEADERS}"
)

target_compile_options(${SONAME} PRIVATE -Wall -Wextra -Werror -Wno-unused-parameter
    ${PKG_MODULES_CFLAGS_OTHER} ${RDK_LOGGER_CFLAGS_OTHER}
)

target_include_directories(${SONAME} PRIVATE
    ${PKG_MODULES_INCLUDE_DIRS} ${RDK_LOGGER_INCLUDE_DIRS}
)

link_directories(${SONAME}
    ${PKG_MODULES_LIBRARY_DIRS} ${RDK_LOGGER_LIBRARY_DIRS}
)

target_link_libraries(${SONAME} PRIVATE
    ${PKG_MODULES_LIBRARIES} ${RDK_LOGGER_LIBRARIES} ${EXTRA_LD_FLAGS}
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
# } dacjwt

# dac-jws-test {
set(JWS_TEST_EXE dac-jws-test)

add_executable(${JWS_TEST_EXE}
    test/dac_jws_test.cpp
    src/dac_jwt_jws.cpp
    src/dac_jwt_jwk.cpp
)

target_compile_options(${JWS_TEST_EXE} PRIVATE -Wall -Wextra -Werror -Wno-unused-parameter
    ${PKG_MODULES_CFLAGS_OTHER} ${RDK_LOGGER_CFLAGS_OTHER}
)

target_include_directories(${JWS_TEST_EXE} PRIVATE
    ${PKG_MODULES_INCLUDE_DIRS} ${RDK_LOGGER_INCLUDE_DIRS}
)

link_directories(${JWS_TEST_EXE}
    ${PKG_MODULES_LIBRARY_DIRS} ${RDK_LOGGER_LIBRARY_DIRS}
)

target_link_libraries(${JWS_TEST_EXE} PRIVATE
    ${PKG_MODULES_LIBRARIES} ${RDK_LOGGER_LIBRARIES} ${EXTRA_LD_FLAGS}
)

install(TARGETS ${JWS_TEST_EXE} RUNTIME DESTINATION bin)
# } dac-jws-test

# dac-jwe-test {
set(JWE_TEST_EXE dac-jwe-test)

add_executable(${JWE_TEST_EXE}
    test/dac_jwe_test.cpp
    src/dac_jwt_jwe.cpp
    src/dac_jwt_jwk.cpp
)

target_compile_options(${JWE_TEST_EXE} PRIVATE -Wall -Wextra -Werror -Wno-unused-parameter
    ${PKG_MODULES_CFLAGS_OTHER} ${RDK_LOGGER_CFLAGS_OTHER}
)

target_include_directories(${JWE_TEST_EXE} PRIVATE
    ${PKG_MODULES_INCLUDE_DIRS} ${RDK_LOGGER_INCLUDE_DIRS}
)

link_directories(${JWE_TEST_EXE}
    ${PKG_MODULES_LIBRARY_DIRS} ${RDK_LOGGER_LIBRARY_DIRS}
)

target_link_libraries(${JWE_TEST_EXE} PRIVATE
    ${PKG_MODULES_LIBRARIES} ${RDK_LOGGER_LIBRARIES} ${EXTRA_LD_FLAGS}
)

install(TARGETS ${JWE_TEST_EXE} RUNTIME DESTINATION bin)
# } dac-jwe-test