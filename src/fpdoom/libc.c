#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>

sighandler_t signal(int signum, sighandler_t handler) {
	(void)signum; (void)handler;
	return NULL;
}

#define PREFIX(name) name
#include "libc/printf.h"
#include "libc/malloc.h"
#undef PREFIX

int getchar(void) {
	return fgetc(stdin);
}

int putchar(int ch) {
	return fputc(ch, stdout);
}

int puts(const char *str) {
	size_t len = strlen(str);
	if (fwrite(str, 1, len, stdout) != len) return EOF;
	return putchar('\n');
}

int fputs(const char *str, FILE *f) {
	size_t len = strlen(str);
	return fwrite(str, 1, len, f) != len ? EOF : 0;
}

__attribute__((noreturn))
void sys_exit(void);

#ifndef ATEXIT_MAX
#define ATEXIT_MAX 0
#endif
#if ATEXIT_MAX
static int atexit_num;
typedef void (*atexit_fn_t)(void);
static atexit_fn_t atexit_buf[ATEXIT_MAX];
#endif

int atexit(void (*func)(void)) {
#if ATEXIT_MAX
	if (atexit_num >= ATEXIT_MAX) return -1;
	atexit_buf[atexit_num++] = func;
	return 0;
#else
	(void)func;
	return -1;
#endif
}

void exit(int code) {
#if ATEXIT_MAX
	int n = atexit_num;
	while (n) atexit_buf[--n]();
#endif
	fprintf(stderr, "!!! exit(%d)\n", code);
	sys_exit();
}

void __assert2(const char *file, int line, const char *func, const char *msg) {
	fprintf(stderr, "!!! %s:%i %s: assert(%s) failed\n", file, line, func, msg);
	exit(255);
}

FILE *_stdin = NULL;
FILE *_stdout = NULL;
FILE *_stderr = NULL;

#if LIBC_SDIO < 2
struct _IO_FILE {
	uint16_t flags, handle, pos, len;
	char *buf;
};
#endif

#if LIBC_SDIO
#include "sdio.h"
#ifndef FAT_DEBUG
#define FAT_DEBUG 0
#endif
#define FAT_READ_SYS \
	if (sdio_read_block(sector, buf)) break;
#define FAT_WRITE_SYS \
	if (FAT_DEBUG) printf("fat: write 0x%x%03x\n", sector >> 3, (sector & 7) << 9); \
	if (sdio_write_block(sector, buf)) break;
#include "microfat.h"
#define LIBC_FAT_ALIAS 0
#if LIBC_SDIO >= 2 && !LIBC_FAT_ALIAS
#define fatfile _IO_FILE
#define fat_fflush fflush
#define fat_fgetc fgetc
#define fat_fputc fputc
#define fat_fread fread
#define fat_fwrite fwrite
#define fat_fseek fseek
#define fat_ftell ftell
#define fat_fopen fopen
#define fat_fclose fclose
#endif
#include "fatfile.c"
#define _IO_SDIO 0x80
#endif
#include "cmd_def.h"
#include "usbio.h"

void _debug_msg(const char *msg) {
(void)msg;
}

void _sig_intdiv(void) {
	_debug_msg("divide by zero");
	exit(252);
}

void _sig_intovf(void) {
	_debug_msg("divide overflow");
	exit(252);
}

static FILE* _file_alloc(int handle, int flags) {
#if LIBC_SDIO >= 2
	static const uint8_t file_flags = 0;
	(void)handle; (void)flags;
	return (FILE*)&file_flags;
#else
	// int len = (flags ^ _IO_PIPE) & (_IO_WRITE | _IO_PIPE) ? BUFSIZ;
	int len = BUFSIZ;
	FILE *f = malloc(sizeof(FILE) + len);
	if (f) {
		f->handle = handle;
		f->flags = flags;
		f->pos = 0;
		f->len = flags & _IO_WRITE ? len : 0;
		f->buf = len ? (char*)(f + 1) : NULL;
	}
	return f;
#endif
}

void _stdio_init(void) {
	stdin = _file_alloc(0, _IO_LINEBUF | _IO_PIPE);
	stdout = _file_alloc(1, _IO_LINEBUF | _IO_WRITE | _IO_PIPE);
	stderr = _file_alloc(2, _IO_LINEBUF | _IO_WRITE | _IO_PIPE);
}

