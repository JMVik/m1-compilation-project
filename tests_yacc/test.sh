#!/bin/bash

make

GREEN='\033[0;32m'
RED='\033[0;31m'
NC='\033[0m'

run_test() {
    local test_file=$1
    local test_name=$2

    local reference_file="references/${test_file#corec/}"
    reference_file="${reference_file%.corec}.output"

    if [ ! -f $reference_file ]; then
        echo -e "   ${RED}Reference file $reference_file not found.${NC}"
        return 1
    fi

    diff output.txt "$reference_file" > diff_result_$test_name.txt

    if [ ! -s diff_result.txt ]; then
        echo -e "   ${GREEN}Test $test_name passed.${NC}"
        rm -f diff_result_$test_name.txt output.txt output.s
    else
        echo "   ${RED}Test $test_name failed. See diff_result_$test_name.txt for details.${NC}"
        return 1
    fi
}

echo "- Tests avec erreurs"
find corec -type d -name 'err_*' -print | while read -r dir; do
    echo " > $dir"
    find "$dir" -type f -name '*.corec' -print | while read -r test_file; do
        test_name=$(basename "$test_file" .corec)
        ./cmat "$test_file" 2> output.txt

        if ! run_test "$test_file" "$test_name"; then
            exit 1
        fi
    done
done

echo "- Tests sans erreurs"
find corec -type d -name 'err_*' -prune -o -type f -name '*.corec' -print | while read -r test_file; do
    current_dir=$(dirname "$test_file")
    if [[ $current_dir != $prev_dir ]]; then
        echo " > $current_dir"
        prev_dir=$current_dir
    fi

    if [[ $test_file != corec/**/err_* ]]; then
        test_name=$(basename "$test_file" .corec)
        ./cmat "$test_file"
        java -jar ../ressources/Mars4_5.jar output.s | tail -n +3 > output.txt

        if ! run_test "$test_file" "$test_name"; then
            exit 1
        fi
    fi
done

make clean