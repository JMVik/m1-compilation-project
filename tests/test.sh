#!/bin/bash

cd ..
make
cd tests

GREEN='\033[0;32m'
RED='\033[0;31m'
NC='\033[0m'

declare -A read_tests_echo
read_tests_echo=(
    ["read.corec"]="42\n3.14"
    ["arrayafterread1.corec"]="11"
    ["arrayafterread2.corec"]="11\n12"
    ["arrayafterread3.corec"]="11\n12\n13"
    ["arrayafterread4.corec"]="11\n12\n13"
)

verify_test() {
    local test_file=$1
    local test_name=$2

    local reference_file="references/${test_file#corec/}"
    reference_file="${reference_file%.corec}.output"

    if [ ! -f $reference_file ]; then
        echo -e "   ${RED}Reference file $reference_file not found.${NC}"
        return 1
    fi

    diff --strip-trailing-cr output.txt "$reference_file" > diff_result_$test_name.txt

    if [ $? -eq 0 ]; then
        echo -e "   ${GREEN}Test $test_name passed.${NC}"
        rm -f diff_result_$test_name.txt output.txt output.s
        return 0
    else
        echo -e "   ${RED}Test $test_name failed. See diff_result_$test_name.txt for details.${NC}"
        return 1
    fi
}

run_read_test() {
    local test_file=$1
    local test_echo=${read_tests_echo[$(basename "$test_file")]}
    echo -e $test_echo | java -jar ../resources/Mars4_5.jar nc output.s > output.txt
}

run_tests_in_directory() {
    local dir=$1
    local is_error_test=0
    local is_read_test=0

    if [[ $dir == *"err_"* ]]; then
        is_error_test=1
    fi

    if [[ $dir == *"read"* ]]; then
        is_read_test=1
    fi

    echo "########## Tests inside $dir ##########"
    find "$dir" -type f -name '*.corec' -print | while read -r test_file; do
        test_name=$(basename "$test_file" .corec)
        echo "Executing test $test_name..."

        if [ $is_error_test -eq 1 ]; then
            ../corec "$test_file" 2> output.txt
        else
            ../corec "$test_file"
            if [ $is_read_test -eq 1 ]; then
                run_read_test "$test_file"
            else
                java -jar ../resources/Mars4_5.jar output.s | tail -n +3 > output.txt
            fi
        fi

        if ! verify_test "$test_file" "$test_name"; then
            exit 1
        fi
    done
    exit $?
}

if [ -n "$1" ]; then
    run_tests_in_directory "$1"
else
    echo "########## All Tests ##########"
    find corec -type f -name '*.corec' -print | while read -r test_file; do
        current_dir=$(dirname "$test_file")
        if [[ $current_dir != $prev_dir ]]; then
            echo " > $current_dir"
            prev_dir=$current_dir
        fi

        test_name=$(basename "$test_file" .corec)
        echo "Executing test $test_name..."

        if [[ $test_file != corec/err_*/* ]]; then
            ../corec "$test_file"
            echo " LE FICHIER DE TEST EST : $test_file"
            if [[ $test_file == corec/read* ]]; then
                run_read_test "$test_file"
            else
                java -jar ../resources/Mars4_5.jar output.s | tail -n +3 > output.txt
            fi
        else
            ../corec "$test_file" 2> output.txt
        fi

        if ! run_test "$test_file" "$test_name"; then
            exit 1
        fi
    done
    exit $?
fi

cd ..
make clean