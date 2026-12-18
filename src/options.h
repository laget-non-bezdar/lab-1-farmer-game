#ifndef OPTIONS_H
#define OPTIONS_H
typedef struct Options {
    const char *path, *name;
    unsigned seed;
    int godmode, help, has_seed;
} Options;
int parse_options(int argc, char *argv[], Options *options);
void usage(void);
#endif
