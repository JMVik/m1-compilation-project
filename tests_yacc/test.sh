#!/bin/bash

error_test_files=("multiplevariable_err")
test_files=("helloworld" "multipleprint" "simplevariable" "multiplevariable" "simpleoperation")

run_test() {
    local test_file=$1

    diff output.txt "references/$test_file.output" > diff_result.txt

    if [ ! -s diff_result.txt ]; then
        echo "Test $test_file passed."
        rm -f diff_result.txt output.txt output.s
    else
        echo "Test $test_file failed. See diff_result.txt for details."
        return 1
    fi
}

echo "> Tests avec erreurs"
for error_test_file in "${error_test_files[@]}";
do
    ./cmat "corec/$error_test_file.corec" 2> output.txt

    if ! run_test "$error_test_file"; then
        break
    fi
done

echo "> Tests sans erreurs"
for test_file in "${test_files[@]}"; 
do
    ./cmat "corec/$test_file.corec"
    java -jar ../ressources/Mars4_5.jar output.s | tail -n +3 > output.txt

    if ! run_test "$test_file"; then
        break
    fi
done