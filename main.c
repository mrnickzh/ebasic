#include <stdio.h>
#include <stdlib.h>

#define EBASIC_IMPL
// #define NL_DEBUG
#include "ebasic.h"

size_t read_file(char *file, char **data) {
	FILE *fp;
	char *i_buff;
	size_t fsize;
	
	fp = fopen(file, "rb");
	if (fp == NULL) { printf("cant open file %s\n", file); return 0; }
	
	fseek(fp, 0, SEEK_END);
	fsize = (size_t)ftell(fp);
	fseek(fp, 0, SEEK_SET);
	
	i_buff = malloc(fsize);
	
	if(i_buff == NULL) { return 0; }
	
	if (fread(i_buff, sizeof(char), fsize, fp) != fsize) { return 0; }
	
	*data = i_buff;
	return fsize;
}

eb_Value_t print(eb_Value_t* args) {
	for (int i = 0; i < 8; i++) {
		if (args[i].tag == EB_VOID_TYPE) {
			break;
		}
		if (args[i].tag == EB_STR_TYPE) {
			printf("%s", args[i].val.str);
		}
		if (args[i].tag == EB_NUM_TYPE) {
			printf("%d", args[i].val.num);
		}
	}
	
	printf("\n");
	
	eb_Value_t retval = {EB_VOID_TYPE, {0}};
	return retval;
}

eb_Value_t poow(eb_Value_t* args) {
	int left = args[0].val.num;
	int right = args[1].val.num;
	
	int res = left;
	
	for (int i = 1; i < right; i++) {
		res *= left;
	}
	
	eb_Value_t retval = {EB_NUM_TYPE, {res}};
	return retval;
}

int main() {
	char *bassrc;
	size_t binsize;
	
	eb_add_proc("PRINT", &print);
	eb_add_proc("POW", &poow);
	
	eb_Value_t val = {EB_NUM_TYPE, {100}};
	eb_add_var("X", val);
	
	binsize = read_file("test.bas", &bassrc);
	eb_loadsrc(bassrc, binsize);
	eb_exec();
}