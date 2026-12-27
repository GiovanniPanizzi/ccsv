#include <stdio.h>
#include "../ccsv.h"

int main(void) {
	struct CCSVView csv_view;
	struct CCSVError error = ccsv_load_file("test1.csv", &csv_view);
	if(error.err_code != CCSV_OK) {
			printf("Error.\n");
		return 1;
	}
	for(unsigned int i = 0; i < csv_view.num_cells; i++) {
		printf("%s\n", csv_view.cells[i]);
	}
	ccsv_free_view(&csv_view);
	return 0;
} 
