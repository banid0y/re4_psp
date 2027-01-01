/* samp.prx (port/devtest/samp): shared by the kernel module and the game (port/glue/samp.c) */
typedef struct {
    char path[160];
    int result;        /* bytes written, or the error */
    volatile int done; /* the file is written */
} SampRequest;
