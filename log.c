#include "log.h"
#include "fb.h"
#include "serial.h"
#include <stdarg.h>

#define LOG_BUFFER_SIZE 256

static int simple_vsnprintf(char *buf, unsigned int size, const char *fmt, va_list ap)
{
    unsigned int pos = 0;
    for (unsigned int i = 0; fmt[i] && pos < size - 1; i++) {
        if (fmt[i] != '%') {
            buf[pos++] = fmt[i];
            continue;
        }
        i++;
        switch (fmt[i]) {
            case 's': {
                char *s = va_arg(ap, char *);
                while (*s && pos < size - 1) buf[pos++] = *s++;
                break;
            }
            case 'c':
                buf[pos++] = (char)va_arg(ap, int);
                break;
            case 'd': {
                int n = va_arg(ap, int);
                char tmp[12]; int t = 0;
                if (n < 0) { buf[pos++] = '-'; n = -n; }
                if (n == 0) tmp[t++] = '0';
                while (n > 0) { tmp[t++] = '0' + (n % 10); n /= 10; }
                while (t > 0 && pos < size - 1) buf[pos++] = tmp[--t];
                break;
            }
            case 'x': {
                unsigned int n = va_arg(ap, unsigned int);
                char tmp[9]; int t = 0;
                if (n == 0) tmp[t++] = '0';
                while (n > 0) {
                    int d = n & 0xF;
                    tmp[t++] = d < 10 ? '0' + d : 'a' + d - 10;
                    n >>= 4;
                }
                while (t > 0 && pos < size - 1) buf[pos++] = tmp[--t];
                break;
            }
            case '%':
                buf[pos++] = '%';
                break;
        }
    }
    buf[pos] = '\0';
    return (int)pos;
}

void log_printf(const char *fmt, ...)
{
    char buf[LOG_BUFFER_SIZE];
    va_list args;
    int len;

    va_start(args, fmt);
    len = simple_vsnprintf(buf, LOG_BUFFER_SIZE, fmt, args);
    va_end(args);

    if (len > 0) {
        // Clamp len in case vsnprintf wanted to write more than the buffer 
        unsigned int out_len = (len < LOG_BUFFER_SIZE) ? (unsigned int)len : LOG_BUFFER_SIZE - 1;
        fb_write(buf, out_len);
        serial_write(SERIAL_COM1_BASE, buf, out_len);
    }
}
