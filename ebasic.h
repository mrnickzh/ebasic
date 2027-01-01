#ifndef EBASIC_H
#define EBASIC_H

#include <stdio.h>
#include <stdlib.h>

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

char eb_ctol(char c);

/* PARSER FUNCTIONS */

size_t eb_parse_int(char* src, size_t srclen, int* var);

size_t eb_parse_dir(char* src, size_t srclen, char* dir);

size_t eb_parse_str(char* src, size_t srclen, char* str);

size_t eb_parse_op(char* src, size_t srclen, char* op);

size_t eb_parse_value(char* src, size_t srclen, eb_Value_t *value);

size_t eb_parse_args(char* src, size_t srclen, eb_Value_t *args);

/* LOADER FUNCTIONS */

size_t eb_readline(char* src, size_t srclen, char* line);

void eb_loadsrc(char* src, size_t len);

#endif /* EBASIC_H */
#ifdef EBASIC_IMPL

/* HELPER FUNCTIONS */

int eb_ctod(char c) {
    if ((c >= '0') && (c <= '9')) {
        return c - 48;
    }
    return -1;
}

char eb_ctol(char c) {
    if ((c >= 'A') && (c <= 'Z')) {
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
			digitcount++;
        }
        else if (digitcount > 0) {
            break;
        }
        symread++;
    }
	
	if (digitcount == 0) {
		/* syntax error */
		printf("syntax error!\n");
		exit(0);
	}
    
    *var = result;
    return symread;
}

size_t eb_parse_dir(char* src, size_t srclen, char* dir) {
    size_t symread = 0;
    int charcount = 0;
    char chars[16];
    while ((symread < srclen) && (src[symread] != '\0')) {
		if (charcount >= 15) { break; }
        char ch = src[symread];
        // printf("%d %d\n", digit, symread);
        if (eb_ctol(ch) != -1) {
            chars[charcount++] = ch;
        }
        else if (charcount > 0) {
            break;
        }
        symread++;
    }
	
	if (charcount == 0) {
		/* syntax error */
		printf("syntax error!\n");
		exit(0);
	}
    
    for (int i = 0; i < charcount; i++) {
        *dir++ = chars[i];
    }
	
	*dir = '\0';
    
    return symread;
}

size_t eb_parse_str(char* src, size_t srclen, char* str) {
    size_t symread = 0;
    int charcount = 0;
	int closed = 0;
    char chars[128];
	
	while ((symread < srclen) && (src[symread] != '\0')) {
		if (src[symread++] == '"') { break; }
    }
	
    while ((symread < srclen) && (src[symread] != '\0')) {
		if (charcount >= 127) { break; }
        char ch = src[symread];
        // printf("%d %d\n", digit, symread);
		if (ch == '"') { symread++; closed = 1; break; }
        chars[charcount++] = ch;
        symread++;
    }
	
	if (!closed) {
		/* syntax error */
		printf("syntax error!\n");
		exit(0);
	}
    
    for (int i = 0; i < charcount; i++) {
        *str++ = chars[i];
    }
	
	*str = '\0';
    
    return symread;
}

size_t eb_parse_op(char* src, size_t srclen, char* op) {
    size_t symread = 0;
    while ((symread < srclen) && (src[symread] != '\0')) {
        char ch = src[symread];
        // printf("%d %d\n", digit, symread);
        if (ch == ' ') { symread++; continue; }
        else if (ch == '+' || ch == '-' || ch == '/' || ch == '*') { *op = ch; symread++; break; }
		else {
			/* syntax error */
			printf("syntax error!\n");
			exit(0);
		}
        symread++;
    }

    return symread;
}

size_t eb_parse_value(char* src, size_t srclen, eb_Value_t *value) {
    size_t symread = 0;
	
    while ((symread < srclen) && (src[symread] != '\0')) {
        char ch = src[symread];
		if (ch == '"') { symread += eb_parse_str(src + symread, srclen - symread, value->val.str); value->tag = EB_STR_TYPE; break; }
		else if (eb_ctod(ch) != -1) { symread += eb_parse_int(src + symread, srclen - symread, &(value->val.num)); value->tag = EB_NUM_TYPE; break; }
		else if (ch == '-') { symread++; symread += eb_parse_int(src + symread, srclen - symread, &(value->val.num)); value->tag = EB_NUM_TYPE; value->val.num = value->val.num * -1; break; }
		else if (eb_ctol(ch) != -1) {
			char sub_dir[16];
			eb_Value_t sub_args[8];
			symread += eb_parse_dir(src + symread, srclen - symread, sub_dir);
			symread += eb_parse_args(src + symread, srclen - symread, sub_args);
			// get func from table here
			break;
		}
		else if (ch == '$') {
			char sub_dir[16];
			symread++;
			symread += eb_parse_dir(src + symread, srclen - symread, sub_dir);
			// get var from table here
			break;
		}
		else if (src[symread] == '(') {
			symread++;
			eb_Value_t left_val;
			eb_Value_t right_val;
			char op;
			symread += eb_parse_value(src + symread, srclen - symread, &left_val);
			symread += eb_parse_op(src + symread, srclen - symread, &op);
			symread += eb_parse_value(src + symread, srclen - symread, &right_val);
			while ((symread < srclen) && (src[symread] != '\0')) {
				if (src[symread++] == ')') {
					// calculate the expression
					switch (op) {
						case '+': {
							value->val.num = left_val.val.num + right_val.val.num;
							value->tag = EB_NUM_TYPE;
							break;
						}
						case '-': {
							value->val.num = left_val.val.num - right_val.val.num;
							value->tag = EB_NUM_TYPE;
							break;
						}
						case '/': {
							value->val.num = left_val.val.num / right_val.val.num;
							value->tag = EB_NUM_TYPE;
							break;
						}
						case '*': {
							value->val.num = left_val.val.num * right_val.val.num;
							value->tag = EB_NUM_TYPE;
							break;
						}
					}
					break;
				}
			}
			break;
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
		if (ch == ')') { symread++; break; }
		else if (ch == ',') { symread++; continue; }
        // printf("%d %d\n", digit, symread);
		else if (ch == ' ') { symread++; continue; }
		else {
			eb_Value_t value;
			symread += eb_parse_value(src + symread, srclen - symread, &value);
			args[argcount++] = value;
			continue;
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
	
    if (symread < srclen && src[symread] == '\r') { symread++; }
	if (symread < srclen && src[symread] == '\n') { symread++; }
    return symread;
}

void eb_loadsrc(char* src, size_t len) {
	size_t srcptr = 0;
    
    while (srcptr < len) {
		char buf[256];
		size_t buflen = 0;
		size_t bufptr = 0;
		
        buflen = eb_readline(src + srcptr, len - srcptr, buf);
		srcptr += buflen;
		
		char dir[16];
		int line = 0;
		eb_Value_t sub_args[8];
		
		bufptr += eb_parse_int(buf + bufptr, buflen - bufptr, &line);
		bufptr += eb_parse_dir(buf + bufptr, buflen - bufptr, dir);
		bufptr += eb_parse_args(buf + bufptr, buflen - bufptr, sub_args);
		
		
        printf("%s %lld %d\n", buf, bufptr, sub_args[0].val.num);
    }
}

#undef EBASIC_IMPL
#endif /* EBASIC_IMPL */