int _argv_copy(char ***argvp, int argc, char *src) {
	char *p = src, **argv; int i, size;
	for (i = 0; i < argc; i++) p += strlen(p) + 1;
	size = p - src;
	argv = (char**)malloc((argc + 1) * sizeof(char*) + size);
	*argvp = argv;
	p = (char*)(argv + argc + 1);
	memcpy(p, src, size);
	for (i = 0; i < argc; i++) {
		argv[i] = p; p += strlen(p) + 1;
	}
	argv[i] = NULL;
	return argc;
}

int _argv_init(char ***argvp, int skip) {
char *a="--gpio_init\000--page_reset\0000\000--lcd\0000x7565\000--mac\0000x80\000--bright\00040\000--rotate\0000\000doom\000-mb\0002.95"; if((unsigned)skip>14)return 0; for(int i=0;i<skip;i++)a+=strlen(a)+1;return _argv_copy(argvp,14-skip,a);
}

#if LIBC_SDIO >= 2
#if LIBC_FAT_ALIAS
#define X(name) __attribute__((alias(#name)));
int fflush(FILE *f) X(fat_fflush)
int fgetc(FILE *f) X(fat_fgetc)
int fputc(int ch, FILE *f) X(fat_fputc)
size_t fread(void *dst, size_t size, size_t count, FILE *f) X(fat_fread)
size_t fwrite(const void *src, size_t size, size_t count, FILE *f) X(fat_fwrite)
int fseek(FILE *f, long offset, int origin) X(fat_fseek)
long ftell(FILE *f) X(fat_ftell)
FILE *fopen(const char *name, const char *mode) X(fat_fopen)
int fclose(FILE *f) X(fat_fclose)
#undef X
#endif
#else
#include "puff.h"
#define INDEX ((const unsigned *)(((unsigned)&cursor & 0xf0000000u) + 0x120000u))
static unsigned cursor[12],used[12],cached;
static unsigned char block[16384];
static size_t _read_raw(int handle, size_t size, void *dst) {

 if(handle<3||handle>=12)return 0;
 unsigned pos=cursor[handle],total=0;
 if(size>INDEX[0]-pos)size=INDEX[0]-pos;
 while(size){
 unsigned id=1+(pos>>14),off=pos&16383,n=16384-off;
 if(n>size)n=size;
 if(cached!=id){
 unsigned a=INDEX[id],b=INDEX[id+1];
 if(b<=a||b>1890029)return total;
 unsigned long in=b-a,out=16384;cached=0;
 if(puff(block,&out,(const unsigned char*)INDEX+a,&in)||out!=((id==257)?1716:16384))return total;
 cached=id;
 }
 memcpy((char*)dst+total,block+off,n);pos+=n;cursor[handle]=pos;total+=n;size-=n;
 }
 return total;
}

static size_t _write_raw(int handle, size_t size, const void *src) {
return size;
}

static int _close_raw(int handle) {
if(handle>=3&&handle<12)used[handle]=0;return 0;
}

#if 1
#define CHECK_FILE(name, ret)
#else
#define CHECK_FILE(name, ret) if (!f) { \
	printf(stderr, "!!! %s: null file\n", #name); \
	exit(1); /* return ret; */ \
}
#endif

int fflush(FILE *f) {
	unsigned pos;
	CHECK_FILE(fflush, EOF)
#if LIBC_SDIO
	if (f->flags & _IO_SDIO)
		return fat_fflush((fatfile_t*)f);
#endif
	if (!(f->flags & _IO_WRITE)) return EOF;
	pos = f->pos;
	f->pos = 0;
	if (pos) _write_raw(f->handle, pos, f->buf);
	return 0;
}

int fgetc(FILE *f) {
#if LIBC_SDIO
	if (f && (f->flags & _IO_SDIO))
		return fat_fgetc((fatfile_t*)f);
	return EOF;
#else
	unsigned pos, len;

	CHECK_FILE(fgetc, EOF)
	if (f->flags & _IO_WRITE) return EOF;

	pos = f->pos;
	len = f->len;
	if (pos < len) {
		f->pos = pos + 1;
		return f->buf[pos];
	}
	if (f->buf) {
		len = _read_raw(f->handle, BUFSIZ, f->buf);
		if (!len) return EOF;
		f->pos = 1;
		f->len = len;
		return f->buf[0];
	} else {
		uint8_t buf[1];
		len = _read_raw(f->handle, 1, buf);
		return len ? buf[0] : EOF;
	}
#endif
}

int fputc(int ch, FILE *f) {
	int pos;

	CHECK_FILE(fputc, EOF)
#if LIBC_SDIO
	if (f->flags & _IO_SDIO)
		return fat_fputc(ch, (fatfile_t*)f);
#endif
	if (!(f->flags & _IO_WRITE)) return EOF;
	pos = f->pos;
	f->buf[pos++] = ch;
	f->pos = pos;
	if (pos == f->len ||
			((f->flags & _IO_LINEBUF) && ch == '\n')) {
		int ret;
		f->pos = 0;
		ret = _write_raw(f->handle, pos, f->buf);
		if (!ret) return EOF;
	}
	return ch;
}

