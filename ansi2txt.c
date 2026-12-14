/*
 * ansi2txt - strip ANSI escape sequences from text.
 *
 * Reads FILE (or standard input when no FILE is given) and writes the
 * text to standard output with terminal control sequences removed, so
 * colorized logs can be read as plain text.
 *
 * Usage: ansi2txt [FILE]
 */
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <getopt.h>

#define EXIT_FAILURE 1
#define EXIT_SUCCESS 0

/* Name the program was invoked as (argv[0]), used in help messages. */
static const char *program_name = NULL;
#define set_program_name(name) \
    do \
    { \
        program_name = name; \
    } \
    while(0)

/* Point the user at --help after a bad command line. */
#define emit_try_help() \
    do \
    { \
        fprintf(stderr, "Try '%s --help' for more information.\n",\
                program_name); \
    } \
    while(0)

#define perror_and_exit(...) \
    do \
    { \
        int saved_errno = errno; \
        fprintf(stderr, __VA_ARGS__); \
        fprintf(stderr, ": %s\n", strerror(saved_errno)); \
        usage(EXIT_FAILURE); \
    } \
    while(0)

/*
 * Print usage and exit with STATUS.  On success the full help goes to
 * stdout; on failure only a short hint goes to stderr.
 */
static inline void usage(int status) {
    if (status != EXIT_SUCCESS)
    {
        emit_try_help();
    }
    else
    {
        printf("Usage: %s [FILE]\n", program_name);
        fputs(
            "Removes ANSI escape sequences from FILE, or standard input.\n\n"
            "      -h, --help      display this help and exit\n",
            stdout
        );
    }
    exit(status);
}

static inline int ansi2txt(FILE *fp) {
    int ch = 0;
    do
    {
        ch=fgetc(fp);
        while (ch==13)
            if ((ch=fgetc(fp))!=10)
                putchar(13); /* suppress \r only when followed by \n */
        if (ch==27)
            if ((ch=fgetc(fp))=='[')
                while ((ch=fgetc(fp))==';'||(ch>='0'&&ch<='9')||ch=='?');
            else if (ch==']'&&(ch=fgetc(fp))>=0&&ch<='9')
                for (;;)
                {
                    if ((ch=fgetc(fp))==EOF||ch==7)
                        break;
                    else if (ch==27)
                        {ch=fgetc(fp); break;}
                }
            else if (ch=='%'||ch=='('||ch==')')
                ch=fgetc(fp);
            else {}
        else if (ch!=EOF)
            putchar(ch);
    }
    while (ch!=EOF);
    return 0;
}

/* Long command-line options accepted by getopt_long(). */
static const struct option long_options[] = {
    {"help", no_argument, NULL, 'h'},
    {NULL, 0, NULL, 0}
};

int main(int argc, char **argv)
{
    set_program_name(argv[0]);

    int c = 0;
    while ((c=getopt_long(argc, argv, "h", long_options, NULL)) != -1)
    {
        switch(c)
        {
            case 'h':
                usage(EXIT_SUCCESS);
                break;

            default:
                usage(EXIT_FAILURE);
                break;
        }
    }

    for(int argind = optind; argind < argc; ++argind)
    {
        const char *filepath = argv[argind];
        FILE *fp = fopen(filepath, "r");
		if (!fp)
            perror_and_exit("Failed to open file %s", filepath);
        return ansi2txt(fp);
    }

    return ansi2txt(stdin);
}
