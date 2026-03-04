#pragma once
#include <inttypes.h>
#include <iostream>
#include "Utilities.h"
#include <vector>

struct CacheConfig
{
    // Cache size in bytes.
    uint32_t cacheSize;
    // Cache block size in bytes.
    uint32_t blockSize;
    // Type of cache
    uint32_t ways;
    // Additional miss latency in cycles.
    uint32_t missLatency;
    // debug: Overload << operator to allow easy printing of CacheConfig
    friend std::ostream &operator<<(std::ostream &os, const CacheConfig &config)
    {
        os << "CacheConfig { " << config.cacheSize << ", " << config.blockSize << ", "
           << config.ways << ", " << config.missLatency << " }";
        return os;
    }
};


enum CacheOperation
{
    CACHE_READ = false,
    CACHE_WRITE = true
};

class Cache
{
private:
    struct CacheBlock
    {
        bool valid;
        uint32_t tag;
        uint32_t lruCounter; // For LRU tracking
    };

    uint32_t numSets;                          // Number of sets
    std::vector<std::vector<CacheBlock>> sets; // 2D vector [sets][ways]
    uint32_t hits, misses;

    void updateLRU(uint32_t setIndex, uint32_t wayIndex); // Update LRU counters
    int findVictim(uint32_t setIndex);                    // Find the block to replace using LRU

public:
    CacheConfig config;

    Cache(CacheConfig configParam); // Constructor
    ~Cache() = default;                                      // Default destructor

    /** Access the cache for read/write operations.
     * @return true for hit, false for miss
     * @param address: Memory address being accessed
     * @param readWrite: true for write, false for read
     */
    bool access(uint32_t address, CacheOperation readWrite);

    /** Dump the cache state for debugging */
    Status dump(const std::string &base_output_name);

    uint32_t getHits() { return hits; }
    uint32_t getMisses() { return misses; }
};