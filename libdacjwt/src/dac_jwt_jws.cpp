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
#include <string>
#include <errno.h>
#include <string.h>
#include <cjose/jws.h>
#include <openssl/err.h>
#include <openssl/evp.h>
#include <openssl/pem.h>
#include <openssl/x509.h>
#include "dac_jwt_jwk.hpp"
#include "dac_jwt_jws.hpp"
#include "dac_jwt_log.hpp"

namespace dac_jwt
{
// Get "kid" (Key ID) header parameter from protected header
// Verify "alg" (Algorithm) header parameter
// compact [IN] - JWS Compact Serialisation (null-terminated string)
// key_id  [OUT] - Key ID (null-terminated string)
// Returns 0 on success, -1 on error
// ATTENTION: key_id must be freed by caller

int GetJwsKeyId(const char* compact,
                char** key_id)
{
    int rv = -1;
    cjose_jws_t* jws = NULL;
    cjose_header_t* header = NULL;
    cjose_err err;
    const char* alg = NULL;
    const char* kid = NULL;

    assert(compact != NULL);

    if ((jws = cjose_jws_import(compact, strlen(compact), &err)) == NULL)
    {
        Log::error("%s: Couldn't import JWS compact serialisation: %s", __FUNCTION__, err.message);
    }
    else if ((header = cjose_jws_get_protected(jws)) == NULL)
    {
        Log::error("%s: Couldn't get protected header", __FUNCTION__);
    }
    else if ((alg = cjose_header_get(header, "alg", &err)) == NULL)
    {
        Log::error("%s: Couldn't get \"alg\" header parameter: %s", __FUNCTION__, err.message);
    }
    else if (strncmp(alg, "RS256", strlen("RS256")) != 0)
    {
        Log::error("%s: \"alg\" isn't RS256", __FUNCTION__);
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

    cjose_jws_release(jws);
    return rv;
}

// Get RSA public key in JWK format from X.509 certificate
// pathname [IN]  - Absolute pathname to X.509 certificate (null-terminated string)
// jwk      [OUT] - RSA public key in JWK format (null-terminated string)
// Returns 0 on success, -1 on error
// ATTENTION: jwk must be freed by caller

int GetJwsJwk(const char* pathname,
              char** jwk)
{
    int rv = -1;
    FILE* stream = NULL;
    X509* certificate = NULL;
    EVP_PKEY* pkey = NULL;

    assert(pathname != NULL);
    assert(jwk != NULL);

    if ((stream = fopen(pathname, "r")) == NULL)
    {
        Log::error("%s: fopen: %s: %s", __FUNCTION__, pathname, strerror(errno));
    }
    else if (PEM_read_X509(stream, &certificate, 0, NULL) == NULL)
    {
        Log::error("%s: PEM_read_X509: %lu", __FUNCTION__, ERR_peek_last_error());
    }
    else if ((pkey = X509_get_pubkey(certificate)) == NULL)
    {
        Log::error("%s: X509_get0_pubkey: %lu", __FUNCTION__, ERR_peek_last_error());
    }
    else if (CreateRsaPublicJwk(pkey, jwk) != 0)
    {
        Log::error("%s: Couldn't create JWK", __FUNCTION__);
    }
    else
    {
        // Success
        rv = 0;
    }

    EVP_PKEY_free(pkey);

    if (certificate != NULL)
    {
        X509_free(certificate);
    }

    if (stream != NULL)
    {
        fclose(stream);
    }

    return rv;
}

// Verify JWS and extract payload
// compact [IN]  - JWS Compact Serialisation (null-terminated string)
// key     [IN]  - Public key in JWK format (null-terminated string)
// payload [OUT] - JWS Payload (null-terminated string)
// Returns 0 on success, -1 on error
// ATTENTION: payload must be freed by caller using free()

int VerifyJws(const char* compact,
              const char* key,
              char** payload)
{
    int rv = -1;
    size_t plaintext_len = 0;
    uint8_t* plaintext= NULL;
    cjose_err err;
    cjose_jws_t* jws = NULL;
    cjose_jwk_t* jwk = NULL;

    assert(compact != NULL);
    assert(key != NULL);
    assert(payload != NULL);

    if ((jws = cjose_jws_import(compact, strlen(compact), &err)) == NULL)
    {
        Log::error("%s: Couldn't import JWS: %s", __FUNCTION__, err.message);
    }
    else if ((jwk = cjose_jwk_import(key, strlen(key), &err)) == NULL)
    {
        Log::error("%s: Couldn't import JWK: %s", __FUNCTION__, err.message);
    }
    else if (!cjose_jws_verify(jws, jwk, &err))
    {
        Log::error("%s: Couldn't verify JWS: %s", __FUNCTION__, err.message);
    }
    else if (!cjose_jws_get_plaintext(jws, &plaintext, &plaintext_len, &err))
    {
        Log::error("%s: Couldn't get plaintext: %s", __FUNCTION__, err.message);
    }
    else if ((*payload = strndup(reinterpret_cast<char*>(plaintext), plaintext_len)) == NULL)
    {
        Log::error("%s: strndup: %s", __FUNCTION__, strerror(errno));
    }
    else
    {
        // Success
        rv = 0;
    }

    cjose_jws_release(jws);
    cjose_jwk_release(jwk);
    return rv;
}
} // namespace dac_jwt

