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

#ifndef _OPENSSL_COMPAT_H_
#define _OPENSSL_COMPAT_H_
#include <openssl/opensslv.h>
#include <openssl/engine.h>
#include <openssl/crypto.h>
#include <openssl/rsa.h>

#if OPENSSL_VERSION_NUMBER < 0x10100000L
static inline const BIGNUM *RSA_get0_n(const RSA *r)
{
    return r->n;
}

static inline const BIGNUM *RSA_get0_e(const RSA *r)
{
    return r->e;
}

static inline const BIGNUM *RSA_get0_d(const RSA *r)
{
    return r->d;
}

static inline const BIGNUM *RSA_get0_p(const RSA *r)
{
    return r->p;
}

static inline const BIGNUM *RSA_get0_q(const RSA *r)
{
    return r->q;
}

static inline const BIGNUM *RSA_get0_dmp1(const RSA *r)
{
    return r->dmp1;
}

static inline const BIGNUM *RSA_get0_dmq1(const RSA *r)
{
    return r->dmq1;
}

static inline const BIGNUM *RSA_get0_iqmp(const RSA *r)
{
    return r->iqmp;
}
#endif

#endif /* _OPENSSL_COMPAT_H_ */
