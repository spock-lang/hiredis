#include <stdio.h>
#include <string.h>
#include "read.h"

int main(void) {
    const char *invalid[] = {
        "(\r\n",   /* empty bignum (0 digits) */
        "(-\r\n",  /* bare minus sign (0 digits) */
    };
    const char *valid[] = {
        "(0\r\n",
        "(-0\r\n",
        "(123456789012345678901234567890\r\n",
        "(-999999999999999999999999999999\r\n",
    };
    int failures = 0;

    for (size_t i = 0; i < sizeof(invalid) / sizeof(invalid[0]); i++) {
        redisReader *r = redisReaderCreateWithFunctions(NULL);
        void *reply = NULL;
        redisReaderFeed(r, invalid[i], strlen(invalid[i]));
        int ret = redisReaderGetReply(r, &reply);
        if (ret != REDIS_ERR || r->err != REDIS_ERR_PROTOCOL) {
            fprintf(stderr, "FAIL invalid[%zu]: accepted malformed bignum (ret=%d, reply=%p)\n",
                    i, ret, reply);
            failures++;
        }
        redisReaderFree(r);
    }

    for (size_t i = 0; i < sizeof(valid) / sizeof(valid[0]); i++) {
        redisReader *r = redisReaderCreateWithFunctions(NULL);
        void *reply = NULL;
        redisReaderFeed(r, valid[i], strlen(valid[i]));
        int ret = redisReaderGetReply(r, &reply);
        if (ret != REDIS_OK || reply != (void *)REDIS_REPLY_BIGNUM) {
            fprintf(stderr, "FAIL valid[%zu]: rejected valid bignum (ret=%d, err=%s)\n",
                    i, ret, r->errstr);
            failures++;
        }
        redisReaderFree(r);
    }

    if (failures) return 1;
    printf("PASS: RESP3 bignum validation requires at least one digit\n");
    return 0;
}
