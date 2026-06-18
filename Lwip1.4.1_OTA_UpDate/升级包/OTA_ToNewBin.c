#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* CRC16-Modbus 小端 */
uint16_t crc16_modbus(const uint8_t* data, uint32_t len) {
    uint16_t crc = 0xFFFF;
    for (uint32_t i = 0; i < len; ++i) {
        crc ^= data[i];
        for (uint8_t j = 0; j < 8; ++j) {
            if (crc & 1)
                crc = (crc >> 1) ^ 0xA001;  // Modbus 多项式
            else
                crc >>= 1;
        }
    }
    return crc;
}

int main(int argc, char* argv[]) {
    if (argc != 4) {
        printf("用法: %s input.bin output.bin block_size\n", argv[0]);
        return 1;
    }

    const char* input_path = argv[1];
    const char* output_path = argv[2];
    int block_size = atoi(argv[3]);
    if (block_size <= 0 || block_size > 1024*1024) {
        printf("非法的 block_size: %d\n", block_size);
        return 1;
    }

    FILE* fin = fopen(input_path, "rb");
    if (!fin) {
        perror("打开输入文件失败");
        return 1;
    }

    FILE* fout = fopen(output_path, "wb");
    if (!fout) {
        perror("创建输出文件失败");
        fclose(fin);
        return 1;
    }

    uint8_t* buffer = (uint8_t*)malloc(block_size);
    if (!buffer) {
        perror("内存分配失败");
        fclose(fin);
        fclose(fout);
        return 1;
    }

    size_t bytes_read;
    while ((bytes_read = fread(buffer, 1, block_size, fin)) > 0) {
        // 不足部分填充 0xFF
        if (bytes_read < block_size) {
            memset(buffer + bytes_read, 0xFF, block_size - bytes_read);
            bytes_read = block_size;
        }

        // 写入原始数据块
        fwrite(buffer, 1, block_size, fout);

        // 计算 CRC16
        uint16_t crc = crc16_modbus(buffer, block_size);
        uint8_t crc_le[2] = { crc & 0xFF, (crc >> 8) & 0xFF };  // 小端格式
        fwrite(crc_le, 1, 2, fout);
    }

    free(buffer);
    fclose(fin);
    fclose(fout);

    printf("处理完成，输出写入：%s\n", output_path);
    return 0;
}
