#include <qpdf/Pl_PNGFilter.hh>

#include <qpdf/QUtil.hh>
#include <qpdf/Util.hh>
#include <qpdf/global_private.hh>

#include <climits>
#include <cstring>
#include <span>

using namespace qpdf;

namespace
{
    unsigned long long const& memory_limit = global::Limits::png_max_memory();

    // Conversions from raw (pointer, length) pairs to bound-carrying spans are
    // concentrated here. The size guarantees relied on at these call sites are
    // established by the Pipeline::write API contract (len bytes readable at data)
    // and by the Pl_PNGFilter constructor (row buffers are allocated and cleared
    // as bytes_per_row + 1 bytes).
#ifdef __clang__
# pragma clang unsafe_buffer_usage begin
#endif
    std::span<unsigned char>
    byte_span(unsigned char* p, size_t n)
    {
        return {p, n};
    }

    std::span<const unsigned char>
    byte_span(unsigned char const* p, size_t n)
    {
        return {p, n};
    }
#ifdef __clang__
# pragma clang unsafe_buffer_usage end
#endif
} // namespace

static int
abs_diff(int a, int b)
{
    return a > b ? a - b : b - a;
}

Pl_PNGFilter::Pl_PNGFilter(
    char const* identifier,
    Pipeline* next,
    action_e action,
    uint32_t columns,
    uint32_t samples_per_pixel,
    uint32_t bits_per_sample) :
    Pipeline(identifier, next),
    action(action)
{
    util::assertion(next, "Attempt to create Pl_PNGFilter with nullptr as next");
    util::no_ci_rt_error_if(
        samples_per_pixel < 1, "PNGFilter created with invalid samples_per_pixel");
    util::no_ci_rt_error_if(
        !(bits_per_sample == 1 || bits_per_sample == 2 || bits_per_sample == 4 ||
          bits_per_sample == 8 || bits_per_sample == 16),
        "PNGFilter created with invalid bits_per_sample not 1, 2, 4, 8, or 16");
    auto bits_per_pixel = 1ULL * bits_per_sample * samples_per_pixel;
    util::no_ci_rt_error_if(
        !util::fits<uint32_t>(bits_per_pixel + 7),
        "PNGFilter created with bits_per_sample and samples_per_pixel values that cause overflow");
    util::no_ci_rt_error_if(
        !util::fits<uint32_t>(columns),
        "PNGFilter created with columns value that causes overflow");
    bytes_per_pixel = static_cast<uint32_t>((bits_per_pixel + 7) / 8);
    auto bpr = ((columns * bits_per_pixel) + 7) / 8;
    util::no_ci_rt_error_if(
        bpr == 0 || !util::fits<uint32_t>(bpr + 1), "PNGFilter created with invalid columns value");
    util::no_ci_rt_error_if(
        memory_limit > 0 && bpr > (memory_limit / 2U), "PNGFilter memory limit exceeded");
    bytes_per_row = static_cast<uint32_t>(bpr);
    buf1 = QUtil::make_shared_array<unsigned char>(bytes_per_row + 1);
    buf2 = QUtil::make_shared_array<unsigned char>(bytes_per_row + 1);
    memset(buf1.get(), 0, bytes_per_row + 1);
    memset(buf2.get(), 0, bytes_per_row + 1);
    cur_row = buf1.get();
    prev_row = buf2.get();

    // number of bytes per incoming row
    incoming = (action == a_encode ? bytes_per_row : bytes_per_row + 1);
}

void
Pl_PNGFilter::setMemoryLimit(unsigned long long limit)
{
    global::Limits::png_max_memory(limit);
}

void
Pl_PNGFilter::write(unsigned char const* data, size_t len)
{
    std::span<const unsigned char> src = byte_span(data, len);
    size_t left = incoming - pos;
    size_t offset = 0;
    while (len >= left) {
        // finish off current row
        auto dst = byte_span(cur_row, incoming).subspan(pos);
        memcpy(dst.data(), src.subspan(offset).data(), left);
        offset += left;
        len -= left;

        processRow();

        // Swap rows
        unsigned char* t = prev_row;
        prev_row = cur_row;
        cur_row = t ? t : buf2.get();
        memset(cur_row, 0, bytes_per_row + 1);
        left = incoming;
        pos = 0;
    }
    if (len) {
        auto dst = byte_span(cur_row, incoming).subspan(pos);
        memcpy(dst.data(), src.subspan(offset).data(), len);
    }
    pos += len;
}

