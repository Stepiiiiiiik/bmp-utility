#include "../bmp/bmp.h"
#include <inttypes.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv)
{
	// парсинг аргументов командной строки
	if (bmp_parsing_args(argc, argv)) {
		return ERROR;
	}

	// выделение памяти под различные структуры
	bmp_file_header_t *file_header_1 = malloc(FILE_HEADER_SIZE);
	if (!file_header_1) {
		error("Cannot allocate memory for bmp_file_header_1\n");
		return ERROR;
	}

	bmp_file_header_t *file_header_2 = malloc(FILE_HEADER_SIZE);
	if (!file_header_2) {
		error("Cannot allocate memory for bmp_file_header_2\n");
		free(file_header_1);
		return ERROR;
	}

	bmp_info_header_t *info_header_1 = malloc(INFO_HEADER_SIZE);
	if (!info_header_1) {
		error("Cannot allocate memory for bmp_info_header_1\n");
		free(file_header_1);
		free(file_header_2);
		return ERROR;
	}

	bmp_info_header_t *info_header_2 = malloc(INFO_HEADER_SIZE);
	if (!info_header_2) {
		error("Cannot allocate memory for bmp_info_header_2\n");
		free(file_header_1);
		free(file_header_2);
		free(info_header_1);
		return ERROR;
	}

	// чтение первого изображения
	uint8_t *bmp_data_1 = bmp_read(argv[1], file_header_1, info_header_1);
	if (!bmp_data_1) {
		free(file_header_1);
		free(file_header_2);
		free(info_header_1);
		free(info_header_2);
		return ERROR;
	}

	// чтение второго изображения
	uint8_t *bmp_data_2 = bmp_read(argv[2], file_header_2, info_header_2);
	if (!bmp_data_2) {
		bmp_free(file_header_1, info_header_1, bmp_data_1);
		free(file_header_2);
		free(info_header_2);
		return ERROR;
	}

	// проверки изображений на возможность сравнения
	if (info_header_1->bit_count != info_header_2->bit_count) {
		error("Different color depth\n");
		bmp_free(file_header_1, info_header_1, bmp_data_1);
		bmp_free(file_header_2, info_header_2, bmp_data_2);
		return ERROR;
	}

	if ((info_header_1->width != info_header_2->width) || abs(info_header_1->height) != abs(info_header_2->height)) {
		error("Different pictures size\n");
		bmp_free(file_header_1, info_header_1, bmp_data_1);
		bmp_free(file_header_2, info_header_2, bmp_data_2);
		return ERROR;
	}

	// переворот изображения с отрицательной высотой в случае равенства высот по модулю
	if (info_header_1->height == -info_header_2->height) {
		if (info_header_1->height < 0) {
			bmp_flip(info_header_1, &bmp_data_1[file_header_1->offset - FILE_HEADER_SIZE - INFO_HEADER_SIZE]);
		} else {
			bmp_flip(info_header_2, &bmp_data_2[file_header_2->offset - FILE_HEADER_SIZE - INFO_HEADER_SIZE]);
		}
	}

	// сравнение 8-битных изображений
	if (info_header_1->bit_count == 8) {
		uint32_t clr_table_size = file_header_1->offset - FILE_HEADER_SIZE - INFO_HEADER_SIZE;
		size_t start_index = file_header_1->offset - FILE_HEADER_SIZE - INFO_HEADER_SIZE;
		uint8_t padding = (info_header_1->width) % 4 == 0 ? 0 : (4 - info_header_1->width % 4);
		size_t stop_index = (info_header_1->width + padding) * abs(info_header_1->height);
		int64_t diff_count = 0;
		uint8_t is_same = true;
		for (size_t i = start_index; i < stop_index; ++i) {
			if ((i - clr_table_size) % (info_header_1->width + padding) < (size_t)info_header_1->width) {
				is_same = true;
				// сравнение трех  компанент цветов по индексу в таблице цветов
				for (int j = 0; j < 3; ++j) {
					if (bmp_data_1[4 * bmp_data_1[i] + j] != bmp_data_2[4 * bmp_data_2[i] + j]) {
						is_same = false;
						break;
					}
				}
				// вывод в стандартный поток вывода ошибок в случае различия пикселей
				if (!is_same) {
					diff_count++;
					if (diff_count == 1) {
						fprintf(stderr, "Next pixels are different:\n");
					}
					if (diff_count <= 100) {
						fprintf(stderr,
						        "x%-6d y%-6d\n",
						        (int)((i - clr_table_size) % (info_header_1->width + padding)),
						        (int)((i - clr_table_size) / (info_header_1->width + padding)));
					}
				}
			}
		}

		// случай попиксельного равенства
		if (diff_count == 0) {
			fprintf(stdout, "Images are same");
			bmp_free(file_header_1, info_header_1, bmp_data_1);
			bmp_free(file_header_2, info_header_2, bmp_data_2);
			return OK;
		} else {
			// случай неравенства изображений
			bmp_free(file_header_1, info_header_1, bmp_data_1);
			bmp_free(file_header_2, info_header_2, bmp_data_2);
			return DIFFERENT_IMAGES;
		}
	}

	// сравнение 24-битных изображений
	size_t clr_table_size = file_header_1->offset - FILE_HEADER_SIZE - INFO_HEADER_SIZE;
	size_t start_index = file_header_1->offset - FILE_HEADER_SIZE - INFO_HEADER_SIZE;
	uint8_t padding = (3 * info_header_1->width) % 4 == 0 ? 0 : (4 - 3 * info_header_1->width % 4);
	size_t stop_index = (info_header_1->width * 3 + padding) * abs(info_header_1->height);
	size_t diff_count = 0;
	uint8_t is_same = true;
	for (__int128_t i = start_index; i < stop_index; i += 3) {
		if ((i - clr_table_size) % (3 * info_header_1->width + padding) < (3 * info_header_1->width)) {
			is_same = true;
			// сравнение трех цветовых компанент пикселя
			for (int j = 0; j < 3; ++j) {
				if (bmp_data_1[i + j] != bmp_data_2[i + j]) {
					is_same = false;
					break;
				}
			}
			// вывод в стандартный поток вывода ошибок
			if (!is_same) {
				diff_count++;
				if (diff_count == 1) {
					fprintf(stderr, "Next pixels are different:\n");
				}
				if (diff_count <= 100) {
					fprintf(stderr,
					        "x%-6d y%-6d\n",
					        (int)((i - clr_table_size) % (3 * info_header_1->width + padding) / 3),
					        (int)((i - clr_table_size) / (3 * info_header_1->width + padding)));
				}
			}
		} else {
			// пропуск паддингов при сравнении пикселей
			i += padding;
			continue;
		}
	}

	// случай попиксельного равенства изображений
	if (diff_count == 0) {
		fprintf(stdout, "Images are same");
		free(file_header_1);
		free(file_header_2);
		free(info_header_1);
		free(info_header_2);
		free(bmp_data_1);
		free(bmp_data_2);
		return OK;
	} else {
		// случай неравенства изображений
		free(file_header_1);
		free(file_header_2);
		free(info_header_1);
		free(info_header_2);
		free(bmp_data_1);
		free(bmp_data_2);
		return DIFFERENT_IMAGES;
	}
}
