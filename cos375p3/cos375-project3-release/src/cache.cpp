// Sample cache implementation with a random variable to simulate hits and misses

#include "cache.h"

#include <cassert>
#include <fstream>
#include <iostream>
#include <iomanip>  
#include <random>

#include "Utilities.h"

using namespace std;

// TODO: Modify this file to complete your implementation of the cache

bool isPowerOfTwo(uint32_t x) {
    return x && !(x & (x - 1));
}

Cache::Cache(CacheConfig configParam) : config(configParam)
{
    // Add validation
    if (config.cacheSize == 0 || config.blockSize == 0 || config.ways == 0) {
        throw std::invalid_argument("Invalid cache configuration parameters");
    }
    if (config.cacheSize % (config.blockSize * config.ways) != 0) {
        throw std::invalid_argument("Cache size must be divisible by (block size * ways)");
    }
    if (!isPowerOfTwo(config.blockSize) || !isPowerOfTwo(config.cacheSize)) {
        throw std::invalid_argument("Cache size and block size must be powers of 2");
    }
    
    numSets = config.cacheSize / (config.blockSize * config.ways);
    sets.resize(numSets, vector<CacheBlock>(config.ways, {false, 0, 0}));
    hits = 0;
    misses = 0;
}

// Access the cache for a read/write operation
bool Cache::access(uint32_t address, CacheOperation readWrite)
{
    // uint32_t blockOffset = address % config.blockSize;
    uint32_t index = (address / config.blockSize) % numSets;
    uint32_t tag = address / (config.blockSize * numSets);

    // Useful for debugging
    /*
    std::cout << "Accessing address: 0x" << std::hex << address << std::dec << std::endl;
    std::cout << "Block offset: " << blockOffset << std::endl;
    std::cout << "Index: " << index << std::endl;
    std::cout << "Tag:" << tag << std::endl;
    */

    // Search for a hit in the cache set
    for (uint32_t i = 0; i < config.ways; i++)
    {
        if (sets[index][i].valid && sets[index][i].tag == tag)
        {
            hits++;
            updateLRU(index, i);
            return true; // Cache hit
        }
    }

    // Miss: Replace a block using LRU
    misses++;
    int victim = findVictim(index);
    sets[index][victim].valid = true;
    sets[index][victim].tag = tag;
    updateLRU(index, victim);


    return false; // Cache miss
}

void Cache::updateLRU(uint32_t setIndex, uint32_t wayIndex)
{
    // Get the current counter value of the accessed block
    uint32_t currentCounter = sets[setIndex][wayIndex].lruCounter;
    
    // Update all blocks in the set that have a lower counter value
    for (uint32_t i = 0; i < config.ways; i++) {
        if (sets[setIndex][i].lruCounter < currentCounter) {
            sets[setIndex][i].lruCounter++;
        }
    }
    
    // Set the accessed block's counter to 0 (most recently used)
    sets[setIndex][wayIndex].lruCounter = 0;
}

int Cache::findVictim(uint32_t setIndex)
{
    // First, look for any invalid blocks
    for (uint32_t i = 0; i < config.ways; i++) {
        if (!sets[setIndex][i].valid) {
            return i;
        }
    }
    
    // If no invalid blocks, find the one with highest LRU counter (least recently used)
    uint32_t maxCounter = 0;
    int victimWay = 0;
    
    for (uint32_t i = 0; i < config.ways; i++) {
        if (sets[setIndex][i].lruCounter > maxCounter) {
            maxCounter = sets[setIndex][i].lruCounter;
            victimWay = i;
        }
    }
    
    return victimWay;
}

// Dump method definition, you can write your own dump info
Status Cache::dump(const std::string &base_output_name)
{
    ofstream cache_out(base_output_name + "_cache_state.out");
    if (cache_out)
    {
        // Cache Configuration
        cache_out << "---------------------" << endl;
        cache_out << "Cache Configuration" << endl;
        cache_out << "---------------------" << endl;
        cache_out << "Size: " << config.cacheSize << " bytes" << std::endl;
        cache_out << "Block Size: " << config.blockSize << " bytes" << std::endl;
        cache_out << "Ways: " << config.ways << std::endl;
        cache_out << "Number of Sets: " << numSets << std::endl;
        cache_out << "Miss Latency: " << config.missLatency << " cycles" << std::endl;

        // Cache Organization
        cache_out << "\nCache Organization:" << std::endl;
        cache_out << "Block Offset Bits: " << log2(config.blockSize) << std::endl;
        cache_out << "Index Bits: " << log2(numSets) << std::endl;
        cache_out << "Tag Bits: " << (32 - log2(config.blockSize) - log2(numSets)) << std::endl;
        cache_out << "Write Policy: Write-through, Write-allocate" << std::endl;

        // Cache Statistics
        cache_out << "\n---------------------" << endl;
        cache_out << "Cache Statistics" << endl;
        cache_out << "---------------------" << endl;
        cache_out << "Total Accesses: " << (hits + misses) << std::endl;
        cache_out << "Hits: " << hits << std::endl;
        cache_out << "Misses: " << misses << std::endl;
        double hitRate = (hits + misses > 0) ? 
            (double)hits / (hits + misses) * 100.0 : 0.0;
        cache_out << "Hit Rate: " << std::fixed << std::setprecision(2) 
                  << hitRate << "%" << std::endl;

        // Cache State
        cache_out << "\n---------------------" << endl;
        cache_out << "Cache State" << endl;
        cache_out << "---------------------" << endl;
        for (uint32_t i = 0; i < numSets; i++) {
            cache_out << "Set " << i << ": ";
            for (uint32_t j = 0; j < config.ways; j++) {
                cache_out << "[Way " << j << ": "
                         << "Valid=" << (sets[i][j].valid ? "1" : "0")
                         << " Tag=0x" << std::hex << sets[i][j].tag
                         << " LRU=" << std::dec << sets[i][j].lruCounter
                         << "] ";
            }
            cache_out << std::endl;
        }

        return SUCCESS;
    }
    else
    {
        cerr << LOG_ERROR << "Could not create cache state dump file" << endl;
        return ERROR;
    }
}