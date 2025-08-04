#pragma once

#include <inttypes.h>
#include <stdio.h>

#define OK 0
#define ERROR 1
#define DIFFERENT_IMAGES 2
#define error(...) (fprintf(stderr, __VA_ARGS__))
#define BM_LITTLE 0x4D42
#define BM_BIG 0x424d
#define FILE_HEADER_SIZE 14
#define INFO_HEADER_SIZE 40

#pragma pack(push, 1) // Убедимся, что структура выровнена по границе в 1 байт

typedef struct bmp_file_header_s
{
	uint16_t signature; // Сигнатура
	uint32_t file_size; // Размер файла
	uint16_t reserved1; // Резерв
	uint16_t reserved2; // Резерв
	uint32_t offset;    // Смещение до начала данных изображения
} bmp_file_header_t;

typedef struct bmp_info_header_s
{
	uint32_t size;            // Размер заголовка информации об изображении
	int32_t width;            // Ширина изображения
	int32_t height;           // Высота изображения
	uint16_t planes;          // Количество цветовых плоскостей
	uint16_t bit_count;       // Глубина цвета
	uint32_t compression;     // Метод сжатия
	uint32_t image_size;      // Размер данных изображения
	int32_t x_pels_per_meter; // Горизонтальное разрешение
	int32_t y_pels_per_meter; // Вертикальное разрешение
	uint32_t clr_used;        // Используемые цвета
	uint32_t clr_important;   // Важные цвета
} bmp_info_header_t;

#pragma pack(pop)

uint8_t *bmp_read(char *file, bmp_file_header_t *file_header, bmp_info_header_t *info_header);

int bmp_write(char *file,
              bmp_file_header_t *file_header,
              bmp_info_header_t *info_header,
              uint8_t *bmp_data,
              size_t bmp_data_size);

void bmp_flip(bmp_info_header_t *info_header, uint8_t *pixel_data);

int bmp_parsing_args(int argc, char **argv);

void bmp_free(bmp_file_header_t *file_header, bmp_info_header_t *info_header, uint8_t *bmp_data);
