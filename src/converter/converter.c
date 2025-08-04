#include "../bmp/bmp.h"
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// константы для возврата из различных функций
#define ERROR 1
#define OK 0
// макрос для удобного вывода в стандартный поток вывода ошибок
#define error(...) (fprintf(stderr, __VA_ARGS__))

int main(int argc, char **argv)
{
	// парсинг аргументов командной строки
	if (bmp_parsing_args(argc, argv)) {
		return ERROR;
	}

	// выделение памяти под данные изображения
	bmp_file_header_t *file_header = malloc(FILE_HEADER_SIZE);
	if (!file_header) {
		error("Cannot allocate memory for bmp_file_header\n");
		return ERROR;
	}

	bmp_info_header_t *info_header = malloc(INFO_HEADER_SIZE);
	if (!info_header) {
		error("Cannot allocate memory for bmp_info_header\n");
		free(file_header);
		return ERROR;
	}

	// чтение таблицы цветов и пикселей в массив байтов
	uint8_t *bmp_data = bmp_read(argv[1], file_header, info_header);
	if (!bmp_data) {
		free(file_header);
		free(info_header);
		return ERROR;
	}
	// инвертирование 8-битного изображения
	if (info_header->bit_count == 8) {
		size_t clr_table_size = file_header->offset - FILE_HEADER_SIZE - INFO_HEADER_SIZE;
		for (size_t i = 0; i < clr_table_size; ++i) {
			if (i % 4 != 3) {
				bmp_data[i] = ~bmp_data[i];
			}
		}
		if (bmp_write(argv[2],
		              file_header,
		              info_header,
		              bmp_data,
		              file_header->file_size - FILE_HEADER_SIZE - INFO_HEADER_SIZE)) {
			bmp_free(file_header, info_header, bmp_data);
			return ERROR;
		}
		bmp_free(file_header, info_header, bmp_data);
		return OK;
	}

	// инвертирование 24-битного изображения
	uint16_t clr_table_size = file_header->offset - FILE_HEADER_SIZE - INFO_HEADER_SIZE;
	uint8_t padding = (3 * info_header->width) % 4 == 0 ? 0 : (4 - 3 * info_header->width % 4);
	uint32_t strlen = 3 * info_header->width + padding;
	uint64_t pixel_data_size = abs(info_header->height) * (3 * info_header->width + padding);
	size_t bmp_data_size = clr_table_size + pixel_data_size;
	for (size_t i = file_header->offset - FILE_HEADER_SIZE - INFO_HEADER_SIZE; i < bmp_data_size; ++i) {
		if ((i - clr_table_size) % strlen < (size_t)info_header->width * 3) {
			bmp_data[i] = ~bmp_data[i];
		}
	}
	if (bmp_write(
		  argv[2], file_header, info_header, bmp_data, file_header->file_size - FILE_HEADER_SIZE - INFO_HEADER_SIZE)) {
		bmp_free(file_header, info_header, bmp_data);
		return ERROR;
	}
	bmp_free(file_header, info_header, bmp_data);
	return OK;
}
