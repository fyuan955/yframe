#ifndef _YQUEUE_H_
#define _YQUEUE_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stddef.h>

/* 简单环形队列（无锁） */
typedef struct {
    uint8_t  *buf;
    uint32_t  capacity;
    volatile  uint32_t  head;
    volatile  uint32_t  tail;
} yqueue_t;

/* 初始化：buffer 外部分配；capacity > 0 */
void     yqueue_init(yqueue_t *q, uint8_t *buffer, uint32_t capacity);
void     yqueue_reset(yqueue_t *q);

/* 状态查询 */
uint32_t yqueue_size(const yqueue_t *q);
uint32_t yqueue_capacity(const yqueue_t *q);
int      yqueue_is_empty(const yqueue_t *q);
int      yqueue_is_full(const yqueue_t *q);

/* 入队（单字节 / 多字节） */
int      yqueue_push_byte(yqueue_t *q, uint8_t b);
uint32_t yqueue_push(yqueue_t *q, const uint8_t *data, uint32_t len);

/* 出队（单字节 / 多字节） */
int      yqueue_pop_byte(yqueue_t *q, uint8_t *out);
uint32_t yqueue_pop(yqueue_t *q, uint8_t *out, uint32_t len);

/* 预览 */
int      yqueue_peek(const yqueue_t *q, uint32_t index, uint8_t *out);
uint32_t yqueue_peek_block(const yqueue_t *q, uint32_t index, uint8_t *out, uint32_t len); // 从相对head的index开始预读
/*  查找 */
int      yqueue_find(const yqueue_t *q, uint8_t target);
int      yqueue_find_seq(const yqueue_t *q, const uint8_t *pattern, uint32_t len); // 查找连续字节序列，找到返回相对head的index，未找到返回-1

#ifdef __cplusplus
}
#endif

#endif // _YQUEUE_H_

