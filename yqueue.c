#include "yqueue.h"

// 定义宏计算队列大小
#define YQUEUE_SIZE(q) (((q)->tail + (q)->capacity - (q)->head) % (q)->capacity)

void yqueue_init(yqueue_t *q, uint8_t *buffer, uint32_t capacity) {
    q->buf = buffer;
    q->capacity = capacity;
    q->head = 0;
    q->tail = 0;
}

void yqueue_reset(yqueue_t *q) {
    q->head = 0;
    q->tail = 0;
}

uint32_t yqueue_size(const yqueue_t *q) {
    return YQUEUE_SIZE(q);
}

uint32_t yqueue_capacity(const yqueue_t *q) {
    return q->capacity;
}

int yqueue_is_empty(const yqueue_t *q) {
    return YQUEUE_SIZE(q) == 0;
}

int yqueue_is_full(const yqueue_t *q) {
    return YQUEUE_SIZE(q) == q->capacity;
}

int yqueue_push_byte(yqueue_t *q, uint8_t b) {
    if (yqueue_is_full(q)) return 0;
    q->buf[q->tail] = b;
    q->tail = (q->tail + 1u) % q->capacity;
    return 1;
}

uint32_t yqueue_push(yqueue_t *q, const uint8_t *data, uint32_t len) {
    if (len == 0u || yqueue_is_full(q)) return 0;
    uint32_t can_write = q->capacity - YQUEUE_SIZE(q);
    if (len > can_write) len = can_write;

    uint32_t first = q->capacity - q->tail;
    if (first > len) first = len;

    for (uint32_t i = 0; i < first; ++i)
        q->buf[q->tail + i] = data[i];

    uint32_t remain = len - first;
    for (uint32_t i = 0; i < remain; ++i)
        q->buf[i] = data[first + i];

    q->tail = (q->tail + len) % q->capacity;
    return len;
}

int yqueue_pop_byte(yqueue_t *q, uint8_t *out) {
    if (yqueue_is_empty(q)) return 0;
    if (out) *out = q->buf[q->head];
    q->head = (q->head + 1u) % q->capacity;
    return 1;
}

uint32_t yqueue_pop(yqueue_t *q, uint8_t *out, uint32_t len) {
    if (len == 0u || yqueue_is_empty(q)) return 0;
    if (len > YQUEUE_SIZE(q)) len = YQUEUE_SIZE(q);

    uint32_t first = q->capacity - q->head;
    if (first > len) first = len;

    if (out) {
        for (uint32_t i = 0; i < first; ++i)
            out[i] = q->buf[q->head + i];
        uint32_t remain = len - first;
        for (uint32_t i = 0; i < remain; ++i)
            out[first + i] = q->buf[i];
    }

    q->head = (q->head + len) % q->capacity;
    return len;
}

int yqueue_peek(const yqueue_t *q, uint32_t index, uint8_t *out) {
    if (index >= YQUEUE_SIZE(q)) return 0;
    uint32_t pos = (q->head + index) % q->capacity;
    if (out) *out = q->buf[pos];
    return 1;
}

uint32_t yqueue_peek_block(const yqueue_t *q, uint32_t index, uint8_t *out, uint32_t len) {
    if (len == 0u || yqueue_is_empty(q)) return 0;
    if (index >= YQUEUE_SIZE(q)) return 0; // 起始超出
    uint32_t remain_data = YQUEUE_SIZE(q) - index;
    if (len > remain_data) len = remain_data; // 只能读剩余的

    uint32_t start = (q->head + index) % q->capacity;
    uint32_t first = q->capacity - start; // 第一段可连续读
    if (first > len) first = len;

    if (out) {
        for (uint32_t i = 0; i < first; ++i)
            out[i] = q->buf[start + i];
        uint32_t rest = len - first;
        for (uint32_t i = 0; i < rest; ++i)
            out[first + i] = q->buf[i];
    }
    return len;
}

int yqueue_find(const yqueue_t *q, uint8_t target) {
    for (uint32_t i = 0; i < YQUEUE_SIZE(q); ++i) {
        uint32_t pos = (q->head + i) % q->capacity;
        if (q->buf[pos] == target) return (int)i;
    }
    return -1;
}

int yqueue_find_seq(const yqueue_t *q, const uint8_t *pattern, uint32_t len) {
    if (len == 0u || len > YQUEUE_SIZE(q)) return -1; // 空模式或模式长度大于现有数据
    // 朴素匹配
    uint32_t last_start = YQUEUE_SIZE(q) - len; // 最后可能起点的相对索引
    for (uint32_t offset = 0; offset <= last_start; ++offset) {
        // 快速检查首字节
        uint32_t pos0 = (q->head + offset) % q->capacity;
        if (q->buf[pos0] != pattern[0]) continue;
        // 比较剩余字节
        uint32_t j = 1;
        for (; j < len; ++j) {
            uint32_t posj = (pos0 + j);
            if (posj >= q->capacity) posj -= q->capacity; // 等价于 %，但避免除法
            if (q->buf[posj] != pattern[j]) break;
        }
        if (j == len) return (int)offset; // 全部匹配
    }
    return -1;
}
