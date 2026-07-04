#include "common.h"
#include <inttypes.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>

void mem_read(uintptr_t block_num, uint8_t *buf);
void mem_write(uintptr_t block_num, const uint8_t *buf);

static uint64_t cycle_cnt = 0;

typedef struct {
    uint8_t valid;
    uint8_t dirty;
    uint32_t tag;
    uint8_t *data;
} CacheLine;

static int set_index_width;
static int tag_width;
static CacheLine **cache;
static int num_sets;
static int num_ways;
static uint64_t access_count, hit_count, miss_count;

void cycle_increase(int n) { cycle_cnt += n; }

void init_cache(int total_size_width, int associativity_width) {
    set_index_width = total_size_width - BLOCK_WIDTH - associativity_width;
    tag_width = 32 - BLOCK_WIDTH - set_index_width;
    // printf("Cache Init: total_size=2^%d B, associativity=2^%d, num_sets=2^%d, tag_width=%d bits\n",
    //        total_size_width, associativity_width, set_index_width, tag_width);
    num_sets = 1 << set_index_width;
    num_ways = 1 << associativity_width;

    cache = (CacheLine **)malloc(num_sets * sizeof(CacheLine *));
    for (int i = 0; i < num_sets; i++) {
        cache[i] = (CacheLine *)malloc(num_ways * sizeof(CacheLine));
        for (int j = 0; j < num_ways; j++) {
            cache[i][j].valid = 0;
            cache[i][j].dirty = 0;
            cache[i][j].tag = 0;
            cache[i][j].data = (uint8_t *)malloc(BLOCK_SIZE * sizeof(uint8_t));
        }
    }
    access_count = 0;
    hit_count = 0;
    miss_count = 0;
}

// 安全读取 4 字节（小端）
static uint32_t read_uint32(uint8_t *ptr) {
    return (uint32_t)ptr[0]
         | ((uint32_t)ptr[1] << 8)
         | ((uint32_t)ptr[2] << 16)
         | ((uint32_t)ptr[3] << 24);
}

// 逐字节判断掩码，写入对应字节
static void write_uint32(uint8_t *ptr, uint32_t data, uint32_t wmask) {
    for (int j = 0; j < 4; j++) {
        uint32_t byte_mask = 0xFFu << (j * 8);
        if (wmask & byte_mask) {
            ptr[j] = (data >> (j * 8)) & 0xFFu;
        }
    }
}

// 在 set 中查找 tag，返回 way 或 -1
static int find_way(int set_index, uint32_t tag) {
    for (int i = 0; i < num_ways; i++) {
        if (cache[set_index][i].valid && cache[set_index][i].tag == tag) {
            return i;
        }
    }
    return -1;
}

// 随机替换路
static int choose_replace_way(int set_index) {
    (void)set_index;
    return rand() % num_ways;
}

// 将 block_num 装入指定 set/way（不负责写回已脏行）
static void load_block_to_way(uintptr_t block_num, int set_index, int way) {
    cache[set_index][way].valid = 1;
    cache[set_index][way].dirty = 0;
    cache[set_index][way].tag = (uint32_t)(block_num >> set_index_width);
    mem_read(block_num, cache[set_index][way].data);
}

// 将指定行写回内存并清脏标志
static void writeback_way(int set_index, int way) {
    uintptr_t tag = cache[set_index][way].tag;
    uintptr_t block_num = (tag << set_index_width) | ( (uintptr_t)set_index & mask_with_len(set_index_width) );
    mem_write(block_num, cache[set_index][way].data);
    cache[set_index][way].dirty = 0;
}

