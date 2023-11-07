/*
 * If not stated otherwise in this file or this component's LICENSE file the
 * following copyright and licenses apply:
 *
 * Copyright 2023 Liberty Global Service B.V.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

/*****************************************************************************
*
* Author: Damian Wrobel <dwrobel@ertelnet.rybnik.pl>
*
******************************************************************************/


#define _GNU_SOURCE
#include <errno.h>
#include <string.h>
#include <sys/param.h>
#include <sys/stat.h>

#include <openssl/crypto.h>
#include <openssl/pem.h>

#include "libkwk.h"

#ifndef BASEDIR
#  define BASEDIR "/etc/pki/kwk/private"
#endif

static const char *get_key_file_name(const char * const key_id) {
    char *fname = NULL;
    char *base_dir = BASEDIR;
    size_t base_dir_len = strlen(base_dir);
    char *separator = "";
    
    if (base_dir_len > 1) {
        if (base_dir[base_dir_len - 1] != '/') {
            separator = "/";
        }
    }

    if (asprintf(&fname, "%s%s%s", base_dir, separator, key_id) == -1) {
        fprintf(stderr, "kwk: creating file path failed.\n"); fflush(stderr);
        return NULL;
    }

    return fname;
}

/**
 * Retrieves the key in the DER format.
 *
 * @buf - Buffer to which the key data will be copied (can be NULL),
 * @buf_size (in) - Size in bytes of buffer (can be 0).
 * @buf_size (out) - Number of bytes written to buffer.
 *
 * Returns the length of the key [bytes] in the DER format.
 */
static int kwk_get_key(const char *key_id, unsigned char *buf, unsigned int *buf_size) {
    const char * const fname = get_key_file_name(key_id);
    FILE* fp = NULL;
    EVP_PKEY* private_key = NULL;
    unsigned char *key_data = NULL;
    unsigned int rv = 0;

    do {
        if (fname == NULL)
            break;

        fp = fopen(fname, "rb");

        if (fp == NULL) {
            fprintf(stderr, "kwk: opening file %s failed (error: %s)\n", fname, strerror(errno)); fflush(stderr);
            break;
        }

        private_key = PEM_read_PrivateKey(fp, NULL, NULL, NULL);

        if (private_key == NULL) {
            fprintf(stderr, "kwk: reading key failed (file: %s, error: %s)\n", fname, strerror(errno)); fflush(stderr);
            break;
        }

        const int length = i2d_PrivateKey(private_key, NULL);

        if (length <= 0) {
            fprintf(stderr, "kwk: could not get key size (file: %s, length: %d)\n", fname, length); fflush(stderr);
            break;
        }

        key_data = malloc(length);

        if (key_data == NULL) {
            fprintf(stderr, "kwk: could not allocate memory buffer (file: %s, length: %d)\n", fname, length); fflush(stderr);
            break;
        }

        unsigned char *pp = key_data;
        rv = i2d_PrivateKey(private_key, &pp);

        if (buf && buf_size) {
            *buf_size = MIN(*buf_size, length);
            memcpy(buf, key_data, *buf_size);
        }
    } while (0);

    if (key_data)
        free(key_data);

    if (private_key)
        EVP_PKEY_free(private_key);
    
    if (fp)
        fclose(fp);

    if (fname)
        free((void *)fname);

    return rv;
}

static unsigned int kwk_get_key_size(const char *key_id) {
    return kwk_get_key(key_id, NULL, 0);
}

static void kwk_get_key_data(const char *key_id,
                        unsigned char *buffer,
                        unsigned int *buffer_size,
                        int wrapping_key_id) {

    if (wrapping_key_id != 0) {
        fprintf(stderr, "kwk: unsupported wrapping key_id %d\n", wrapping_key_id); fflush(stderr);
        return;
    }

    kwk_get_key(key_id, buffer, buffer_size);
}

static kwk_cb_table_t kwk_cb_table = {
    .get_key_size_cb = kwk_get_key_size,
    .get_key_cb = kwk_get_key_data,
};

const kwk_cb_table_t *kwk_get_cb_table(void) {
    return &kwk_cb_table;
}
