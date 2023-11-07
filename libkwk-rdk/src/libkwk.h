/*
 * If not stated otherwise in this file or this component's LICENSE file the
 * following copyright and licenses apply:
 *
 * Copyright 2018 Liberty Global Service B.V.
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

#ifndef __LIBKWK_H__
#define __LIBKWK_H__

#ifdef __cplusplus
extern "C" {
#endif

/*
 ******************************************************************************
 * Function:    get_key_size
 * Description: Get size in bytes of private key
 * Parameters:  key_id (in) - Key ID
 * Returns:     Size in bytes of private key identified by key_id
 ******************************************************************************
 */
typedef unsigned int (*kwk_get_key_size_cb_t)(const char *key_id);

/*
 ******************************************************************************
 * Function:    get_key
 * Description: Get private key in DER format
 * Parameters:  key_id (in) - Key ID
 *              buffer (out) - Private key identified by key_id in DER format
 *              buffer_size (in) - Size in bytes of buffer
 *              buffer_size (out) - Number of bytes written to buffer
 *              wrapping_key_id (in) - Unused, set to 0
 * Returns:     None
 * Notes:       The caller is responsible for allocating and freeing buffer.
 *              If buffer is smaller than the key size no data is written.
 ******************************************************************************
 */
typedef void (*kwk_get_key_cb_t)(const char *key_id,
                                 unsigned char *buffer,
                                 unsigned int *buffer_size,
                                 int wrapping_key_id);

/* Callback function table */

typedef struct kwk_cb_table_s
{
    kwk_get_key_size_cb_t get_key_size_cb;
    kwk_get_key_cb_t get_key_cb;
} kwk_cb_table_t;

/*
 ******************************************************************************
 * Function:    kwk_get_cb_table
 * Parameters:  None
 * Returns:     Table with get_key_size & get_key callbacks
 ******************************************************************************
 */
const kwk_cb_table_t *kwk_get_cb_table(void);

#ifdef __cplusplus
}
#endif

#endif /* __LIBKWK_H__ */

