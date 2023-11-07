/*
 * If not stated otherwise in this file or this component's LICENSE file the
 * following copyright and licenses apply:
 *
 * Copyright 2021 Liberty Global Service B.V.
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

#ifndef DAC_JWT_JWE_HPP_
#define DAC_JWT_JWE_HPP_

#include <libkwk.h>

namespace dac_jwt
{
// Get "kid" (Key ID) header parameter from protected header
// Verify "alg", "enc" and "cty" header parameters
// compact [IN]  - JWE Compact Serialisation (null-terminated string)
// key_id  [OUT] - Key ID (null-terminated string)
// Returns 0 on success, -1 on error
// ATTENTION: key_id must be freed by caller

int GetJweKeyId(const char* compact,
                char** key_id);

// Get Key Wrapping Key (KWK) in JWK format
// key_id   [IN]  - KWK Id (null-terminated string)
// cb_table [IN]  - callback function table for libkwk
// key      [OUT] - KWK in JWK format (null-terminated string)
// Returns 0 on success, !=0 on error
// ATTENTION: key must be cleared & freed by caller

int GetKwkJwk(const char* key_id,
              const kwk_cb_table_t* cb_table,
              char** key);

// Decrypt plaintext from JWE Compact Serialisation
// compact       [IN]  - JWE Compact Serialisation (null-terminated string)
// key           [IN]  - Key Wrapping Key in JWK format (null-terminated string)
// plaintext     [OUT] - Decrypted plaintext
// plaintext_len [OUT] - Length of decrypted plaintext in characters
// Returns 0 on success, -1 on error
// ATTENTION: plaintext must be freed by caller

int DecryptJwe(const char* compact,
               const char* key,
               uint8_t** plaintext,
               size_t* plaintext_len);

// Extract plaintext from JWE Compact Serialisation using Key Wrapping Key (KWK)
// compact       [IN] - JWE Compact Serialisation (null-terminated string)
// cb_table      [IN] - callback function table for libkwk
// plaintext     [OUT] - Decrypted plaintext
// plaintext_len [OUT] - Length of decrypted plaintext in characters
// Returns 0 on success, !=0 on error
// ATTENTION: plaintext must be freed by caller

int GetJwePlaintext(const char* compact,
                    const kwk_cb_table_t* cb_table,
                    char** plaintext,
                    size_t* plaintext_len);
} // namespace dac_jwt

#endif // ifndef DAC_JWT_JWE_HPP_

