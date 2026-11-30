#pragma once

#include <cstdint>
#include <vector>

namespace dedup {

struct ChunkSpan {
    uint64_t offset;   
    uint32_t length;   
};

struct CdcParams {
    uint32_t minSize = 2048;    
    uint32_t avgSize = 8192;    
    uint32_t maxSize = 32768;   
};

std::vector<ChunkSpan> wholeFileChunking(uint64_t fileSize);
std::vector<ChunkSpan> fixedChunking(const uint8_t* data, uint64_t size, uint32_t chunkSize = 8192);
std::vector<ChunkSpan> contentDefinedChunking(const uint8_t* data, uint64_t size,
                                              const CdcParams& params = CdcParams{});

}  // namespace dedup