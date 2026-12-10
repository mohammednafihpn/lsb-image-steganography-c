#ifndef DECODE_H
#define DECODE_H
#include "types.h"

#define MAX_SECRET_BUF_SIZE 1
#define MAX_IMAGE_BUF_SIZE (MAX_SECRET_BUF_SIZE * 8)
#define MAX_FILE_SUFFIX 4

typedef struct _DecodeInfo
{
    /* Stego Image Info */
    char *stego_image_fname;
    FILE *fptr_stego_image;

    /* Output File Info */
    char *output_fname;
    FILE *fptr_output;

    /* Secret File Info */
    char extn_secret_file[MAX_FILE_SUFFIX];
    int extn_size;
    int size_secret_file;

} DecodeInfo;

/*Decoding function prototypes*/

/* Read and validate command-line arguments */
Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo);

/* Master controller function to perform decoding */
Status do_decoding(DecodeInfo *decInfo);

/* Open stego image file */
Status open_decode_files(DecodeInfo *decInfo);

/* Bit extraction helpers */
Status decode_byte_from_lsb(char *data, char *image_buffer);
Status decode_size_from_lsb(int *size, char *image_buffer);

/* Sequence decoding functions */
Status decode_magic_string(DecodeInfo *decInfo);
Status decode_secret_file_extn_size(DecodeInfo *decInfo);
Status decode_secret_file_extn(DecodeInfo *decInfo);
Status decode_secret_file_size(DecodeInfo *decInfo);
Status decode_secret_file_data(DecodeInfo *decInfo);


/* Function prototype to compare secret file with decoded output file */
Status verify_files(const char *file1, const char *file2);

#endif