void
Pl_PNGFilter::processRow()
{
    if (action == a_encode) {
        encodeRow();
    } else {
        decodeRow();
    }
}

void
Pl_PNGFilter::decodeRow()
{
    int filter = cur_row[0];
    if (prev_row) {
        switch (filter) {
        case 0:
            break;
        case 1:
            decodeSub();
            break;
        case 2:
            decodeUp();
            break;
        case 3:
            decodeAverage();
            break;
        case 4:
            decodePaeth();
            break;
        default:
            // ignore
            break;
        }
    }

    auto row = byte_span(cur_row, bytes_per_row + 1).subspan(1);
    next()->write(row.data(), row.size());
}

void
Pl_PNGFilter::decodeSub()
{
    auto buffer = byte_span(cur_row, bytes_per_row + 1).subspan(1);
    unsigned int bpp = bytes_per_pixel;

    for (unsigned int i = 0; i < bytes_per_row; ++i) {
        unsigned char left = 0;

        if (i >= bpp) {
            left = buffer[i - bpp];
        }

        buffer[i] = static_cast<unsigned char>(buffer[i] + left);
    }
}

void
Pl_PNGFilter::decodeUp()
{
    auto buffer = byte_span(cur_row, bytes_per_row + 1).subspan(1);
    auto above_buffer = byte_span(prev_row, bytes_per_row + 1).subspan(1);

    for (unsigned int i = 0; i < bytes_per_row; ++i) {
        unsigned char up = above_buffer[i];
        buffer[i] = static_cast<unsigned char>(buffer[i] + up);
    }
}

void
Pl_PNGFilter::decodeAverage()
{
    auto buffer = byte_span(cur_row, bytes_per_row + 1).subspan(1);
    auto above_buffer = byte_span(prev_row, bytes_per_row + 1).subspan(1);
    auto bpp = bytes_per_pixel;

    for (unsigned int i = 0; i < bytes_per_row; ++i) {
        int left = 0;
        int up = 0;

        if (i >= bpp) {
            left = buffer[i - bpp];
        }

        up = above_buffer[i];
        buffer[i] = static_cast<unsigned char>(buffer[i] + (left + up) / 2);
    }
}

void
Pl_PNGFilter::decodePaeth()
{
    auto buffer = byte_span(cur_row, bytes_per_row + 1).subspan(1);
    auto above_buffer = byte_span(prev_row, bytes_per_row + 1).subspan(1);
    auto bpp = bytes_per_pixel;

    for (unsigned int i = 0; i < bytes_per_row; ++i) {
        int left = 0;
        int up = above_buffer[i];
        int upper_left = 0;

        if (i >= bpp) {
            left = buffer[i - bpp];
            upper_left = above_buffer[i - bpp];
        }

        buffer[i] = static_cast<unsigned char>(buffer[i] + PaethPredictor(left, up, upper_left));
    }
}

int
Pl_PNGFilter::PaethPredictor(int a, int b, int c)
{
    int p = a + b - c;
    int pa = abs_diff(p, a);
    int pb = abs_diff(p, b);
    int pc = abs_diff(p, c);

    if (pa <= pb && pa <= pc) {
        return a;
    }
    if (pb <= pc) {
        return b;
    }
    return c;
}

void
Pl_PNGFilter::encodeRow()
{
    // For now, hard-code to using UP filter.
    unsigned char ch = 2;
    next()->write(&ch, 1);
    if (prev_row) {
        auto cur = byte_span(cur_row, bytes_per_row);
        auto prev = byte_span(prev_row, bytes_per_row);
        for (unsigned int i = 0; i < bytes_per_row; ++i) {
            ch = static_cast<unsigned char>(cur[i] - prev[i]);
            next()->write(&ch, 1);
        }
    } else {
        next()->write(cur_row, bytes_per_row);
    }
}

void
Pl_PNGFilter::finish()
{
    if (pos) {
        // write partial row
        processRow();
    }
    prev_row = nullptr;
    cur_row = buf1.get();
    pos = 0;
    memset(cur_row, 0, bytes_per_row + 1);

    next()->finish();
}
