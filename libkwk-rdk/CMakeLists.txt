# If not stated otherwise in this file or this component's LICENSE file the
# following copyright and licenses apply:
#
# Copyright 2023 Liberty Global Service B.V.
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
# Author: Damian Wrobel <dwrobel@ertelnet.rybnik.pl>
#

cmake_minimum_required(VERSION 3.16)
project(libkwk VERSION 1.4.1 LANGUAGES C)


option("Install libraries" INSTALL_LIBS ON)
option("Install headers" INSTALL_HEADERS ON)

find_package(PkgConfig)
include(GNUInstallDirs)

# libkwk {

    if (${INSTALL_LIBS})
        set(CMAKE_CSTANDARD 11)

        set (SONAME "kwk")

        set (REQUIRES_PUBLIC kwk-header)
        set (REQUIRES_PRIVATE openssl )
        set (REQUIRES ${REQUIRES_PUBLIC} ${REQUIRES_PRIVATE})
        pkg_check_modules(PKG_MODULES REQUIRED ${REQUIRES})


        add_library(${SONAME} SHARED
            src/libkwk.c
        )

        set(${SONAME}_PUBLIC_HEADERS
        )

        set_target_properties(
            ${SONAME}     PROPERTIES
            VERSION       ${PROJECT_VERSION}
            SOVERSION     ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
#            PUBLIC_HEADER "${${SONAME}_PUBLIC_HEADERS}"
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

        set(PKGCONF_INCLUDE_SUBDIR "/rdk/libkwk")

        foreach(LIB ${CMAKE_CXX_IMPLICIT_LINK_LIBRARIES})
            set(PKGCONF_LIBS_PRIVATE "${PKGCONF_LIBS_PRIVATE} -l${LIB}")
        endforeach()

        configure_file(${SONAME}.pc.in ${SONAME}.pc @ONLY)

        install (
            TARGETS                   ${SONAME}
            LIBRARY       DESTINATION ${CMAKE_INSTALL_LIBDIR}
 #           PUBLIC_HEADER DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}${PKGCONF_INCLUDE_SUBDIR}
        )

        install(
            FILES       ${CMAKE_BINARY_DIR}/${SONAME}.pc
            DESTINATION ${CMAKE_INSTALL_LIBDIR}/pkgconfig
        )
    endif(${INSTALL_LIBS})

    unset(INSTALL_LIBS CACHE)

# } libkwk


# libkwk-rdk-header {

    if (${INSTALL_HEADERS})
        set (SONAME "kwk-header")

        set(${SONAME}_PUBLIC_HEADERS
            src/libkwk.h
        )

        set(PKGCONF_INCLUDE_SUBDIR "/rdk/libkwk")

        configure_file(${SONAME}.pc.in ${SONAME}.pc @ONLY)

        install (
            FILES ${${SONAME}_PUBLIC_HEADERS}
            DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}${PKGCONF_INCLUDE_SUBDIR}
        )

        install(
            FILES       ${CMAKE_BINARY_DIR}/${SONAME}.pc
            DESTINATION ${CMAKE_INSTALL_LIBDIR}/pkgconfig
        )
    endif(${INSTALL_HEADERS})

    unset(INSTALL_HEADERS CACHE)

# } libkwk-rdk-header