size_t fread(void *dst, size_t size, size_t count, FILE *f) {
#if LIBC_SDIO
	if (f && (f->flags & _IO_SDIO))
		return fat_fread(dst, size, count, (fatfile_t*)f);
	return 0;
#else
	uint8_t *d = (uint8_t*)dst;
	size_t ret = 0;
	CHECK_FILE(fread, 0)
	if (f->flags & _IO_WRITE) return 0;
	if (size != 1) {
		uint64_t size2 = (uint64_t)size * count;
		count = size2;
		if (size2 >> 32) count = ~0;
	}
	if (f->buf)
	while (count) {
		unsigned n, pos = f->pos, len = f->len;
		char *buf;
		n = len - pos;
		if (!n) {
			len = BUFSIZ;
			if (count >= len) {
				len = MAX_IOSIZE;
				if (len > count) len = count;
				ret += n = _read_raw(f->handle, len, d); d += n;
				count -= n;
				if (n == len) continue;
				break;
			}
			n = _read_raw(f->handle, len, f->buf);
			f->len = n;
			f->pos = pos = 0;
			if (!n) break;
			if (n < len && len < count) count = len;
		}
		buf = f->buf + pos;
		if (n > count) n = count;
		f->pos = pos += n;
		count -= n;
		memcpy(d, buf, n); d += n;
		ret += n;
	}
	else
	while (count) {
		unsigned n, len = MAX_IOSIZE;
		if (len > count) len = count;
		ret += n = _read_raw(f->handle, len, d); d += n;
		count -= n;
		if (len != n) break;
	}
	if (size > 1) ret /= size;
	return ret;
#endif
}

size_t fwrite(const void *src, size_t size, size_t count, FILE *f) {
	const uint8_t *s = (const uint8_t*)src;
	size_t ret = 0;
	CHECK_FILE(fwrite, 0)
#if LIBC_SDIO
	if (f->flags & _IO_SDIO)
		return fat_fwrite(src, size, count, (fatfile_t*)f);
#endif
	if (!(f->flags & _IO_WRITE)) return 0;
	if (size != 1) {
		uint64_t size2 = (uint64_t)size * count;
		count = size2;
		if (size2 >> 32) count = ~0;
	}
	while (count) {
		unsigned pos = f->pos, len = f->len;
		unsigned n = len - pos;
		char *buf = f->buf + pos;
		if (!pos && count >= len) {
			len = MAX_IOSIZE;
			if (len > count) len = count;
			ret += n = _write_raw(f->handle, len, s); s += n;
			count -= n;
			if (n == len) continue;
			break;
		}
		if (n > count) n = count;
		f->pos = pos += n;
		count -= n;
		memcpy(buf, s, n); s += n;
		if (pos == len) {
			len = _write_raw(f->handle, len, f->buf);
			f->pos = 0;
			if (len != pos) break;
		}
		ret += n;
	}
	if (size > 1) ret /= size;
	return ret;
}

int fseek(FILE *f, long offset, int origin) {
if(!f||f->handle<3||origin<0||origin>2)return -1;
 long long p=offset;if(origin==SEEK_CUR)p+=(long)cursor[f->handle]-f->len+f->pos;else if(origin==SEEK_END)p+=INDEX[0];
 if(p<0||p>INDEX[0])return -1;cursor[f->handle]=p;f->len=f->pos=0;return 0;
}

long ftell(FILE *f) {
return cursor[f->handle]-f->len+f->pos;
}

FILE *fopen(const char *name, const char *mode) {
if(*mode!='r'||strcmp(name,"doom1.wad")||INDEX[0]!=4196020)return NULL;
 for(int i=3;i<12;i++)if(!used[i]){FILE *f=_file_alloc(i,0);used[i]=!!f;cursor[i]=0;return f;}return NULL;
}

int fclose(FILE *f) {
	int handle;
	CHECK_FILE(fclose, EOF)
#if LIBC_SDIO
	if (f->flags & _IO_SDIO)
		return fat_fclose((fatfile_t*)f);
#endif
	if (f->flags & _IO_WRITE) fflush(f);
	handle = f->handle;
	free(f);
	return _close_raw(handle);
}
#endif // LIBC_SDIO < 2

void setbuf(FILE *f, char *buf) {
	(void)f; (void)buf;
	// nothing
}

