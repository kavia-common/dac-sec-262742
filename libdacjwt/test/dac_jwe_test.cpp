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

#include <iostream>
#include <string.h>
#include <cjose/header.h>
#include <cjose/jwe.h>
#include <openssl/bio.h>
#include <openssl/err.h>
#include <openssl/evp.h>
#include <openssl/pem.h>
#include <openssl/x509.h>
#include "dac_jwt_jwk.hpp"
#include "dac_jwt_jwe.hpp"
#include "dac_jwt_log.hpp"

using namespace dac_jwt;

/*
 * Data from RFC-7515 is:
 * Copyright (c) 2015 IETF Trust, M.Jones, J.Bradley, N.Sakimura
 * Licensed under the BSD-3 License
*/
static const char* key =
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

static const char* plaintext = "The quick brown fox jumped over the lazy dog.";

// Certificate for KWK for KWK ID 1234567890123456
static const char* certificate =
"-----BEGIN CERTIFICATE-----\n\
...............................................\n\
...............................................\n\
...............................................\n\
...............................................\n\
...............................................\n\
...............................................\n\
........................\n\
-----END CERTIFICATE-----";

static int CreateJweProtectedHeader(const char* kid,
                                    cjose_header_t** header)
{
    int rv = -1;
    cjose_err err;
    cjose_header_t* hdr = NULL;

    if ((hdr = cjose_header_new(&err)) == NULL)
    {
        std::cerr << __FUNCTION__ << ": cjose_header_new: " << err.message << std::endl;
    }
    else if (!cjose_header_set(hdr, "alg", CJOSE_HDR_ALG_RSA_OAEP, &err))
    {
        std::cerr << __FUNCTION__ << ": cjose_header_set (\"alg\"): " << err.message << std::endl;
    }
    else if (!cjose_header_set(hdr, "enc", CJOSE_HDR_ENC_A256CBC_HS512, &err))
    {
        std::cerr << __FUNCTION__ << ": cjose_header_set (\"enc\"): " << err.message << std::endl;
    }
    else if (!cjose_header_set(hdr, "cty", "JWT", &err))
    {
        std::cerr << __FUNCTION__ << ": cjose_header_set (\"cty\"): " << err.message << std::endl;
    }
    else if (!cjose_header_set(hdr, "kid", kid, &err))
    {
        std::cerr << __FUNCTION__ << ": cjose_header_set (\"kid\"): " << err.message << std::endl;
    }
    else
    {
        // Success
        rv = 0;
        *header = hdr;
    }

    return rv;
}

static int CreateJwe(cjose_header_t* header,
                     const char* key,
                     const char* plaintext,
                     char** jwe)
{
    int rv = -1;
    cjose_err err;
    cjose_jwk_t* json_web_key = NULL;
    cjose_jwe_t* json_web_encryption = NULL;

    if ((json_web_key = cjose_jwk_import(key, strlen(key), &err)) == NULL)
    {
        std::cerr << __FUNCTION__ << ": cjose_jwk_import: " << err.message << std::endl;
    }
    else if ((json_web_encryption = cjose_jwe_encrypt(json_web_key, header, reinterpret_cast<const uint8_t*>(plaintext), strlen(plaintext), &err)) == NULL)
    {
        std::cerr << __FUNCTION__ << ": cjose_jwe_encrypt: " << err.message << std::endl;
    }
    else if ((*jwe = cjose_jwe_export(json_web_encryption, &err)) == NULL)
    {
        std::cerr << __FUNCTION__ << ": cjose_jwe_export: " << err.message << std::endl;
    }
    else
    {
        // Success
        rv = 0;
    }

    cjose_jwk_release(json_web_key);
    return rv;
}

int main()
{
    const char* kid = "1234567890123456";
    cjose_header_t* header = NULL;
    char* compact = NULL;
    uint8_t* payload = NULL;
    size_t payload_len = 0;

    Log::init();

    // Test with local key

    if (CreateJweProtectedHeader(kid, &header) != 0)
    {
        std::cerr << "CreateJweProtectedHeader failed" << std::endl;
    }
    else if (CreateJwe(header, key, plaintext, &compact) != 0)
    {
        std::cerr << "CreateJwe failed" << std::endl;
    }
    else if (DecryptJwe(compact, key, &payload, &payload_len) != 0)
    {
        std::cerr << "DecryptJwe failed" << std::endl;
    }
    else if (strncmp(plaintext, reinterpret_cast<char*>(payload), strlen(plaintext)) != 0)
    {
        std::cerr << "Unencrypted and decrypted payloads don't match" << std::endl;
    }
    else
    {
        std::string decrypted_plaintext;
        decrypted_plaintext.append(reinterpret_cast<char*>(payload), payload_len);
        std::cout << "JWE Test with local key: PASS: " << decrypted_plaintext << std::endl;
    }

    free(payload);
    free(compact);

    // Test with KWK

    BIO* bio = NULL;
    X509* x509 = NULL;
    EVP_PKEY* pkey = NULL;
    char* jwk = NULL;
    char errbuf[512];

    // Create RSA public key in JWK format
    if ((bio = BIO_new_mem_buf(certificate, strlen(certificate))) == NULL)
    {
        std::cerr << "BIO_new_mem_buf failed" << std::endl;
    }
    else if ((x509 = PEM_read_bio_X509(bio, NULL, 0, NULL)) == NULL)
    {
        ERR_error_string_n(ERR_peek_last_error(), errbuf, sizeof errbuf);
        std::cerr << "PEM_read_bio_X509 failed: " << errbuf << std::endl;
    }
    else if ((pkey = X509_get_pubkey(x509)) == NULL)
    {
        std::cerr << "X509_get_pubkey failed" << std::endl;
    }
    else if (CreateRsaPublicJwk(pkey, &jwk) != 0)
    {
        std::cerr << "CreateRsaPublicJwk failed" << std::endl;
    }
    else if (CreateJwe(header, jwk, plaintext, &compact) != 0)
    {
        std::cerr << "CreateJwe failed" << std::endl;
    }
    if (GetJwePlaintext(compact, kwk_get_cb_table(), reinterpret_cast<char**>(&payload), &payload_len) != 0)
    {
        std::cerr << "Couldn't get plaintext" << std::endl;
    }
    else if (strncmp(plaintext, reinterpret_cast<char*>(payload), strlen(plaintext)) != 0)
    {
        std::cerr << "Unencrypted and decrypted payloads don't match" << std::endl;
    }
    else
    {
        std::string decrypted_plaintext;
        decrypted_plaintext.append(reinterpret_cast<char*>(payload), payload_len);
        std::cout << "JWS Test with KWK: PASS:" << decrypted_plaintext << std::endl;
    }

    free(payload);
    free(compact);
    free(jwk);
    cjose_header_release(header);
    return 0;
}

