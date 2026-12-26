#include <stdio.h>
#include "../ccsv.h"

int main(void) {
	struct CSVView csv_view = get_csv_view("test1.csv");
	if(csv_view.error.err_code != CSV_OK) {
			printf("Error.\n");
		return 1;
	}
	for(unsigned int i = 0; i < csv_view.num_cells; i++) {
		printf("%s\n", csv_view.cells[i]);
	}
	destroy_csv_view(&csv_view);
	return 0;
} 
