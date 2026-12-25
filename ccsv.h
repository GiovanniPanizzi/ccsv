#ifndef CCSV_H
#define CCSV_H

/* A simple, small parser for csv */
#include <stdio.h>
#include <stdlib.h>

#define SEPARATOR ','

/* This struct represents a csv file 
 * contained in a single buffer string, with all
 * the parameters usefull for future allocations */
struct FileInfo {
	char *buffer;
	unsigned int buffer_length;
	bool is_valid;
	unsigned int cells_count;
	unsigned int valid_bytes_count;
	unsigned int rows;
	unsigned int cols;
};

/* This function gets a struct FileInfo 
 * described above, and it finds out if 
 * the csv file is correct, counts the number
 * of columns, rows, cells and bytes which 
 * are going to be in the final string */
static void parse_csv(struct FileInfo *file_info) {
	enum STATE {
		BASE,
		QTMRKS
	};
	enum STATE curr_state = BASE;
	unsigned int row_length = 0;
	for(unsigned int i = 0; i < file_info->buffer_length; i++) {
		switch(curr_state) {
			case BASE: 
				if(file_info->buffer[i] == '"') {
					if(row_length > 0 && file_info->buffer[i - 1] != SEPARATOR) {
						printf("\" are not immediatly after the separator.\n");
						file_info->is_valid = 0;
						return;
					} else {
						curr_state = QTMRKS;
						break;
					}
				}
				if(file_info->buffer[i] == SEPARATOR) {
					row_length++;
					file_info->cells_count++;
					file_info->valid_bytes_count++;
					break;
				}
				if(file_info->buffer[i] == '\r') {
					break;
				}
				if(file_info->buffer[i] == '\n') {
					row_length++;
					file_info->cells_count++;
					file_info->valid_bytes_count++;
					if(file_info->cols == 0) file_info->cols = row_length;
					else if(file_info->cols != row_length) {
						file_info->is_valid = 0;
						printf("There is not the same amount of cells per row: %d vs %d\n", (int)file_info->cols, (int)row_length);
						return;
					}
					file_info->rows++;
					row_length = 0;
				}
				if(file_info->buffer[i] == '\0') {
					if(i != (file_info->buffer_length - 1)) {
						file_info->is_valid = 0;
						printf("NULL terminator before end of the file.\n");
						return;
					}
					if(file_info->buffer[i - 1] != '\n') {
						row_length++;
						file_info->cells_count++;
						if(file_info->cols == 0) file_info->cols = row_length;
						else if(file_info->cols != row_length) {
							file_info->is_valid = 0;
							printf("There is not the same amount of cells per row.\n");
							return;
						}
						file_info->rows++;
					}
					return;
				}
				file_info->valid_bytes_count++;
				break;
			case QTMRKS:
				if(file_info->buffer[i] == '"') {
					if(file_info->buffer[i + 1] == '"') {
						file_info->valid_bytes_count++;
						i++;
						break;
					}
					if(file_info->buffer[i + 1] == SEPARATOR || file_info->buffer[i + 1] == '\n' || file_info->buffer[i + 1] == '\0') {
						curr_state = BASE;
						break;
					}
					if(file_info->buffer[i + 1] == '\r' && file_info->buffer[i + 2] == '\n') {
						curr_state = BASE;
						break;
					}
					printf("String which started with \" doesn't end with \".\n");
					file_info->is_valid = 0;
					return;
				}
				if(file_info->buffer[i] == '\0') {
					file_info->is_valid = 0;
					printf("There is a NULL terminator inside QTMRKS.\n");
					return;
				}
				file_info->valid_bytes_count++;
				break;
		}
	}
}

/* This file gets a buffer of a csv file, and populates 
 * a readonly buffer which correctly represents the cells of the 
 * original file. It also maps all the starts of the cells
 * in **ptrs */
static void fill_readonly_buffer(char *rbuffer, char *buffer, char **ptrs) {
	enum STATE {
		BASE,
		QTMRKS
	};
	enum STATE curr_state = BASE;
	
	unsigned int j =0, k = 0;
	ptrs[k++] = &rbuffer[0];
	for(unsigned int i = 0; buffer[i] != '\0'; i++) {
		switch(curr_state) {
			case BASE:
				if(buffer[i] == SEPARATOR || buffer[i] == '\n') {
					rbuffer[j] = '\0';
					if(buffer[i + 1] != '\0')
						ptrs[k++] = &(rbuffer[++j]);
					break;
				}
				if(buffer[i] == '"') {
					curr_state = QTMRKS;
					break;
				}
				if(buffer[i] == '\r') break;
				
				rbuffer[j++] = buffer[i];
				break;
			case QTMRKS:
				if(buffer[i] == '"') {
					if(buffer[i + 1] == '"') {
						rbuffer[j++] = '"';
						i++;
						break;
					} else {
						curr_state = BASE;
						break;
					}
				}
				rbuffer[j++] = buffer[i];
				break;
		}	
	}
}

struct CSVView {
	char *buffer;
	size_t buffer_length;
	char **cells;
	size_t num_cells;
	size_t cols;
	size_t rows;
	bool valid;
};

void destroy_csv_view(struct CSVView *csv_view) {
	if(!csv_view) return;
	free(csv_view->buffer);
	free(csv_view->cells);
}

struct CSVView get_csv_view(char *path) {
	struct CSVView csv_view;
	csv_view.valid = 0;
	FILE *file = fopen(path, "rb");
	if(file == NULL) {
		perror("Error opening file.\n");
		return csv_view;
	}
	
	/* copy the whole file into a
	 * single string */
	fseek(file, 0, SEEK_END);	
	long length = ftell(file);
	if(length <= 0) {
		fclose(file);
		printf("File is empty.\n");
		return csv_view;
	}
	rewind(file);
	
	char *buffer = malloc(length + 1);
	if(buffer == NULL) {
		fclose(file);
		printf("Error allocating.\n");
		free(buffer);
		return csv_view;
	}
	if(fread(buffer, 1, length, file) != (size_t)length) {
		fclose(file);
		printf("Error reading file.\n");
		free(buffer);
		return csv_view;
	}
	buffer[length] = '\0';
	fclose(file);
	
	/* Parse the buffer to count 
	 * everything needed to then
	 * make a single allocation */
	struct FileInfo file_info;
	file_info.buffer = buffer;
	file_info.buffer_length = length;
	file_info.is_valid = 1;
	file_info.cells_count = file_info.valid_bytes_count = file_info.rows = file_info.cols = 0;
	
	parse_csv(&file_info);	
	if(!file_info.is_valid) {
		printf("File is not valid.\n");
		free(buffer);
		return csv_view;
	}
	
	/* Create a new buffer containing a string with every cell 
	 * separated by '\0' and a char** which maps every cell */
	char *new_buffer = malloc(file_info.valid_bytes_count);
	char **cells = malloc(sizeof(char*) * file_info.cells_count);
	fill_readonly_buffer(new_buffer, buffer, cells);
	free(buffer);	
	// populate csv_view
	csv_view.buffer = new_buffer;
	csv_view.cells = cells;
	csv_view.buffer_length = file_info.buffer_length;
	csv_view.num_cells = file_info.cells_count;
	csv_view.cols = file_info.cols;
	csv_view.rows = file_info.rows;
	csv_view.valid = 1;

	return csv_view;
}
#endif
