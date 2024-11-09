#!/bin/bash

test_files=("helloworld" "multipleprint" "simplevariable" "multiplevariable")

for test_file in "${test_files[@]}"; 
do
    ./cmat "corec/$test_file.corec"
    
    java -jar ../ressources/Mars4_5.jar output.s | tail -n +3 > output.txt
    diff output.txt "references/$test_file.output" > diff_result.txt

    if [ ! -s diff_result.txt ]; then
        echo "Test $test_file passed."
        rm diff_result.txt output.txt output.s
    else
        echo "Test $test_file failed. See diff_result.txt for details."
        break
    fi
done