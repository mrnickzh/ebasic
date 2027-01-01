#ifndef EBASIC_H
#define EBASIC_H

#include <stdio.h>
#include <stdlib.h>

/* INTERPETER DEFINES */

#define EB_LINE_LEN 256
#define EB_STR_LEN 128
#define EB_DIR_LEN 16
#define EB_MAX_ARGS 8

#define EB_MAX_LINES 256
#define EB_MAX_VARS 64
#define EB_MAX_PROCS 32

/* LANGUAGE DEFINES */

#define EB_VOID_TYPE 0
#define EB_NUM_TYPE 1
#define EB_STR_TYPE 2

/* CUSTOM TYPES */

typedef struct {
	char tag;
	union {
		int num;
		char str[EB_STR_LEN];
	} val;
} eb_Value_t;

typedef struct {
	int num;
	char dir[EB_DIR_LEN];
	char args[EB_LINE_LEN];
} eb_Line_t;

typedef struct {
	char name[EB_DIR_LEN];
	eb_Value_t (*func)(eb_Value_t*);
} eb_Proc_t;

typedef struct {
	char name[EB_DIR_LEN];
	eb_Value_t value;
} eb_Var_t;

/* HELPER FUNCTIONS */

int eb_ctod(char c);

char eb_ctol(char c);

void eb_memcpy(char* dst, char* src, size_t len);

void eb_strcpy(char* dst, char* src);

size_t eb_strlen(char* str);

int eb_strcmp(const char* first, const char* second);

/* CUSTOMIZE FUNCTIONS */

void eb_add_var(char* name, eb_Value_t value);

void eb_add_proc(char* name, eb_Value_t (*func)(eb_Value_t*));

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

void eb_exec();

#endif /* EBASIC_H */
#ifdef EBASIC_IMPL

/* INTERPETER TABLES */

size_t eb_total_lines = 0;
eb_Line_t eb_lines[EB_MAX_LINES];

size_t eb_total_vars = 0;
eb_Var_t eb_vars[EB_MAX_VARS];

size_t eb_total_procs = 0;
eb_Proc_t eb_procs[EB_MAX_PROCS];

size_t eb_current_line = 256;

/* HELPER FUNCTIONS */

int eb_ctod(char c) {
    if ((c >= '0') && (c <= '9')) {
        return c - 48;
    }
    return -1;
}

char eb_ctol(char c) {
    if (((c >= 'A') && (c <= 'Z')) || ((c >= '0') && (c <= '9'))) {
        return c;
    }
    return -1;
}

void eb_memcpy(char* dst, char* src, size_t len) {
	if (len <= 0) { return; }
    
    while (len) {
        len--;
        dst[len] = src[len];
    }
}

void eb_strcpy(char* dst, char* src) 
{
    while ((*dst++ = *src++)) {};
}

size_t eb_strlen(char* str) 
{
	size_t len = 0;
    while (*str++) { len++; };
	return len;
}

