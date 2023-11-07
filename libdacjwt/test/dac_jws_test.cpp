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

#include <iomanip>
#include <iostream>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <cjose/jwk.h>
#include <cjose/jws.h>
#include <cjose/util.h>
#include "dac_jwt_jwk.hpp"
#include "dac_jwt_jws.hpp"
#include "dac_jwt_log.hpp"

using namespace dac_jwt;

static int OmiJwsSign(const char* payload,
                      const char* key_id,
                      const char* key,
                      char** jws)
{
    int rv = -1;
    cjose_err err;
    cjose_jwk_t* json_web_key = NULL;
    cjose_jws_t* json_web_signature = NULL;
    cjose_header_t* protected_header = NULL;
    const char* compact_serialisation = NULL;

    if ((protected_header = cjose_header_new(&err)) == NULL)
    {
        Log::error("%s: cjose_header_new: %s", __FUNCTION__, err.message);
    }
    else if (!cjose_header_set(protected_header, "alg", CJOSE_HDR_ALG_RS256, &err))
    {
        Log::error("%s: cjose_header_set: %s", __FUNCTION__, err.message);
    }
    else if (!cjose_header_set(protected_header, "kid", key_id, &err))
    {
        Log::error("%s: cjose_header_set: %s", __FUNCTION__, err.message);
    }
    else if ((json_web_key = cjose_jwk_import(key, strlen(key), &err)) == NULL)
    {
        Log::error("%s: cjose_jwk_import: %s", __FUNCTION__, err.message);
    }
    else if ((json_web_signature = cjose_jws_sign(json_web_key,
                                                  protected_header,
                                                  reinterpret_cast<const uint8_t*>(payload),
                                                  strlen(payload),
                                                  &err)) == NULL)
    {
        Log::error("%s: cjose_jws_sign: %s", __FUNCTION__, err.message);
    }
    else if (!cjose_jws_export(json_web_signature, &compact_serialisation, &err))
    {
        Log::error("%s: cjose_jws_export: %s", __FUNCTION__, err.message);
    }
    else if ((*jws = strdup(compact_serialisation)) == NULL)
    {
        Log::error("%s: strdup: %s", __FUNCTION__, strerror(errno));
    }
    else
    {
        // Success
        rv = 0;
    }

    cjose_jws_release(json_web_signature);
    cjose_header_release(protected_header);
    cjose_jwk_release(json_web_key);

    return rv;
}

