#include <nod.h>

static uint8_t s_buf[64 * 1024];
static size_t s_pos, s_len;
static struct NodHandle *s_owner;

const void *nod_buf_read(struct NodHandle *handle, size_t *out_len)
{
    if (handle != s_owner || s_pos >= s_len) {
        int64_t n = nod_read(handle, s_buf, sizeof(s_buf));
        s_owner = handle;
        s_pos = 0;
        s_len = n > 0 ? (size_t)n : 0;
        if (n < 0) {
            *out_len = 0;
            return NULL;
        }
    }
    *out_len = s_len - s_pos;
    return s_buf + s_pos;
}

void nod_buf_consume(struct NodHandle *handle, size_t n)
{
    if (handle == s_owner) {
        s_pos += n < s_len - s_pos ? n : s_len - s_pos;
    }
}
