#include "chunker.h"
#include <array>

namespace dedup {
namespace {

struct GearTable {
    std::array<uint64_t, 256> v{};
    GearTable() {
        uint64_t x = 0x9E3779B97F4A7C15ull;  
        for (int i = 0; i < 256; ++i) {
            x += 0x9E3779B97F4A7C15ull;       
            uint64_t z = x;
            z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;   
            z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
            v[i] = z ^ (z >> 31);             
        }
    }
};

const GearTable& gear() {
    static const GearTable t;
    return t;
}

uint64_t maskBits(uint32_t avgSize) {
    uint32_t bits = 0;
    while ((1u << bits) < avgSize) ++bits;
    return (bits >= 32) ? 0xFFFFFFFFull : ((1ull << bits) - 1ull);
}

}  

std::vector<ChunkSpan> wholeFileChunking(uint64_t fileSize) {
    std::vector<ChunkSpan> spans;
    if (fileSize == 0) return spans;
    const uint64_t kMaxLen = 0xFFFFFFFFull;
    uint64_t off = 0;
    while (off < fileSize) {
        uint64_t len = fileSize - off;
        if (len > kMaxLen) len = kMaxLen;
        spans.push_back({off, static_cast<uint32_t>(len)});
        off += len;
    }
    return spans;
}

std::vector<ChunkSpan> fixedChunking(const uint8_t* data, uint64_t size, uint32_t chunkSize) {
    (void)data;                       
    std::vector<ChunkSpan> spans;
    if (chunkSize == 0) chunkSize = 8192;
    spans.reserve(static_cast<std::size_t>(size / chunkSize + 1));   
    for (uint64_t off = 0; off < size; off += chunkSize) {
        uint64_t len = size - off;
        if (len > chunkSize) len = chunkSize;
        spans.push_back({off, static_cast<uint32_t>(len)});
    }
    return spans;
}

std::vector<ChunkSpan> contentDefinedChunking(const uint8_t* data, uint64_t size,
                                              const CdcParams& params) {
    std::vector<ChunkSpan> spans;
    if (size == 0) return spans;

    const uint32_t minS = params.minSize ? params.minSize : 512;
    const uint32_t maxS = params.maxSize > minS ? params.maxSize : minS * 4;
    const uint64_t mask = maskBits(params.avgSize ? params.avgSize : 8192);
    const std::array<uint64_t, 256>& g = gear().v;   

    uint64_t start = 0;   
    uint64_t h = 0;       

    for (uint64_t i = 0; i < size; ++i) {
        h = (h << 1) + g[data[i]];
        uint64_t len = i - start + 1;

        bool cut = false;
        if (len >= maxS) {
            cut = true;                        
        } else if (len >= minS) {
            cut = ((h & mask) == 0);
        }

        if (cut) {
            spans.push_back({start, static_cast<uint32_t>(len)});
            start = i + 1;
            h = 0;   
        }
    }

    if (start < size) {
        spans.push_back({start, static_cast<uint32_t>(size - start)});
    }
    return spans;
}

}  // namespace dedup