int main()
{
    /*
     * Data from RFC-7515 is:
     * Copyright (c) 2015 IETF Trust, M.Jones, J.Bradley, N.Sakimura
     * Licensed under the BSD-3 License
     *
     * See RFC7515 A.2 Example JWS Using RSASSA-PKCS1-v1_5 SHA-256
     */
    const char* payload =
        "{\"iss\":\"joe\",\r\n"
        " \"exp\":1300819380,\r\n"
        " \"http://example.com/is_root\":true}";

    const char* key_id = "12345678-1234-1234-1234-123456789012";

    const char* key =
        "{ \"kty\":\"RSA\","
        "\"n\":\"ofgWCuLjybRlzo0tZWJjNiuSfb4p4fAkd_wWJcyQoTbji9k0l8W26mPddxHmfHQp-Vaw-4qPCJrcS2mJPMEzP1Pt0Bm4d4QlL-yRT-SFd2lZS-"
        "pCgNMsD1W_YpRPEwOWvG6b32690r2jZ47soMZo9wGzjb_7OMg0LOL-bSf63kpaSHSXndS5z5rexMdbBYUsLA9e-KXBdQOS-"
        "UTo7WTBEMa2R2CapHg665xsmtdVMTBQY4uDZlxvb3qCo5ZwKh9kG4LT6_I5IhlJH7aGhyxXFvUK-DWNmoudF8NAco9_"
        "h9iaGNj8q2ethFkMLs91kzk2PAcDTW9gb54h4FRWyuXpoQ\","
        "\"e\":\"AQAB\","
        "\"d\":\"Eq5xpGnNCivDflJsRQBXHx1hdR1k6Ulwe2JZD50LpXyWPEAeP88vLNO97IjlA7_GQ5sLKMgvfTeXZx9SE-7YwVol2NXOoAJe46sui395IW_GO-"
        "pWJ1O0BkTGoVEn2bKVRUCgu-GjBVaYLU6f3l9kJfFNS3E0QbVdxzubSu3Mkqzjkn439X0M_V51gfpRLI9JYanrC4D4qAdGcopV_"
        "0ZHHzQlBjudU2QvXt4ehNYTCBr6XCLQUShb1juUO1ZdiYoFaFQT5Tw8bGUl_x_jTj3ccPDVZFD9pIuhLhBOneufuBiB4cS98l2SR_"
        "RQyGWSeWjnczT0QU91p1DhOVRuOopznQ\","
        "\"p\":\"4BzEEOtIpmVdVEZNCqS7baC4crd0pqnRH_5IB3jw3bcxGn6QLvnEtfdUdiYrqBdss1l58BQ3KhooKeQTa9AB0Hw_"
        "Py5PJdTJNPY8cQn7ouZ2KKDcmnPGBY5t7yLc1QlQ5xHdwW1VhvKn-nXqhJTBgIPgtldC-KDV5z-y2XDwGUc\","
        "\"q\":\"uQPEfgmVtjL0Uyyx88GZFF1fOunH3-7cepKmtH4pxhtCoHqpWmT8YAmZxaewHgHAjLYsp1ZSe7zFYHj7C6ul7TjeLQeZD_YwD66t62wDmpe_HlB-"
        "TnBA-njbglfIsRLtXlnDzQkv5dTltRJ11BKBBypeeF6689rjcJIDEz9RWdc\","
        "\"dp\":\"BwKfV3Akq5_MFZDFZCnW-wzl-CCo83WoZvnLQwCTeDv8uzluRSnm71I3QCLdhrqE2e9YkxvuxdBfpT_PI7Yz-"
        "FOKnu1R6HsJeDCjn12Sk3vmAktV2zb34MCdy7cpdTh_YVr7tss2u6vneTwrA86rZtu5Mbr1C1XsmvkxHQAdYo0\","
        "\"dq\":\"h_96-mK1R_7glhsum81dZxjTnYynPbZpHziZjeeHcXYsXaaMwkOlODsWa7I9xXDoRwbKgB719rrmI2oKr6N3Do9U0ajaHF-"
        "NKJnwgjMd2w9cjz3_-kyNlxAr2v4IKhGNpmM5iIgOS1VZnOZ68m6_pbLBSp3nssTdlqvd0tIiTHU\","
        "\"qi\":\"IYd7DHOhrWvxkwPQsRM2tOgrjbcrfvtQJipd-DlcxyVuuM9sQLdgjVk2oy26F0EmpScGLq2MowX7fhd_"
        "QJQ3ydy5cY7YIBi87w93IKLEdfnbJtoOPLUW0ITrJReOgo1cq9SbsxYawBgfp_gh6A5603k2-ZQwVK0JKSHuLFkuQ3U\" }";

    // Modulus generated as follows:
    // openssl x509 -modulus -in /usr/share/certificates/12345678-1234-1234-1234-123456789012-cert.pem
    // Copy and paste modulus in hexadecimal format to modulus.txt
    // $ xxd -r -p modulus.txt modulus.bin
    // $ base64 modulus.bin | sed 's/+/-/g' | sed 's/\//_/g' | sed 's/=//g'

    const char* jwkref =
        "{\"kty\":\"RSA\","
        "\"n\":\"................................"
        "................................"
        "................................"
        "................................"
        "................................\","
        "\"e\":\"....\"}";

    Log::init();

    // Check GetJwsJwk

    char* jwk = NULL;

    int rv = GetJwsJwk("/usr/share/certificates/12345678-1234-1234-1234-123456789012-cert.pem", &jwk);

    if (rv != 0)
    {
        std::cerr << "GetJwsJwk FAIL: Couldn't read RSA public key" << std::endl;
        exit(EXIT_FAILURE);
    }

    if (strncmp(jwk, jwkref, strlen(jwkref)) != 0)
    {
        std::cerr << "GetJwsKeyId FAIL: Incorrect JWK: " << jwk << std::endl;
        exit(EXIT_FAILURE);
    }

    std::cout << "GetJwsJwk PASS:" << std::endl << jwk << std::endl;
    (*cjose_get_dealloc())(jwk);

    // Create JWS 

    char* jws = NULL;

    if (OmiJwsSign(payload, key_id, key, &jws) != 0)
    {
        std::cerr << "OmiJwsSign FAIL: See journal for details" << std::endl;
        exit(EXIT_FAILURE);
    }

    // Check GetJwsKeyId 

    char* kid = NULL;

    if (GetJwsKeyId(jws, &kid) != 0)
    {
        std::cerr << "GetJwsKeyId FAIL: Couldn't get key ID" << std::endl;
        exit(EXIT_FAILURE);
    }

    if (strncmp(kid, key_id, strlen(key_id)) != 0)
    {
        std::cerr << "GetJwsKeyId FAIL: Incorrect key ID: " << kid << std::endl;
        exit(EXIT_FAILURE);
    }

    std::cout << "GetJwsKeyId PASS:" << std::endl << kid << std::endl;
    free(kid);

    // Check VerifyJws

    char* plaintext = NULL;

    if (VerifyJws(jws, key, &plaintext) != 0)
    {
        std::cerr << "VerifyJws FAIL: Couldn't verify JWS" << std::endl;
        exit(EXIT_FAILURE);
    }

    if (strncmp(payload, plaintext, strlen(payload)) != 0)
    {
        std::cerr << "VerifyJws FAIL: Incorrect payload" << plaintext << std::endl;
        exit(EXIT_FAILURE);
    }

    std::cout << "VerifyJws PASS: " << std::endl << plaintext << std::endl;

    free(jws);
    free(plaintext);
    return 0;
}