// 读取 addr 对齐的 4 字节（addr 可能非对齐）
// 处理跨 BLOCK 边界的情况
uint32_t cache_read(uintptr_t addr) {
    // printf("cache_%s: addr=0x%08x\n", __func__, (unsigned int)addr);
    access_count++;

    // align 到 4 字节边界
    uintptr_t aligned_addr = addr & ~0x3u;
    uintptr_t aligned_block_num = aligned_addr >> BLOCK_WIDTH;
    int aligned_block_offset = aligned_addr & mask_with_len(BLOCK_WIDTH);

    int set_index = aligned_block_num & mask_with_len(set_index_width);
    uint32_t tag = (uint32_t)(aligned_block_num >> set_index_width);

    // 单块内读取
    if (aligned_block_offset + 4 <= BLOCK_SIZE) {
        int way = find_way(set_index, tag);
        if (way != -1) {
            hit_count++;
            cycle_increase(1);
            uint32_t val = read_uint32(cache[set_index][way].data + aligned_block_offset);
            // printf("  HIT: aligned_data=0x%08x,\n", val);
            return val;
        }

        // miss
        // printf("cache_%s: miss addr=0x%08x\n", __func__, (unsigned int)addr);
        miss_count++;
        cycle_increase(100);

        int replace_way = choose_replace_way(set_index);
        if (cache[set_index][replace_way].valid && cache[set_index][replace_way].dirty) {
            writeback_way(set_index, replace_way);
        }
        load_block_to_way(aligned_block_num, set_index, replace_way);

        uint32_t val = read_uint32(cache[set_index][replace_way].data + aligned_block_offset);
        // printf("  MISS loaded: aligned_data=0x%08x,\n", val);
        return val;
    }
    else {
        // 跨块读取：分两块处理
        uint8_t tmp[4] = {0}; // 初始化以消除编译器未初始化警告
        int first_part = BLOCK_SIZE - aligned_block_offset; // 1..3
        int second_part = 4 - first_part;

        // 第一块
        int way1_set = aligned_block_num & mask_with_len(set_index_width);
        uint32_t tag1 = (uint32_t)(aligned_block_num >> set_index_width);
        int way1 = find_way(way1_set, tag1);
        if (way1 == -1) {
            miss_count++;
            cycle_increase(100);
            int rep = choose_replace_way(way1_set);
            if (cache[way1_set][rep].valid && cache[way1_set][rep].dirty) writeback_way(way1_set, rep);
            load_block_to_way(aligned_block_num, way1_set, rep);
            way1 = rep;
        } else {
            cycle_increase(1);
        }

        // 第二块
        uintptr_t second_block_num = aligned_block_num + 1;
        int way2_set = second_block_num & mask_with_len(set_index_width);
        uint32_t tag2 = (uint32_t)(second_block_num >> set_index_width);
        int way2 = find_way(way2_set, tag2);
        if (way2 == -1) {
            miss_count++;
            cycle_increase(100);
            int rep2 = choose_replace_way(way2_set);
            if (cache[way2_set][rep2].valid && cache[way2_set][rep2].dirty) writeback_way(way2_set, rep2);
            load_block_to_way(second_block_num, way2_set, rep2);
            way2 = rep2;
        } else {
            cycle_increase(1);
        }

        // 合并两块的字节
        memcpy(tmp, cache[way1_set][way1].data + aligned_block_offset, first_part);
        memcpy(tmp + first_part, cache[way2_set][way2].data, second_part);

        uint32_t val = (uint32_t)tmp[0] | ((uint32_t)tmp[1] << 8) | ((uint32_t)tmp[2] << 16) | ((uint32_t)tmp[3] << 24);
        // printf("  MISS/CROSS loaded: aligned_data=0x%08x,\n", val);
        return val;
    }
}

