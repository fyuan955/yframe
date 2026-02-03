#include "yplot.h"

#define YPLOT_FRAME_HEAD 0xAA





yplot_config_t g_config;
yqueue_t g_queue;


static void parse_command(void (*receive_cb)(uint8_t id, uint8_t *data, uint16_t len))
{
    // 帧格式: [HEAD=0xAA][ID][LEN_L][LEN_H][DATA0..DATA(LEN-1)]
    while (yqueue_size(&g_queue) >= 4) {
        uint8_t head;
        yqueue_peek(&g_queue, 0, &head);
        if (head != YPLOT_FRAME_HEAD) {
            // 丢弃一个字节继续
            yqueue_pop_byte(&g_queue, &head);
            continue;
        }

        // 读取长度（索引2开始的2字节，低字节在前）
        uint8_t len_bytes[2];
        if (yqueue_peek_block(&g_queue, 2, len_bytes, 2) != 2) {
            // 数据不足，等待更多
            break;
        }
        uint16_t len = (uint16_t)(len_bytes[0] | ((uint16_t)len_bytes[1] << 8));

        // 判断整帧是否已经到齐
        if (yqueue_size(&g_queue) < (uint32_t)len + 4u) {
            // 未完整，退出等待后续数据
            break;
        }

        // 弹出帧头、ID、长度2字节
        uint8_t discard;
        yqueue_pop_byte(&g_queue, &discard); // HEAD
        uint8_t id = 0;
        yqueue_pop_byte(&g_queue, &id);      // ID
        yqueue_pop_byte(&g_queue, &discard); // LEN_L
        yqueue_pop_byte(&g_queue, &discard); // LEN_H

        // 长度合法性检查
        if (len == 0) {
            // 空帧，直接跳过
            continue;
        }
        if (len > g_config.receive_frame_size) {
            // 超出缓冲区，丢弃该帧数据
            uint32_t to_drop = len;
            while (to_drop) {
                uint32_t chunk = (to_drop > 32u) ? 32u : to_drop;
                uint8_t tmp[32];
                yqueue_pop(&g_queue, tmp, chunk);
                to_drop -= chunk;
            }
            continue;
        }

        // 读取数据到用户提供的帧缓冲区
        if (yqueue_pop(&g_queue, g_config.receive_frame_buf, len) != len) {
            // 理论上不会发生（前面已判定长度足够），若发生则退出
            break;
        }

        // 调用回调
        if (receive_cb) {
            receive_cb(id, g_config.receive_frame_buf, len);
        }
    }
}


static void send(uint8_t id, uint8_t *data, uint16_t len)
{
    if (len == 0) return;
    // 计算总长度
    uint8_t header[4];
    header[0] = YPLOT_FRAME_HEAD; // 帧头
    header[1] = id;               // ID
    header[2] = (uint8_t)(len & 0xFF);         // LEN_L
    header[3] = (uint8_t)((len >> 8) & 0xFF);  // LEN_H

    // 发送头部
    g_config.fwrite(header, 4);

    // 发送数据
    g_config.fwrite(data, len);
}

void yplot_init(yplot_config_t *config)
{
    g_config.fwrite = config->fwrite;
    g_config.receive_frame_size = config->receive_frame_size;
    g_config.receive_frame_buf = config->receive_frame_buf;
    g_config.freceive = config->freceive;

    g_queue.buf = config->rx_buf;
    g_queue.capacity = config->rx_size;
    g_queue.head = 0;
    g_queue.tail = 0;
}



void yplot_handler()
{
    parse_command(g_config.freceive);
}

void yplot_rx_bytes(uint8_t *data, uint16_t len)
{
    if (data == NULL || len == 0) return;
    yqueue_push(&g_queue, data, len);
}

void yplot_plot(float *data, uint16_t plot_nums)
{
    if (data == NULL || plot_nums == 0) return;
    send(YPLOT_ID_PLOT, (uint8_t *)data, (uint16_t)(plot_nums * sizeof(float)));
}

void yplot_plotname(char *name)
{
    if (name == NULL) return;
    uint16_t len = 0;
    while (name[len] != '\0') len++;
    if (len == 0) return;
    send(YPLOT_ID_PLOTNAME, (uint8_t *)name, len);
}

void yplot_info(char *msg)
{
    if (msg == NULL) return;
    uint16_t len = 0;
    while (msg[len] != '\0') len++;
    if (len == 0) return;
    send(YPLOT_ID_INFO, (uint8_t *)msg, len);
}

void yplot_debug(char *msg)
{
    if (msg == NULL) return;
    uint16_t len = 0;
    while (msg[len] != '\0') len++;
    if (len == 0) return;
    send(YPLOT_ID_DEBUG, (uint8_t *)msg, len);
}

void yplot_warning(char *msg)
{
    if (msg == NULL) return;
    uint16_t len = 0;
    while (msg[len] != '\0') len++;
    if (len == 0) return;
    send(YPLOT_ID_WARNING, (uint8_t *)msg, len);
}

void yplot_hex(uint8_t *data, uint16_t bytes)
{
    if (data == NULL || bytes == 0) return;
    send(YPLOT_ID_DEBUG, data, bytes);
}
