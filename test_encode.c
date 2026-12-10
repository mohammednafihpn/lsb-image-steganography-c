#include <stdio.h>
#include <string.h>
#include "encode.h"
#include "decode.h"
#include "types.h"

#define COLOR_RESET   "\033[0m"
#define COLOR_RED     "\033[1;31m"
#define COLOR_GREEN   "\033[1;32m"
#define COLOR_YELLOW  "\033[1;33m"
#define COLOR_CYAN    "\033[1;36m"

int main(int argc, char *argv[])
{
    EncodeInfo encInfo;


    if(argc < 2)
    {
        printf("Usage: ./lsb_steg -e/-d ....\n");
        return -1;
    }

    //Check operation type (-e, -d, or unsupported)
    OperationType ret = check_operation_type(argv);
    if(ret == e_encode)
    {
        if(argc < 4)
        {
            printf("Usage: ./lsb_steg -e beautiful.bmp secret.txt\n");
            return -1;
        }

        // Validate arguments
        if(read_and_validate_encode_args(argv,&encInfo)== e_success)
        {
            printf("INFO: Validation Successful\n");
            
            // Start encoding process
            if(do_encoding(&encInfo) == e_success)
            {
                printf(COLOR_GREEN "=========================================\n" COLOR_RESET);
                printf(COLOR_GREEN "       ENCODING SUCCESSFUL!             \n" COLOR_RESET);
                printf(COLOR_GREEN "=========================================\n" COLOR_RESET);
            }
            else
            {
                printf(COLOR_RED "ERROR: Encoding failed\n" COLOR_RESET);
                return -1;
            }
        }
        else
        {
            printf("Validation failed\n");
            return -1;
        }
    }
    else if (ret == e_decode)
    {
        printf("INFO: Decoding Selected\n");
        DecodeInfo decInfo;

        if (read_and_validate_decode_args(argv, &decInfo) == e_success)
        {
            printf("INFO: Decode argument validation successful\n");
            if(do_decoding(&decInfo) == e_success)
            {
                printf(COLOR_GREEN "=========================================\n" COLOR_RESET);
                printf(COLOR_GREEN "       DECODING COMPLETED SUCCESSFULLY!  \n" COLOR_RESET);
                printf(COLOR_GREEN "=========================================\n" COLOR_RESET);

                // Construct full output filename to verify (e.g., "output.txt")
                char full_out_name[100];
                strcpy(full_out_name, decInfo.output_fname);
                strcat(full_out_name, decInfo.extn_secret_file);

                // Verification check: secret.txt vs output.txt
                if (verify_files("secret.txt", full_out_name) == e_success)
                {
                    printf(COLOR_GREEN "SUCCESS: " COLOR_YELLOW "secret.txt" COLOR_CYAN " and " COLOR_YELLOW "%s" COLOR_CYAN " are "COLOR_RED"100%%"COLOR_CYAN" IDENTICAL!\n" COLOR_RESET, full_out_name);
                }
                
                else
                {
                    printf("WARNING: Decoded file content differs from original secret.txt\n");
                }
            }
            else
            {
                printf(COLOR_RED "ERROR: Decoding Failed\n" COLOR_RESET);
                return -1;
            }
        }
        else
        {
            printf(COLOR_RED "ERROR: Decode argument validation failed\n" COLOR_RESET);
            return -1;
        }
    }
    else if (ret == e_unsupported)
    {
        printf("ERROR: Unsupported Option\n");
        return -1;
    }
    

    /*uint img_size;

    // Fill with sample filenames
    encInfo.src_image_fname = "beautiful.bmp";
    encInfo.secret_fname = "secret.txt";
    encInfo.stego_image_fname = "stego_img.bmp";

    // Test open_files
    if (open_files(&encInfo) == e_failure)
    {
    	printf("ERROR: %s function failed\n", "open_files" );
    	return 1;
    }
    else
    {
    	printf("SUCCESS: %s function completed\n", "open_files" );
    }

    // Test get_image_size_for_bmp
    img_size = get_image_size_for_bmp(encInfo.fptr_src_image);
    printf("INFO: Image size = %u\n", img_size);*/

    return 0;
}   

OperationType check_operation_type(char *argv[])
{
    if(strcmp(argv[1],"-e") == 0)
    {
        return e_encode;
    }
    else if(strcmp(argv[1],"-d") == 0)
    {
        return e_decode;
    }
    else
    {
        return e_unsupported;
    }
}