// 写操作：处理写分配、写回、以及跨块写（按字节处理 wmask）
void cache_write(uintptr_t addr, uint32_t data, uint32_t wmask) {
    // printf("cache_%s: addr=0x%08x\n", __func__, (unsigned int)addr);
    access_count++;

    uintptr_t aligned_addr = addr & ~0x3u;
    int byte_offset = aligned_addr & mask_with_len(BLOCK_WIDTH);
    uintptr_t base_block_num = aligned_addr >> BLOCK_WIDTH;

    // 单块写入
    if (byte_offset + 4 <= BLOCK_SIZE) {
        int set_index = base_block_num & mask_with_len(set_index_width);
        uint32_t tag = (uint32_t)(base_block_num >> set_index_width);

        int way = find_way(set_index, tag);
        if (way != -1) {
            // hit
            hit_count++;
            cycle_increase(1);
            write_uint32(cache[set_index][way].data + byte_offset, data, wmask);
            cache[set_index][way].dirty = 1;
            return;
        }

        // miss -> 写分配
        miss_count++;
        cycle_increase(100);

        int rep = choose_replace_way(set_index);
        if (cache[set_index][rep].valid && cache[set_index][rep].dirty) {
            writeback_way(set_index, rep);
        }
        load_block_to_way(base_block_num, set_index, rep);
        write_uint32(cache[set_index][rep].data + byte_offset, data, wmask);
        cache[set_index][rep].dirty = 1;
        return;
    }
    else {
        // 跨块写：逐字节写入，确保对应块已加载（写分配）
        uintptr_t block_nums[2] = { base_block_num, base_block_num + 1 };
        int present[2] = {0, 0};

        for (int k = 0; k < 2; k++) {
            int set_idx = block_nums[k] & mask_with_len(set_index_width);
            uint32_t tg = (uint32_t)(block_nums[k] >> set_index_width);
            int w = find_way(set_idx, tg);
            if (w != -1) present[k] = 1;
        }

        if (present[0] && present[1]) {
            hit_count++;
            cycle_increase(1);
        } else {
            miss_count++;
            cycle_increase(100);
            for (int k = 0; k < 2; k++) {
                if (!present[k]) {
                    uintptr_t bnum = block_nums[k];
                    int set_idx = bnum & mask_with_len(set_index_width);
                    int rep = choose_replace_way(set_idx);
                    if (cache[set_idx][rep].valid && cache[set_idx][rep].dirty) {
                        writeback_way(set_idx, rep);
                    }
                    load_block_to_way(bnum, set_idx, rep);
                }
            }
        }

        // 按字节写入（只写 wmask 指定的字节）
        for (int j = 0; j < 4; j++) {
            uint32_t byte_mask = 0xFFu << (j * 8);
            if (wmask & byte_mask) {
                uintptr_t byte_addr = aligned_addr + j;
                uintptr_t bnum = byte_addr >> BLOCK_WIDTH;
                int in_block_offset = byte_addr & mask_with_len(BLOCK_WIDTH);
                int set_idx = bnum & mask_with_len(set_index_width);
                uint32_t tg = (uint32_t)(bnum >> set_index_width);
                int way_idx = find_way(set_idx, tg);
                if (way_idx == -1) {
                    // 保险加载（通常上面已加载）
                    int rep = choose_replace_way(set_idx);
                    if (cache[set_idx][rep].valid && cache[set_idx][rep].dirty) writeback_way(set_idx, rep);
                    load_block_to_way(bnum, set_idx, rep);
                    way_idx = rep;
                }
                uint8_t byte_val = (data >> (j * 8)) & 0xFFu;
                cache[set_idx][way_idx].data[in_block_offset] = byte_val;
                cache[set_idx][way_idx].dirty = 1;
            }
        }
        return;
    }
}

void display_statistic(void) {
    printf("===== Cache Statistics =====\n");
    printf("Total accesses: %lu\n", access_count);
    printf("Hit count: %lu (%.2f%%)\n", hit_count,
           access_count > 0 ? (double)hit_count / access_count * 100 : 0);
    printf("Miss count: %lu (%.2f%%)\n", miss_count,
           access_count > 0 ? (double)miss_count / access_count * 100 : 0);
    printf("Total cycles: %lu\n", cycle_cnt);
    printf("============================\n");
}