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

#ifndef DAC_JWT_JWS_HPP_
#define DAC_JWT_JWS_HPP_

namespace dac_jwt
{
// Get "kid" (Key ID) header parameter from protected header
// Verify "alg" (Algorithm) header parameter
// compact [IN] - JWS Compact Serialisation (null-terminated string)
// key_id  [OUT] - Key ID (null-terminated string)
// Returns 0 on success, -1 on error
// ATTENTION: key_id must be freed by caller

int GetJwsKeyId(const char* compact,
                char** key_id);

// Get RSA public key in JWK format from X.509 certificate
// pathname [IN]  - Absolute pathname to X.509 certificate (null-terminated string)
// jwk      [OUT] - RSA public key in JWK format (null-terminated string)
// Returns 0 on success, -1 on error
// ATTENTION: jwk must be freed by caller

int GetJwsJwk(const char* pathname,
              char** jwk);

// Verify JWS and extract payload
// compact [IN]  - JWS Compact Serialisation (null-terminated string)
// key     [IN]  - Public key in JWK format (null-terminated string)
// payload [OUT] - JWS Payload (null-terminated string)
// Returns 0 on success, -1 on error
// ATTENTION: payload must be freed by caller

int VerifyJws(const char* compact,
              const char* key,
              char** payload);
}

#endif // #ifndef DAC_JWT_JWS_HPP_
