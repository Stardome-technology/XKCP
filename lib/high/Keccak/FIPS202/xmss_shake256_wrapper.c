#include "SimpleFIPS202.h"
#include "xmss_shake256_wrapper.h"

int xmss_shake256_wrapper(const unsigned char *in,
                          unsigned long long inlen,
                          unsigned char *out)
{
    return SHAKE256(out, 32, in, inlen);
}
