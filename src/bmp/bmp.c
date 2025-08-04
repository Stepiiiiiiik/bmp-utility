#include "bmp.h"
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// функция чтения изображения, возвращает массив таблицы цветов и пикселей
uint8_t *bmp_read(char *file, bmp_file_header_t *file_header, bmp_info_header_t *info_header)
{
	FILE *bmp_file = fopen(file, "rb");
	// обработка всевозможных ошибок
	if (!bmp_file) {
		error("Cannot open BMP file\n");
		uint8_t *bmp_data = NULL;
		return bmp_data;
	}

	if (fread(file_header, FILE_HEADER_SIZE, 1, bmp_file) != 1) {
		error("Cannot read BMP file1\n");
		fclose(bmp_file);
		uint8_t *bmp_data = NULL;
		return bmp_data;
	}

	if (file_header->signature != BM_BIG && file_header->signature != BM_LITTLE) {
		error("Incorrect BMP file signature\n");
		fclose(bmp_file);
		uint8_t *bmp_data = NULL;
		return bmp_data;
	}

	if (fread(info_header, INFO_HEADER_SIZE, 1, bmp_file) != 1) {
		error("Cannot read BMP file2\n");
		fclose(bmp_file);
		uint8_t *bmp_data = NULL;
		return bmp_data;
	}

	if (info_header->bit_count != 8 && info_header->bit_count != 24) {
		error("Unsupported format of BMP file\n");
		fclose(bmp_file);
		uint8_t *bmp_data = NULL;
		return bmp_data;
	}

	// считывание 8-битного изображения
	if (info_header->bit_count == 8) {
		uint16_t clr_table_size = file_header->offset - FILE_HEADER_SIZE - INFO_HEADER_SIZE;
		uint8_t padding = info_header->width % 4 == 0 ? 0 : (4 - info_header->width % 4);
		uint64_t pixe_data_size = abs(info_header->height) * (info_header->width + padding);
		size_t read_size = clr_table_size + pixe_data_size;
		if (read_size > file_header->file_size - FILE_HEADER_SIZE - INFO_HEADER_SIZE) {
			error("Incorrect BMP file\n");
			fclose(bmp_file);
			return NULL;
		}
		read_size = file_header->file_size - FILE_HEADER_SIZE - INFO_HEADER_SIZE;

		uint8_t *bmp_data = malloc(read_size);
		if (!bmp_data) {
			error("Cannot allocate memory for pixel data\n");
			fclose(bmp_file);
			return bmp_data;
		}
		if (fread(bmp_data, read_size, 1, bmp_file) != 1) {
			error("Incorrect BMP file\n");
			free(bmp_data);
			fclose(bmp_file);
			bmp_data = NULL;
			return bmp_data;
		}
		// возврат в случае корректного завершения
		fclose(bmp_file);
		return bmp_data;
	}

	// считывание 24-битного изображения
	uint16_t clr_table_size = file_header->offset - FILE_HEADER_SIZE - INFO_HEADER_SIZE;
	uint8_t padding = (3 * info_header->width) % 4 == 0 ? 0 : (4 - 3 * info_header->width % 4);
	uint64_t pixel_data_size = abs(info_header->height) * (3 * info_header->width + padding);
	size_t read_size = clr_table_size + pixel_data_size;
	if (read_size > file_header->file_size - FILE_HEADER_SIZE - INFO_HEADER_SIZE) {
		error("Incorrect BMP file\n");
		fclose(bmp_file);
		return NULL;
	}
	read_size = file_header->file_size - FILE_HEADER_SIZE - INFO_HEADER_SIZE;
	uint8_t *bmp_data = malloc(read_size);
	if (!bmp_data) {
		error("Cannot allocate memory for pixel data\n");
		fclose(bmp_file);
		return bmp_data;
	}
	if (fread(bmp_data, read_size, 1, bmp_file) != 1) {
		error("Incorrect BMP file\n");
		free(bmp_data);
		fclose(bmp_file);
		bmp_data = NULL;
		return bmp_data;
	}

	// возврат в случае корректного завершения
	fclose(bmp_file);
	return bmp_data;
}

// функция записи изображение в указанный файл
int bmp_write(char *file,
              bmp_file_header_t *file_header,
              bmp_info_header_t *info_header,
              uint8_t *bmp_data,
              size_t bmp_data_size)
{
	FILE *bmp_file = fopen(file, "wb");
	// обработка всевозможных ошибок
	if (!bmp_file) {
		error("Cannot open BMP file\n");
		return ERROR;
	}

	if (fwrite(file_header, FILE_HEADER_SIZE, 1, bmp_file) != 1) {
		error("Cannot write into BMP file\n");
		fclose(bmp_file);
		return ERROR;
	}

	if (fwrite(info_header, INFO_HEADER_SIZE, 1, bmp_file) != 1) {
		error("Cannot write into BMP file\n");
		fclose(bmp_file);
		return ERROR;
	}

	if (fwrite(bmp_data, bmp_data_size, 1, bmp_file) != 1) {
		error("Cannot write into BMP file\n");
		fclose(bmp_file);
		return ERROR;
	}

	// возврат в случае корректного завершения
	fclose(bmp_file);
	return OK;
}

/* функция отзеркаливания изображения относительно горизонтальной оси
нужна для сравнение изображение с разным по знакуполем heigth */
void bmp_flip(bmp_info_header_t *info_header, uint8_t *pixel_data)
{
	uint8_t padding;
	int32_t width;
	int32_t height = abs(info_header->height);
	if (info_header->bit_count == 8) {
		padding = (info_header->width) % 4 == 0 ? 0 : (4 - info_header->width % 4);
		width = info_header->width + padding;
	} else {
		padding = (3 * info_header->width) % 4 == 0 ? 0 : (4 - 3 * info_header->width % 4);
		width = 3 * info_header->width + padding;
	}

	// "перекидывание" строчек пикселей
	for (int64_t i = 0; i < width * (height / 2); ++i) {
		int32_t str_num = (int32_t)(i / width);
		int32_t column_num = (int32_t)(i % width);
		int32_t new_column_num = (int32_t)column_num;
		int32_t new_strnum = height - str_num - 1;
		// восстанавливаем индекс в массиве, зная новые номера строки и столбца
		int64_t new_index = new_strnum * width + new_column_num;
		uint8_t k = pixel_data[i];
		pixel_data[i] = pixel_data[new_index];
		pixel_data[new_index] = k;
	}
}

/* функция парсинга аргументов командной строки
вынес в библиотеку, так как заточена конкретно под BMP файлы */
int bmp_parsing_args(int argc, char **argv)
{
	if (argc != 3) {
		error("Incorrect comand line arguments\n");
		return ERROR;
	}

	if (strlen(argv[1]) < 5 || strlen(argv[2]) < 5) {
		error("Incorrect comand line arguments\n");
		return ERROR;
	}

	if (strcmp(&argv[1][strlen(argv[1]) - 4], ".bmp") != 0 || strcmp(&argv[2][strlen(argv[2]) - 4], ".bmp") != 0) {
		error("Incorrect comand line arguments\n");
		return ERROR;
	}

	return OK;
}

// функция освобождения памяти из_под всех данных BMP изображения
void bmp_free(bmp_file_header_t *file_header, bmp_info_header_t *info_header, uint8_t *bmp_data)
{
	free(file_header);
	free(info_header);
	free(bmp_data);
}
