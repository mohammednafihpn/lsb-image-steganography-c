#include <stdio.h>
#include <string.h>
#include "encode.h"
#include "types.h"
#include "common.h"

/* Function Definitions */



Status check_capacity(EncodeInfo *encInfo)
{
    encInfo -> image_capacity = get_image_size_for_bmp(encInfo -> fptr_src_image);

    fseek(encInfo->fptr_secret,0,SEEK_END);

    encInfo->size_secret_file = ftell(encInfo -> fptr_secret);

    rewind(encInfo -> fptr_secret);

    int total_required = 54 + (strlen(MAGIC_STRING) + 4 + strlen(encInfo -> extn_secret_file) + 4 + encInfo -> size_secret_file) * 8;

    if(encInfo -> image_capacity > total_required)
    {
        return e_success;
    }
    else
    {
        return e_failure;
    }
}
/* Get image size
 * Input: Image file ptr
 * Output: width * height * bytes per pixel (3 in our case)
 * Description: In BMP Image, width is stored in offset 18,
 * and height after that. size is 4 bytes
 */
uint get_image_size_for_bmp(FILE *fptr_image)
{
    uint width, height;
    // Seek to 18th byte
    fseek(fptr_image, 18, SEEK_SET);

    // Read the width (an int)
    fread(&width, sizeof(int), 1, fptr_image);
    printf("INFO: Width = %u\n", width);

    // Read the height (an int)
    fread(&height, sizeof(int), 1, fptr_image);
    printf("INFO: Height = %u\n", height);

    // Return image capacity
    return width * height * 3;
}

/* 
 * Get File pointers for i/p and o/p files
 * Inputs: Src Image file, Secret file and
 * Stego Image file
 * Output: FILE pointer for above files
 * Return Value: e_success or e_failure, on file errors
 */
Status open_files(EncodeInfo *encInfo)
{
    // Src Image file
    encInfo->fptr_src_image = fopen(encInfo->src_image_fname, "r");
    // Do Error handling
    if (encInfo->fptr_src_image == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->src_image_fname);

    	return e_failure;
    }

    // Secret file
    encInfo->fptr_secret = fopen(encInfo->secret_fname, "r");
    // Do Error handling
    if (encInfo->fptr_secret == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->secret_fname);

    	return e_failure;
    }

    // Stego Image file
    encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "w");
    // Do Error handling
    if (encInfo->fptr_stego_image == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->stego_image_fname);

    	return e_failure;
    }

    // No failure return e_success
    return e_success;
}


Status read_and_validate_encode_args(char *argv[], EncodeInfo *encInfo)
{
    // 1. Validate source BMP image
    if(strstr(argv[2], ".bmp") != NULL)
    {
        encInfo->src_image_fname = argv[2];
    }
    else
    {
        printf("ERROR: Source file must be a .bmp file\n");
        return e_failure;
    }

    // 2. Validate secret text file
    if(strstr(argv[3], ".txt") != NULL)
    {
        
        encInfo->secret_fname = argv[3];
        
        // Store extension in struct for encoding later
        strcpy(encInfo->extn_secret_file, ".txt");
    }
    else
    {
        printf("ERROR: Secret file must be a .txt file\n");
        return e_failure;
    }
    if(argv[4] != NULL)
    {
        if(strstr(argv[4], ".bmp") != NULL)
        {
            encInfo -> stego_image_fname = argv[4];
        }
        else
        {
            printf("ERROR: Output file must be a .bmp file\n");
            return e_failure;
        }
      
    }
    else
    {
        encInfo->stego_image_fname = "stego.bmp";
    }
    return e_success;
}


