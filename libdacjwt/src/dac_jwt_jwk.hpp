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

#ifndef DAC_JWT_JWK_HPP_
#define DAC_JWT_JWK_HPP_

#include <openssl/evp.h>

namespace dac_jwt
{
// Create JWK for RSA public key
// pkey [IN]  - RSA public key
// jwk  [OUT] - JWK for RSA public key (null-terminated string)
// Returns 0 on success, -1 on error
// ATTENTION: jwk must be freed by caller

int CreateRsaPublicJwk(const EVP_PKEY* pkey,
                       char** jwk);

// Create JWK for RSA private key
// pkey [IN]  - RSA private key
// jwk  [OUT] - JWK for RSA private key (null-terminated string)
// Returns 0 on success, -1 on error
// ATTENTION: jwk must be cleared & freed by caller

int CreateRsaPrivateJwk(const EVP_PKEY* pkey,
                        char** jwk);
} // namespace dac_jwt

#endif // ifndef DAC_JWT_JWK_HPP_

