#ifndef XMSS_SHAKE256_WRAPPER_H
#define XMSS_SHAKE256_WRAPPER_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/// SHAKE256 wrapper matching xmss-reference sha_cb_t signature.
/// Absorbs all input, squeezes exactly 32 bytes.
/// Returns 0 on success.
int xmss_shake256_wrapper(const unsigned char *in,
                          unsigned long long inlen,
                          unsigned char *out);

#ifdef __cplusplus
}
#endif

#endif
