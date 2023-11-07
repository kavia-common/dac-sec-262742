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

#include <cassert>
#include <string.h>
#include <cjose/header.h>
#include <cjose/jwe.h>
#include <cjose/util.h>
#include <openssl/evp.h>
#include "dac_jwt_jwe.hpp"
#include "dac_jwt_jwk.hpp"
#include "dac_jwt_log.hpp"
#include "libkwk.h"

namespace dac_jwt
{
// Get "kid" (Key ID) header parameter from protected header
// Verify "alg", "enc" and "cty" header parameters
// compact [IN]  - JWE Compact Serialisation (null-terminated string)
// key_id  [OUT] - Key ID (null-terminated string)
// Returns 0 on success, -1 on error
// ATTENTION: key_id must be freed by caller

int GetJweKeyId(const char* compact,
                char** key_id)
{
    int rv = -1;
    cjose_jwe_t* jwe = NULL;
    cjose_header_t* header = NULL;
    cjose_err err;
    const char* alg = NULL;
    const char* enc = NULL;
    const char* cty = NULL;
    const char* kid = NULL;

    assert(compact != NULL);
    assert(key_id != NULL);

    if ((jwe = cjose_jwe_import(compact, strlen(compact), &err)) == NULL)
    {
        Log::error("%s: Couldn't import JWE compact serialisation: %s", __FUNCTION__, err.message);
    }
    else if ((header = cjose_jwe_get_protected(jwe)) == NULL)
    {
        Log::error("%s: Couldn't get protected header", __FUNCTION__);
    }
    else if ((alg = cjose_header_get(header, "alg", &err)) == NULL)
    {
        Log::error("%s: Couldn't get \"alg\" header parameter: %s", __FUNCTION__, err.message);
    }
    else if (strncmp(alg, "RSA-OAEP", strlen("RSA-OAEP")) != 0)
    {
        Log::error("%s: \"alg\" isn't \"RSA-OAEP\"", __FUNCTION__);
    }
    else if ((enc = cjose_header_get(header, "enc", &err)) == NULL)
    {
        Log::error("%s: Couldn't get \"enc\" header parameter: %s", __FUNCTION__, err.message);
    }
    else if (strncmp(enc, "A256CBC-HS512", strlen("A256CBC-HS512")) != 0)
    {
        Log::error("%s: \"enc\" isn't \"A256CBC-HS512\"", __FUNCTION__);
    }
    else if ((cty = cjose_header_get(header, "cty", &err)) == NULL)
    {
        Log::error("%s: Couldn't get \"cty\" header parameter: %s", __FUNCTION__, err.message);
    }
    else if (strncmp(cty, "JWT", strlen("JWT")) != 0)
    {
        Log::error("%s: \"cty\" isn't \"JWT\"", __FUNCTION__);
    }
    else if ((kid = cjose_header_get(header, "kid", &err)) == NULL)
    {
        Log::error("%s: Couldn't get \"kid\" header parameter: %s", __FUNCTION__, err.message);
    }
    else if ((*key_id = strdup(kid)) == NULL)
    {
        Log::error("%s: Couldn't copy key ID", __FUNCTION__);
    }
    else
    {
        // Success
        rv = 0;
    }

    cjose_jwe_release(jwe);
    return rv;
}

// Function:    getKeyFromBinary
// Description: Look-up private key from library using key ID
// Parameters:  keyId (in) - key ID
//              kwkCallbacks (in) - callbacks for KWK library
//              key (out) - private key
// Returns:     0 => Success, -1 => Failure
//
// Note for LGi: Consider synchronizing changes with lgicert_GetKeyFromBinary().

static int getKeyFromBinary(const char *keyId, const kwk_cb_table_t* const kwkCallbacks, EVP_PKEY **key)
{
    int rv = -1;
    *key = nullptr;

    if ((kwkCallbacks == nullptr)
         || (kwkCallbacks->get_key_size_cb == nullptr)
         || (kwkCallbacks->get_key_cb == nullptr))
    {
        Log::error("[%s:%d] KWK library callbacks not defined\n", __FUNCTION__, __LINE__);
    }
    else
    {
        unsigned char *keyBuf = nullptr;
        unsigned int keySize = kwkCallbacks->get_key_size_cb(keyId);

        if ((keyBuf = static_cast<unsigned char *>(malloc(keySize))) == nullptr)
        {
            Log::error("[%s:%d] Not enough memory\n", __FUNCTION__, __LINE__);
        }
        else
        {
            kwkCallbacks->get_key_cb(keyId, keyBuf, &keySize, 0);

            const unsigned char *keyBufPtr = keyBuf;

            if ((*key = d2i_PrivateKey(EVP_PKEY_RSA, nullptr, &keyBufPtr, keySize)) == nullptr)
            {
                Log::error("[%s:%d] Could not read private key: %s\n", __FUNCTION__, __LINE__, keyId);
            }
            else
            {
                /* Success */
                rv = 0;
            }

            OPENSSL_cleanse(keyBuf, keySize);
            free(keyBuf);
        }
    }

    return rv;
}

// Get Key Wrapping Key (KWK) in JWK format
// key_id   [IN]  - KWK Id (null-terminated string)
// cb_table [IN]  - callback function table for libkwk
// key      [OUT] - KWK in JWK format (null-terminated string)
// Returns 0 on success, !=0 on error
// ATTENTION: key must be cleared & freed by caller

int GetKwkJwk(const char* key_id,
              const kwk_cb_table_t* const cb_table,
              char** key)
{
    int rv = -1;
    EVP_PKEY* pkey = NULL;

    assert(key_id != NULL);
    assert(cb_table != NULL);
    assert(key != NULL);

    if ((rv = getKeyFromBinary(key_id, cb_table, &pkey)) != 0)
    {
        Log::error("%s: Couldn't get KWK", __FUNCTION__);
    }
    else if ((rv = CreateRsaPrivateJwk(pkey, key)) != 0)
    {
        Log::error("%s: Couldn't create JWK", __FUNCTION__);
    }

    EVP_PKEY_free(pkey);
    return rv;
}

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
               size_t* plaintext_len)
{
    int rv = -1;
    cjose_err err;
    cjose_jwe_t* jwe = NULL;
    cjose_jwk_t* jwk = NULL;

    assert(compact != NULL);
    assert(key != NULL);
    assert(plaintext != NULL);
    assert(plaintext_len != NULL);

    if ((jwe = cjose_jwe_import(compact, strlen(compact), &err)) == NULL)
    {
        Log::error("%s: Couldn't import JWE : %s", __FUNCTION__, err.message);
    }
    else if ((jwk = cjose_jwk_import(key, strlen(key), &err)) == NULL)
    {
        Log::error("%s: Couldn't import JWK: %s", __FUNCTION__, err.message);
    }
    else if ((*plaintext = cjose_jwe_decrypt(jwe, jwk, plaintext_len, &err)) == NULL)
    {
        Log::error("%s: Couldn't decrypt JWE: %s", __FUNCTION__, err.message);
    }
    else
    {
        // Success
        rv = 0;
    }

    cjose_jwe_release(jwe);
    cjose_jwk_release(jwk);
    return rv;
}

// Extract plaintext from JWE Compact Serialisation using Key Wrapping Key (KWK)
// compact       [IN] - JWE Compact Serialisation (null-terminated string)
// cb_table      [IN] - callback function table for libkwk
// plaintext     [OUT] - Decrypted plaintext
// plaintext_len [OUT] - Length of decrypted plaintext in characters
// Returns 0 on success, !=0 on error
// ATTENTION: plaintext must be freed by caller

int GetJwePlaintext(const char* compact,
                    const kwk_cb_table_t* const cb_table,
                    char** plaintext,
                    size_t* plaintext_len)
{
    int rv = -1;
    char* key_id = NULL;
    char* key = NULL;

    if (((rv = GetJweKeyId(compact, &key_id)) != 0) ||
        ((rv = GetKwkJwk(key_id, cb_table, &key)) != 0) ||
        ((rv = DecryptJwe(compact, key, reinterpret_cast<uint8_t**>(plaintext), plaintext_len)) != 0))
    {
        Log::error("%s: Couldn't decrypt plaintext", __FUNCTION__);
    }

    (*cjose_get_dealloc())(key_id);
    (*cjose_get_dealloc())(key);
    return rv;
}
} // namespace dac_jwt

