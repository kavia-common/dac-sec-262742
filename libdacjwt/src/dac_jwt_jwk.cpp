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
#include <cstring>
#include <cjose/base64.h>
#include <cjose/util.h>
#include <jansson.h>
#include <openssl/bn.h>
#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <openssl/rsa.h>
#include "dac_jwt_jwk.hpp"
#include "dac_jwt_log.hpp"
#include "openssl_compat.h"

namespace dac_jwt
{
static int AddRsaComponent(const char* name,
                           const BIGNUM* bn,
                           json_t* jwk)
{
    int rv = -1;

    if (bn == NULL)
    {
        Log::error("%s: Component undefined", __FUNCTION__);
    }
    else
    {
        int num_bytes = BN_num_bytes(bn);
        unsigned char* component = NULL;

        if ((component = static_cast<unsigned char*>(OPENSSL_malloc(num_bytes))) == NULL)
        {
            Log::error("%s: Couldn't allocate memory for component", __FUNCTION__);
        }
        else
        {
            char* b64_buf = NULL;
            size_t b64_buflen = 0;
            json_t* value = NULL;

            // Parameters for RSA public & private keys are Base64urlUInt-encoded according to RFC 7518, Section 6.3
            // BN_bn2bin converts into unsigned big-endian format as required for Base64urlUInt encoding

            BN_bn2bin(bn, component);

            if (!cjose_base64url_encode(static_cast<const uint8_t*>(component), num_bytes, &b64_buf, &b64_buflen, NULL))
            {
                Log::error("%s: cjose_base64url_encode failed", __FUNCTION__);
            }
            else if ((value = json_stringn(b64_buf, b64_buflen)) == NULL)
            {
                Log::error("%s: json_stringn failed", __FUNCTION__);
            }
            else if (json_object_set_new(jwk, name, value) != 0)
            {
                Log::error("%s: json_object_set_new failed", __FUNCTION__);
            }
            else
            {
                // Success
                rv = 0;
            }

            (*cjose_get_dealloc())(b64_buf);
            OPENSSL_cleanse(component, num_bytes);
            OPENSSL_free(component);
        }
    }

    return rv;
}

// Create JWK for RSA public key
// pkey [IN]  - RSA public key
// jwk  [OUT] - JWK for RSA public key (null-terminated string)
// Returns 0 on success, -1 on error
// ATTENTION: jwk must be freed by caller

int CreateRsaPublicJwk(const EVP_PKEY* pkey,
                       char** jwk)
{
    int rv = -1;
    RSA* rsa = NULL;
    json_t* object = NULL;
    json_t* key_type = NULL;

    assert(pkey != NULL);
    assert(jwk != NULL);

    if ((rsa = EVP_PKEY_get1_RSA(const_cast<EVP_PKEY*>(pkey))) == NULL)
    {
        Log::error("%s: EVP_PKEY_get1_RSA failed", __FUNCTION__);
    }
    else if ((object = json_object()) == NULL)
    {
        Log::error("%s: Couldn't create JSON object", __FUNCTION__);
    }
    else if ((key_type = json_string("RSA")) == NULL)
    {
        Log::error("%s: Couldn't create JSON string", __FUNCTION__);
    }
    else if (json_object_set_new(object, "kty", key_type) != 0)
    {
        Log::error("%s: Couldn't set \"kty\" value", __FUNCTION__);
    }
    else if (AddRsaComponent("n", RSA_get0_n(rsa), object) != 0)
    {
        Log::error("%s: Couldn't add modulus", __FUNCTION__);
    }
    else if (AddRsaComponent("e", RSA_get0_e(rsa), object) != 0)
    {
        Log::error("%s: Couldn't add public exponent", __FUNCTION__);
    }
    else if ((*jwk = json_dumps(object, JSON_COMPACT)) == NULL)
    {
        Log::error("%s: Couldn't encode JSON object", __FUNCTION__);
    }
    else
    {
        // Success
        rv = 0;
    }

    if (object != NULL)
    {
        json_decref(object);
    }

    if (rsa != NULL)
    {
        // Key is erased by RSA_free before memory is freed
        RSA_free(rsa);
    }

    return rv;
}

// Create JWK for RSA private key
// pkey [IN]  - RSA private key
// jwk  [OUT] - JWK for RSA private key (null-terminated string)
// Returns 0 on success, -1 on error
// ATTENTION: jwk must be cleared & freed by caller

int CreateRsaPrivateJwk(const EVP_PKEY* pkey,
                        char** jwk)
{
    int rv = -1;
    RSA* rsa = NULL;
    json_t* object = NULL;
    json_t* key_type = NULL;

    assert(pkey != NULL);
    assert(jwk != NULL);

    if ((rsa = EVP_PKEY_get1_RSA(const_cast<EVP_PKEY*>(pkey))) == NULL)
    {
        Log::error("%s: EVP_PKEY_get1_RSA failed", __FUNCTION__);
    }
    else if ((object = json_object()) == NULL)
    {
        Log::error("%s: Couldn't create JSON object", __FUNCTION__);
    }
    else if ((key_type = json_string("RSA")) == NULL)
    {
        Log::error("%s: Couldn't create JSON string", __FUNCTION__);
    }
    else if (json_object_set_new(object, "kty", key_type) != 0)
    {
        Log::error("%s: Couldn't set \"kty\" value", __FUNCTION__);
    }
    else if (AddRsaComponent("n", RSA_get0_n(rsa), object) != 0)
    {
        Log::error("%s: Couldn't add modulus", __FUNCTION__);
    }
    else if (AddRsaComponent("e", RSA_get0_e(rsa), object) != 0)
    {
        Log::error("%s: Couldn't add public exponent", __FUNCTION__);
    }
    else if (AddRsaComponent("d", RSA_get0_d(rsa), object) != 0)
    {
        Log::error("%s: Couldn't add private exponent", __FUNCTION__);
    }
    else if (AddRsaComponent("p", RSA_get0_p(rsa), object) != 0)
    {
        Log::error("%s: Couldn't add first prime factor", __FUNCTION__);
    }
    else if (AddRsaComponent("q", RSA_get0_q(rsa), object) != 0)
    {
        Log::error("%s: Couldn't add second prime factor", __FUNCTION__);
    }
    else if (AddRsaComponent("dp", RSA_get0_dmp1(rsa), object) != 0)
    {
        Log::error("%s: Couldn't add first factor CRT exponent", __FUNCTION__);
    }
    else if (AddRsaComponent("dq", RSA_get0_dmq1(rsa), object) != 0)
    {
        Log::error("%s: Couldn't add second factor CRT exponent", __FUNCTION__);
    }
    else if (AddRsaComponent("qi", RSA_get0_iqmp(rsa), object) != 0)
    {
        Log::error("%s: Couldn't add first CRT coefficient", __FUNCTION__);
    }
    else if ((*jwk = json_dumps(object, JSON_COMPACT)) == NULL)
    {
        Log::error("%s: Couldn't encode JSON object", __FUNCTION__);
    }
    else
    {
        // Success
        rv = 0;
    }

    if (object != NULL)
    {
        json_decref(object);
    }

    if (rsa != NULL)
    {
        // Key is erased by RSA_free before memory is freed
        RSA_free(rsa);
    }

    return rv;
}
} // namespace dac_jwt

