#ifndef EBASIC_H
#define EBASIC_H

#include <stdio.h>

#define EB_NUM_TYPE 1
#define EB_STR_TYPE 2

/* CUSTOM TYPES */

typedef struct {
	char tag;
	union {
		int num;
		char str[128];
	} val;
} eb_Value_t;

/* HELPER FUNCTIONS */

int eb_ctod(char c);

/* PARSER FUNCTIONS */

size_t eb_parse_int(char* src, size_t srclen, int* var);

size_t eb_parse_dir(char* src, size_t srclen, char* dir);

size_t eb_parse_args(char* src, size_t srclen, eb_Value_t *args);

/* LOADER FUNCTIONS */

size_t eb_readline(char* src, size_t srclen, char* line);

void eb_loadsrc(char* src, size_t len);

#endif /* EBASIC_H */
#ifdef EBASIC_IMPL

/* HELPER FUNCTIONS */

int eb_ctod(char c) {
    if ((c > 47) && (c < 58)) {
        return c - 48;
    }
    return -1;
}

char eb_ctol(char c) {
    if ((c > 64) && (c < 91)) {
        return c - 48;
    }
    return -1;
}

/* PARSER FUNCTIONS */

size_t eb_parse_int(char* src, size_t srclen, int* var) {
    size_t symread = 0;
    int digitcount = 0;
    int result = 0;
    while ((symread < srclen) && (src[symread] != '\0')) {
		if (symread >= 8) { break; }
        int digit = eb_ctod(src[symread]);
        // printf("%d %d\n", digit, symread);
        if (digit != -1) {
            result = result * 10 + digit;
        }
        else if (digitcount > 0) {
            break;
        }
        symread++;
    }
    
    *var = result;
    return symread;
}

size_t eb_parse_dir(char* src, size_t srclen, char* dir) {
    size_t symread = 0;
    int charcount = 0;
    char chars[16];
    while ((symread < srclen) && (src[symread] != '\0')) {
		if (symread >= 16) { break; }
        char ch = src[symread];
        // printf("%d %d\n", digit, symread);
        if (ch != ' ') {
            chars[charcount++] = ch;
        }
        else if (charcount > 0) {
            break;
        }
        symread++;
    }
    
    for (int i = 0; i < charcount; i++) {
        *dir++ = chars[i];
    }
    
    return symread;
}

size_t eb_parse_str(char* src, size_t srclen, char* str) {
    size_t symread = 0;
    int charcount = 0;
    char chars[128];
	
	while ((symread < srclen) && (src[symread] != '\0')) {
		if (src[symread++] == '"') { break; }
    }
	
    while ((symread < srclen) && (src[symread] != '\0')) {
		if (symread >= 16) { break; }
        char ch = src[symread];
        // printf("%d %d\n", digit, symread);
		if (ch == '"') { symread++; break; }
        chars[charcount++] = ch;
        symread++;
    }
    
    for (int i = 0; i < charcount; i++) {
        *str++ = chars[i];
    }
    
    return symread;
}

size_t eb_parse_value(char* src, size_t srclen, eb_Value_t *value) {
    size_t symread = 0;
	
    while ((symread < srclen) && (src[symread] != '\0')) {
        char ch = src[symread];
		if (ch == '"') { symread += eb_parse_str(src + symread, srclen - symread, value->val.str); value->tag = EB_STR_TYPE; break; }
		if (eb_ctod(ch) != -1) { symread += eb_parse_int(src + symread, srclen - symread, &(value->val.num)); value->tag = EB_NUM_TYPE; break; }
		if (ch == '-') { symread++; symread += eb_parse_int(src + symread, srclen - symread, &(value->val.num)); value->tag = EB_NUM_TYPE; value->val.num = value->val.num * -1; break; }
		if (eb_ctol(ch) != -1) {
			char sub_dir[16];
			eb_Value_t sub_args[8];
			symread += eb_parse_dir(src + symread, srclen - symread, sub_dir);
			symread += eb_parse_args(src + symread, srclen - symread, sub_args);
			// get func from table here
		}
		if (ch == '$') {
			char sub_dir[16];
			symread++;
			symread += eb_parse_dir(src + symread, srclen - symread, sub_dir);
			// get var from table here
		}
		if (src[symread] == '(') {
			
		}
        symread++;
    }
    
    return symread;
}

size_t eb_parse_args(char* src, size_t srclen, eb_Value_t *args) {
    size_t symread = 0;
    int argcount = 0;
	
	while ((symread < srclen) && (src[symread] != '\0')) {
		if (src[symread++] == '(') { break; }
    }
	
    while ((symread < srclen) && (src[symread] != '\0')) {
        char ch = src[symread];
		if (ch == ')') { break; }
		if (ch == ',') { symread++; continue; }
        // printf("%d %d\n", digit, symread);
        if (ch == ' ') { symread++; continue; }
		else {
			eb_Value_t value;
			eb_parse_value(src + symread, srclen - symread, &value);
			args[argcount++] = value;
		}
        symread++;
    }
    
    return symread;
}

/* LOADER FUNCTIONS */

size_t eb_readline(char* src, size_t srclen, char* line) {
    size_t symread = 0;
    while ((symread < srclen) && (src[symread] != '\n') && (src[symread] != '\0')) {
		if (src[symread] == '\r') { break; } // fucking CRLF
        line[symread] = src[symread];
        symread++;
    }
    line[symread] = '\0';
	
    if (symread < srclen && (src[symread] == '\n' || src[symread] == '\0')) { symread++; }
    return symread;
}

void eb_loadsrc(char* src, size_t len) {
	size_t srcptr = 0;
    
    while (srcptr < len) {
		char buf[256];
        srcptr += eb_readline(src + srcptr, len - srcptr, buf);
        printf("%s %lld %lld\n", buf, srcptr, len);
    }
}

#undef EBASIC_IMPL
#endif /* EBASIC_IMPL */