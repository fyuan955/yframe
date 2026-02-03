#ifndef _YPLOT_H_
#define _YPLOT_H_

#include <stdint.h>
#include "yqueue.h"

//使用方法
//初始化部署
//1. 定义两个数组  receive_frame_buf 和 rx_buf
//2. 创建 yplot_config_t 结构体,设置参数
//3. 调用 yplot_init 进行初始化
//4. 在 串口中断 或者其他接收数据的地方 调用 yplot_rx_bytes 缓存数据

//解析数据
//1. 在主函数的while(1)或其他周期运行的函数中 调用 yplot_handler 解析数据, 并触发回调 yplot_config_t的freceive


//发送波形
//1. 调用 yplot_plotname 设置波形名称, 需要是以 \0 结束的字符串
//2. 调用 yplot_plot 发送数据

//打印信息
//yplot_debug yplot_info  yplot_warning 需要是以 \0 结束的字符串
//yplot_hex



typedef struct 
{
    uint16_t receive_frame_size; //上位机下发的一帧指令中, 数据字段的最大长度. 比如可能下发的最长的指令是 "hello world", 那么这个值就是11. (最好设置为 > 256)
    uint8_t *receive_frame_buf; // 接收指令的缓冲区, 由外部分配, 内存大小 = receive_frame_size.(byte)

    uint16_t rx_size; // 环形队列的容量, 由外部分配, 大小至少为 receive_frame_size * 2.
    uint8_t *rx_buf; // 环形队列的缓冲区, 由外部分配, 内存大小 = rx_size. (byte)
    //函数指针
    void (*fwrite)(uint8_t *data,uint32_t len);  // 发送波形数据
    void (*freceive)(uint8_t id, uint8_t *data, uint16_t len); // 接收上位机下发的指令
}yplot_config_t;

enum{
    YPLOT_ID_PLOTNAME = 0x01, ///< 向上位机发送plot的name
    YPLOT_ID_PLOT = 0x02, ///< 向上位机发送plot数据
    YPLOT_ID_INFO = 0x03, ///< 向上位机发送info信息
    YPLOT_ID_DEBUG = 0x04, ///< 向上位机发送debug信息
    YPLOT_ID_WARNING = 0x05, ///< 向上位机发送warning信息

    YPLOT_ID_SENDCMD = 0x10, /// < 接收上位机下发的命令
};


//在串口初始化之后立即调用该函数进行初始化
void yplot_init(yplot_config_t *config);

//在主函数中周期调用该函数
//该函数用于解析缓存中的接收到的数据
void yplot_handler(void);

//在串口中断或dma中断中调用该函数缓存接收
void yplot_rx_bytes(uint8_t *data, uint16_t len); // 接收

//下面为发送数据的函数
//如果 yplot_config_t 中传递的 write函数不支持 在中断和主函数中同时使用(即没有做冲突处理)
//则不能在中断和主函数中同时使用下面函数(比如 yplot_info 和 yplot_plotname这样的不同名函数也不行,因为底层都调用wirte函数)
void yplot_plot(float *data, uint16_t plot_nums); //len = 数据个数
void yplot_plotname(char* name); //以 , 间隔的字符串 name1,name2,name3,...
void yplot_info(char *msg);
void yplot_debug(char *msg);
void yplot_warning(char *msg);
void yplot_hex(uint8_t *data, uint16_t bytes);





#endif // _YPLOT_H_
