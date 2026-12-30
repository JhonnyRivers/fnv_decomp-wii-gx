/* M1: minimal <ncrypt.h> shim. CNG is not available on the Wii. */
#pragma once
#include <stdint.h>
typedef intptr_t NCRYPT_HANDLE;
typedef intptr_t NCRYPT_PROV_HANDLE;
typedef intptr_t NCRYPT_KEY_HANDLE;
typedef intptr_t NCRYPT_HASH_HANDLE;
typedef intptr_t NCRYPT_SECRET_HANDLE;
typedef uint32_t SECURITY_STATUS;
