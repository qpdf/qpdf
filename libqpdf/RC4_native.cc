#include <qpdf/RC4_native.hh>

#include <qpdf/QIntC.hh>

#include <span>
#include <string.h>

static void
swap_byte(unsigned char& a, unsigned char& b)
{
    unsigned char t;

    t = a;
    a = b;
    b = t;
}

namespace
{
    // Conversions from raw (pointer, length) pairs to bound-carrying spans
    // are concentrated here. The sizes relied on at these call sites are
    // established by the RC4_native API contract: the constructor is called
    // with key_len readable bytes at key_data (or with a NUL-terminated
    // string when key_len is -1), and process() is called with len readable
    // bytes at in_data and len writable bytes at out_data. i1 cycles with
    // % key_len, so it never reaches the extent of the key view. The state
    // array is a fixed-size member array whose extent is carried by the
    // view directly, and every index into it is either a loop variable
    // bounded by 256 or a % 256 result.
#ifdef __clang__
# pragma clang unsafe_buffer_usage begin
#endif
    template <typename T>
    std::span<T>
    span_of(T* p, size_t n)
    {
        return {p, n};
    }
#ifdef __clang__
# pragma clang unsafe_buffer_usage end
#endif
} // namespace

RC4_native::RC4_native(unsigned char const* key_data, int key_len)
{
    if (key_len == -1) {
        key_len = QIntC::to_int(strlen(reinterpret_cast<char const*>(key_data)));
    }

    std::span state_v{key.state};
    std::span key_v = span_of(key_data, key_len);

    for (int i = 0; i < 256; ++i) {
        state_v[i] = static_cast<unsigned char>(i);
    }
    key.x = 0;
    key.y = 0;

    int i1 = 0;
    int i2 = 0;
    for (int i = 0; i < 256; ++i) {
        i2 = (key_v[i1] + state_v[i] + i2) % 256;
        swap_byte(state_v[i], state_v[i2]);
        i1 = (i1 + 1) % key_len;
    }
}

void
RC4_native::process(unsigned char const* in_data, size_t len, unsigned char* out_data)
{
    std::span in_v = span_of(in_data, len);
    std::span out_v = span_of(out_data, len);
    std::span state_v{key.state};
    for (size_t i = 0; i < len; ++i) {
        key.x = static_cast<unsigned char>((key.x + 1) % 256);
        key.y = static_cast<unsigned char>((state_v[key.x] + key.y) % 256);
        swap_byte(state_v[key.x], state_v[key.y]);
        int xor_index = (state_v[key.x] + state_v[key.y]) % 256;
        out_v[i] = in_v[i] ^ state_v[QIntC::to_size(xor_index)];
    }
}
