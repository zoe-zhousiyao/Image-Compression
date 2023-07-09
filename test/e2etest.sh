#! /bin/bash
check_correct_exit () {
    if [[ $? -eq 0 ]]
    then 
        echo "Test passed"
    else 
        echo "Test failed"
    fi
}

compare_result_with_error_exit() {
    if [[ $1 == $2 && $? -ne 0 ]]
    then
        echo "Test passed"
    else
        echo "Test failed"
    fi
}

compare_result_contain_substring_normal_exit() {
    if [[ "$2" == *"$1"* && $? -eq 0 ]]
    then
        echo "Test passed"
    else
        echo "Test failed"
    fi
}

# compile the source to generate executable file
echo "====================Compile the source code ==================================="
make 2>&1 > /dev/null
check_correct_exit

# check the command help option
echo "====================Check the help option ====================================="
./out/rle8 -h 2>&1 > /dev/null
check_correct_exit

echo "====================Test unsupported image format (e.g, jpg) =================="
expert_message="Didn't find the expected magic number, might not be a bmp file?"
actual_message=$(./out/rle8 ./testPic/mario.jpg 2>&1 > /dev/null)
compare_result_with_error_exit "$expert_message" "$actual_message"

echo "====================Test uncompressed image ==================================="
expert_message="Info header \`compression\` is not set to BI_RLE8 (0x1). This program only works on rle8."
actual_message=$(./out/rle8 -V 1 ./testPic/heart_uncompressed.bmp 2>&1 > /dev/null)
compare_result_with_error_exit "$expert_message" "$actual_message"

echo "====================Test parameters with non-existing image ==================="
expert_message="Couldn't open input file \`non-exist.bmp\`"
actual_message=$(./out/rle8 non-exist.bmp 2>&1 > /dev/null)
compare_result_with_error_exit "$expert_message" "$actual_message"

echo "====================Test parameters without input image ======================="
expert_message="Missing positional argument."
actual_message=$(./out/rle8 2>&1 > /dev/null)
compare_result_with_error_exit "$expert_message" "$actual_message"

echo "====================Test parameters unsupported options ======================="
expert_message="Couldn't open input file \`-x\`"
actual_message=$(./out/rle8 -x 2>&1 > /dev/null)
compare_result_with_error_exit "$expert_message" "$actual_message"

echo "====================Test parameters with listing version ======================"
./out/rle8 -l 2>&1 > /dev/null
check_correct_exit

echo "====================Test superfulous argument =================================="
substring_message="Ignoring surplus positional arguments:"
actual_message=$(./out/rle8 -V 1 ./testPic/heart_compressed.bmp surplus_option)
compare_result_contain_substring_normal_exit  "$substring_message" "$actual_message"

echo "====================Test missing parameter of -V =============================="
expert_message="Could not parse -V <uint64_t>: \`./testPic/heart_compressed.bmp\`"
actual_message=$(./out/rle8 -V ./testPic/heart_compressed.bmp 2>&1 > /dev/null)
compare_result_with_error_exit "$expert_message" "$actual_message"

echo "====================Test unsupported version of option -V ====================="
expert_message="Version -V 6 doesn't exist. Use 0 <= <num> <= 5."
actual_message=$(./out/rle8 -V 6 -B 1 ./testPic/heart_compressed.bmp 2>&1 > /dev/null)
compare_result_with_error_exit "$expert_message" "$actual_message"
