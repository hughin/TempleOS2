/*runs on dev machine at build time, not in kernel*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "fs.h"

/* usage: mkfs out.img [-x | -d] file...
 *   -x : the files after it are executables
 *   -d : the files after it are plain data (the default) */
int main(int argc, char **argv)
{
    if (argc < 3) {
        fprintf(stderr, "usage: %s out.img file...\n", argv[0]);
        return 1;
    }

    unsigned int nfiles = 0;
    for (int i = 2; i < argc; i++) {
    	if (strcmp(argv[i], "-x") != 0 && strcmp(argv[i], "-d") != 0) {
    		nfiles++;
    	}
    }

    FILE *out = fopen(argv[1], "wb");
    if (!out) { 
    	perror("out");
    	return 1; 
    }

    struct fs_super sb = { FS_MAGIC, nfiles };
    fwrite(&sb, sizeof sb, 1, out);

    unsigned int flags = 0;
    for (int i = 2; i < argc; i++) {
    	if (!strcmp(argv[i], "-x")) { 
    		flags = FS_FLAG_EXEC; 
    		continue;
    		 }
        if (!strcmp(argv[i], "-d")) { 
        	flags = 0; 
        	continue; 
        }


        FILE *in = fopen(argv[i], "rb");
        if (!in) { 
        	perror(argv[i]); 
        	return 1; 
        }

        fseek(in, 0, SEEK_END);
        long size = ftell(in);
        fseek(in, 0, SEEK_SET);
        unsigned char *buf = malloc(size ? size : 1);
        if (fread(buf, 1, size, in) != (size_t)size) {
        	perror("read");
        	return 1;
        }
        fclose(in);

        struct fs_header h;
        memset(&h, 0, sizeof h);
        h.magic = FS_MAGIC;
        const char *base = strrchr(argv[i], '/');
        strncpy(h.names, base ? base + 1 : argv[i], FS_NAME_MAX - 1);
        h.size = (unsigned int)size;
        h.flags = flags;

        fwrite(&h, sizeof h, 1, out);
        fwrite(buf, 1, size, out);
        for (long pad = size; pad % 4; pad++) { // keep headers 4-byte aligned 
        	fputc(0, out);
        }  
        free(buf);
    }
    fclose(out);
    return 0;
}