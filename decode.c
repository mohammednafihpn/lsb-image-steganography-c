#include <stdio.h>
#include <string.h> 
#include "common.h"
#include "decode.h"
#include "types.h"

Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo)
{
    // 1. Validate  input Stego BMP image
    if(strstr(argv[2], ".bmp") != NULL)
    {
        decInfo->stego_image_fname = argv[2];
    }
    else
    {
        printf("ERROR: Source file must be a .bmp file\n");
        return e_failure;
    }

    // 2. Validate optional output filename (argv[3])
    if (argv[3] != NULL)
    {
        
        decInfo->output_fname = argv[3];
    }
    else
    {
        decInfo->output_fname = "output";
    }
    return e_success;
}

Status open_decode_files(DecodeInfo *decInfo)
{
    decInfo->fptr_stego_image = fopen(decInfo->stego_image_fname, "r");
    
    if(decInfo->fptr_stego_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", decInfo->stego_image_fname);

        return e_failure;
    }

    fseek(decInfo -> fptr_stego_image, 54, SEEK_SET);

    return e_success;
}

Status decode_byte_from_lsb(char *data, char *image_buffer)
{
    *data = 0;
    for (int i = 0; i < 8; i++)
    {
        int bit = image_buffer[i] & 0x01;

        *data = *data | (bit << (7 - i));
    }
    return e_success;
}

Status decode_size_from_lsb(int *size, char *image_buffer)
{
    *size = 0;
    for(int i = 0;i < 32; i++)
    {
        int bit = image_buffer[i] & 0x01;
        *size = *size | (bit << (31 - i));
    }
    return e_success;
}

Status decode_magic_string(DecodeInfo *decInfo)
{
    char buffer[8];
    int len = strlen(MAGIC_STRING);
    char magic_ch[len + 1];

    for(int i = 0;i < len;i++)
    {
        // Read 8 bytes from stego image
        fread(buffer,sizeof(char),8,decInfo -> fptr_stego_image);

        // Decode 1 byte from LSB
        decode_byte_from_lsb(&magic_ch[i], buffer);

    }

    magic_ch[len] = '\0';

    // Compare with expected MAGIC_STRING
    if (strcmp(magic_ch, MAGIC_STRING) == 0)
    {
        return e_success;
    }
    else
    {
        printf("Magic string Mismatch!\n");
        return e_failure;
    }
}

Status decode_secret_file_extn_size(DecodeInfo *decInfo)
{
    char buffer[32];
    
    fread(buffer,sizeof(char),32,decInfo -> fptr_stego_image);

    decode_size_from_lsb(&decInfo->extn_size,buffer);

    return e_success;
}

Status decode_secret_file_extn(DecodeInfo *decInfo)
{
    char buffer[8];

    for(int i =0;i < decInfo -> extn_size; i++)
    {
        fread(buffer,sizeof(char),8,decInfo -> fptr_stego_image);

        decode_byte_from_lsb(&decInfo->extn_secret_file[i],buffer);

    }
    decInfo -> extn_secret_file[decInfo->extn_size] = '\0';

    // Construct full output filename (e.g., "output" + ".txt" = "output.txt")
    char full_output_fname[100];
    strcpy(full_output_fname, decInfo ->output_fname);
    strcat(full_output_fname, decInfo -> extn_secret_file);

    decInfo -> fptr_output = fopen(full_output_fname, "w");
    if((decInfo -> fptr_output) == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to create file %s\n", full_output_fname);
        return e_failure;

    }
    return e_success;

}

Status decode_secret_file_size(DecodeInfo *decInfo)
{
    char buffer[32];

    fread(buffer,sizeof(char),32,decInfo -> fptr_stego_image);

    decode_size_from_lsb(&decInfo->size_secret_file,buffer);

    return e_success;
}

Status decode_secret_file_data(DecodeInfo *decInfo)
{
    char buffer[8];
    char ch;

    for(int i= 0; i < decInfo -> size_secret_file; i++)
    {
        fread(buffer,sizeof(char),8,decInfo -> fptr_stego_image);

        decode_byte_from_lsb(&ch, buffer);

        fwrite(&ch, sizeof(char), 1,decInfo -> fptr_output);

    }

    fclose(decInfo->fptr_output);
    return e_success;
}

Status do_decoding(DecodeInfo *decInfo)
{
    if(open_decode_files(decInfo) != e_success)
    {
        printf("ERROR: Failed to open stego image\n");
        return e_failure;
    }
    printf("INFO: Opened stego image successfully\n");

    if(decode_magic_string(decInfo) != e_success)
    {
        printf("ERROR: Failed to decode magic string\n");
        return e_failure;
    }
    printf("INFO: Magic String decoded successfully\n");

    if(decode_secret_file_extn_size(decInfo) != e_success)
    {
        printf("ERROR: Failed to decode secret file extension size\n");
        return e_failure;
    }
    printf("INFO: Secret file extension size decoded successfully\n");

    if(decode_secret_file_extn(decInfo) != e_success)
    {
        printf("ERROR: Failed to decode secret file extension\n");
        return e_failure;
    }
    printf("INFO: Secret file extension  decoded successfully\n");

    if(decode_secret_file_size(decInfo) != e_success)
    {
        printf("ERROR: Failed to decode secret file size\n");
        return e_failure;
    }
    printf("INFO: Secret file size  decoded successfully\n");

    if(decode_secret_file_data(decInfo) != e_success)
    {
        printf("ERROR: Failed to decode secret file\n");
        return e_failure;
    }
    printf("INFO: Secret file data  decoded successfully\n");

    fclose(decInfo->fptr_stego_image);
    return e_success;
}

Status verify_files(const char *file1, const char *file2)
{
    FILE *fp1 = fopen(file1, "r");
    FILE *fp2 = fopen(file2, "r");

    if (fp1 == NULL || fp2 == NULL)
    {
        if (fp1) fclose(fp1);
        if (fp2) fclose(fp2);
        return e_failure;
    }

    char ch1, ch2;
    while ((ch1 = fgetc(fp1)) != EOF && (ch2 = fgetc(fp2)) != EOF)
    {
        if (ch1 != ch2)
        {
            fclose(fp1);
            fclose(fp2);
            return e_failure;
        }
    }

    if (fgetc(fp1) == EOF && fgetc(fp2) == EOF)
    {
        fclose(fp1);
        fclose(fp2);
        return e_success;
    }

    fclose(fp1);
    fclose(fp2);
    return e_failure;
}