Status do_encoding(EncodeInfo *encInfo)
{
    if(open_files(encInfo) == e_success)
    {
        printf("INFO: Opened all files successfully\n"); 
    }
    else
    {
        printf("ERROR: Failed to open files\n");
        return e_failure;
    }

    if(check_capacity(encInfo) == e_success)
    {
        printf("INFO: Capacity check passed\n");
    }
    else
    {
        printf("ERROR: Capacity check failed\n");
        return e_failure;
    }

    if (copy_bmp_header(encInfo->fptr_src_image, encInfo->fptr_stego_image) == e_success)
    {
        printf("INFO: Copied BMP header successfully\n");
    }
    else
    {
        printf("ERROR: Failed to copy BMP header\n");
        return e_failure;
    }

    if(encode_magic_string(MAGIC_STRING, encInfo) != e_success)
    {
        return e_failure;
    }
    printf("INFO: Encoded Magic String successfully\n");

    if(encode_secret_file_extn_size(strlen(encInfo -> extn_secret_file), encInfo) != e_success)
    {
        return e_failure;
    }
    printf("INFO: Encoded secret file extension size successfully\n");

    if(encode_secret_file_extn(encInfo -> extn_secret_file,encInfo) != e_success)
    {
        return e_failure;
    }
    printf("INFO: Encoded secret file extension successfully\n");

    if(encode_secret_file_size(encInfo -> size_secret_file, encInfo) != e_success)
    {
        return e_failure;
    }
    printf("INFO: Encoded secret file size successfully\n");

    if(encode_secret_file_data(encInfo) != e_success)
    {
        return e_failure;
    }
    printf("INFO: Encoded secret file data successfully\n");

    if(copy_remaining_img_data(encInfo->fptr_src_image , encInfo->fptr_stego_image) != e_success)
    {
        return e_failure;
    }
    printf("INFO: Copied remaining image data successfully\n");

    return e_success;
}


Status copy_bmp_header(FILE *fptr_src_image,FILE *fptr_stego_image)
{
    char buffer[54];
    rewind(fptr_src_image);
    fread(buffer,sizeof(char),54,fptr_src_image);
    fwrite(buffer,sizeof(char),54,fptr_stego_image);
    return e_success;
}


Status encode_byte_to_lsb(char data,char *image_buffer)
{
    for(int i=0; i < 8; i++)
    {
        image_buffer[i] = image_buffer[i] & 0xFE;
        
        int bit = (data >> (7-i)) & 1;

        image_buffer[i] = image_buffer[i] | bit;
    }
    return e_success;
}

Status encode_size_to_lsb(int size,char *image_buffer)
{
    for(int i = 0; i < 32; i++)
    {
        image_buffer[i] = image_buffer[i] & 0xFE;
        
        int bit = (size >> (31-i)) & 1;

        image_buffer[i] = image_buffer[i] | bit;
    }

    return e_success;
}

Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo)
{
    char buffer[8];
    int len = strlen(magic_string);

    for(int i = 0;i<len;i++)
    {
        // Read 8 bytes from source image
        fread(buffer,sizeof(char),8,encInfo -> fptr_src_image);

        // Encode 1 character of magic string into LSB of 8 bytes
        encode_byte_to_lsb(magic_string[i], buffer);

        // Write modified 8 bytes to stego image
        fwrite(buffer,sizeof(char),8,encInfo -> fptr_stego_image);
    }

    return e_success;
}

Status encode_secret_file_extn_size(int extn_size, EncodeInfo *encInfo)
{
    char buffer[32];

    fread(buffer,sizeof(char),32,encInfo -> fptr_src_image);

    encode_size_to_lsb(extn_size, buffer);

    fwrite(buffer,sizeof(char),32,encInfo -> fptr_stego_image);

    return e_success;
}

Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo)
{

    encode_magic_string(file_extn,encInfo);
    return e_success;
}

Status encode_secret_file_size(int file_size, EncodeInfo *encInfo)
{
    char buffer[32];

    fread(buffer,sizeof(char),32,encInfo -> fptr_src_image);

    encode_size_to_lsb(file_size,buffer);

    fwrite(buffer,sizeof(char),32,encInfo -> fptr_stego_image);

    return e_success;
}

Status encode_secret_file_data(EncodeInfo *encInfo)
{
    char ch;
    char buffer[8];

    rewind(encInfo -> fptr_secret);

    for(int i = 0;i < encInfo->size_secret_file;i++)
    {
        fread(&ch,sizeof(char),1,encInfo -> fptr_secret);

        fread(buffer,sizeof(char),8,encInfo -> fptr_src_image);

        encode_byte_to_lsb(ch,buffer);

        fwrite(buffer,sizeof(char),8,encInfo -> fptr_stego_image);
    }

    return e_success;
}


Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest)
{
    char ch;

    while(fread(&ch, sizeof(char), 1, fptr_src) > 0)
    {
        fwrite(&ch,sizeof(char),1,fptr_dest);
    }
    return e_success;
}