int eb_strcmp(const char* first, const char* second) 
{
    while (*first && (*first == *second)) {
        first++;
        second++;
    }

    return *(const unsigned char*)first - *(const unsigned char*)second;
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
    char chars[EB_DIR_LEN];
    while ((symread < srclen) && (src[symread] != '\0')) {
		if (charcount >= EB_DIR_LEN - 1) { break; }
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
    char chars[EB_STR_LEN];
	
	while ((symread < srclen) && (src[symread] != '\0')) {
		if (src[symread++] == '"') { break; }
    }
	
    while ((symread < srclen) && (src[symread] != '\0')) {
		if (charcount >= EB_STR_LEN - 1) { break; }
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
	int closed = 0;
	
    while ((symread < srclen) && (src[symread] != '\0')) {
        char ch = src[symread];
		if (ch == '"') { symread += eb_parse_str(src + symread, srclen - symread, value->val.str); value->tag = EB_STR_TYPE; break; }
		else if (eb_ctod(ch) != -1) { symread += eb_parse_int(src + symread, srclen - symread, &(value->val.num)); value->tag = EB_NUM_TYPE; break; }
		else if (ch == '-') { symread++; symread += eb_parse_int(src + symread, srclen - symread, &(value->val.num)); value->tag = EB_NUM_TYPE; value->val.num = value->val.num * -1; break; }
		else if (eb_ctol(ch) != -1) {
			char sub_dir[EB_DIR_LEN];
			eb_Value_t sub_args[EB_MAX_ARGS + 1];
			symread += eb_parse_dir(src + symread, srclen - symread, sub_dir);
			symread += eb_parse_args(src + symread, srclen - symread, sub_args);

			eb_Value_t (*proc)(eb_Value_t*) = (void*)0;
			for (size_t i = 0; i < eb_total_procs; i++) {
				if (!eb_strcmp(eb_procs[i].name, sub_dir)) {
					proc = eb_procs[i].func;
					break;
				}
			}
			
			if (!proc) {
				/* no such proc */
				printf("no such proc!\n");
				exit(0);
			}
			else {
				*value = proc(sub_args);
			}
			break;
		}
		else if (ch == '$') {
			char sub_dir[EB_DIR_LEN];
			symread++;
			symread += eb_parse_dir(src + symread, srclen - symread, sub_dir);
			
			eb_Value_t *val = (void*)0;
			for (size_t i = 0; i < eb_total_vars; i++) {
				if (!eb_strcmp(eb_vars[i].name, sub_dir)) {
					val = &(eb_vars[i].value);
					break;
				}
			}
			
			if (!val) {
				/* no such var */
				printf("no such var!\n");
				exit(0);
			}
			else {
				*value = *val;
			}
			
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
					closed = 1;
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
							if (right_val.val.num == 0) { 
								/* division by zero */
								printf("division by zero!\n"); 
								exit(0);
							}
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
			if (!closed) {
				/* syntax error */
				printf("syntax error!\n");
				exit(0);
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
			if (argcount >= EB_MAX_ARGS - 1) {
				/* too much args */
				printf("too much args!\n");
				exit(0);
			}
			eb_Value_t value;
			symread += eb_parse_value(src + symread, srclen - symread, &value);
			args[argcount++] = value;
			continue;
		}
        symread++;
    }
	
	if (argcount < EB_MAX_ARGS) {
		args[argcount].tag = EB_VOID_TYPE;
	}
    
    return symread;
}

/* CUSTOMIZE FUNCTIONS */

void eb_add_var(char* name, eb_Value_t value) {
	if (eb_total_vars >= EB_MAX_VARS) {
		/* too much vars */
		printf("too much vars!\n");
		exit(0);
	}
	eb_strcpy(eb_vars[eb_total_vars].name, name);
	eb_vars[eb_total_vars].value = value;
	eb_total_vars++;
}

void eb_add_proc(char* name, eb_Value_t (*func)(eb_Value_t*)) {
	if (eb_total_procs >= EB_MAX_PROCS) {
		/* too much procs */
		printf("too much procs!\n");
		exit(0);
	}
	eb_strcpy(eb_procs[eb_total_procs].name, name);
	eb_procs[eb_total_procs].func = func;
	eb_total_procs++;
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
		char buf[EB_LINE_LEN];
		size_t buflen = 0;
		size_t bufptr = 0;
		
        buflen = eb_readline(src + srcptr, len - srcptr, buf);
		srcptr += buflen;
		
		if (buflen > EB_LINE_LEN) {
			/* too long line */
			printf("too long line!\n");
			exit(0);
		}
		
		char dir[EB_DIR_LEN];
		int line = 0;
		// eb_Value_t sub_args[EB_MAX_ARGS];
		
		bufptr += eb_parse_int(buf + bufptr, buflen - bufptr, &line);
		size_t dirlen = eb_parse_dir(buf + bufptr, buflen - bufptr, dir);
		bufptr += dirlen;
		
		if (line <= 0 || line >= EB_MAX_LINES) {
			/* too big line number */
			printf("too big line number!\n");
			exit(0);
		}
		
		if (dirlen > EB_DIR_LEN) {
			/* too long directive */
			printf("too long directive!\n");
			exit(0);
		}
		eb_lines[line].num = line;
		eb_strcpy(eb_lines[line].dir, dir);
		
		eb_memcpy(eb_lines[line].args, buf + bufptr + 1, buflen - bufptr);
		eb_lines[line].args[buflen - bufptr - 1] = '\0';
		if ((size_t)line < eb_current_line) { eb_current_line = (size_t)line; }
		// bufptr += eb_parse_args(buf + bufptr, buflen - bufptr, sub_args);
		
        printf("%llu '%s' %d '%s' '%s'\n", buflen - bufptr, buf, eb_lines[line].num, eb_lines[line].dir, eb_lines[line].args);
    }
}

void eb_exec() {
	while (eb_current_line < EB_MAX_LINES) {
		
		if (eb_lines[eb_current_line].num == 0) { eb_current_line++; continue; }
		
		char* dir = eb_lines[eb_current_line].dir;

		eb_Value_t (*proc)(eb_Value_t*) = (void*)0;
		for (size_t i = 0; i < eb_total_procs; i++) {
			if (!eb_strcmp(eb_procs[i].name, dir)) {
				proc = eb_procs[i].func;
				break;
			}
		}
		
		if (!proc) {
			/* no such proc */
			printf("no such proc!\n");
			exit(0);
		}
		else {
			eb_Value_t args[EB_MAX_ARGS + 1];
			eb_parse_args(eb_lines[eb_current_line].args, eb_strlen(eb_lines[eb_current_line].args), args);
			
			proc(args);
		}
		
		eb_current_line++;
	}
}

#undef EBASIC_IMPL
#endif /* EBASIC_IMPL */