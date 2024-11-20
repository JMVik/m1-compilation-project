LEX_FILE="../../lex_analyzer.l"
C_FILE="lex.yy.c"
YYSTYPE_FILE="../../yystype.h"
SYMBTAB_FILE="../../symbtab.c"
WORDTOKEN_FILE="../../wordtoken.c"
MAIN_TEST_FILE="main.c"
LEX_EXEC="./lexer"

INPUT_DIR="../../ressources/Corec"
EXPECTED_DIR="references"
OUTPUT_DIR="output"

echo "Compilation de l'analyseur lexical..."
flex "$LEX_FILE" && gcc "$C_FILE" "$YYSTYPE_FILE" "$SYMBTAB_FILE" "$WORDTOKEN_FILE" "$MAIN_TEST_FILE" -DTEST -lfl -o "$LEX_EXEC"

if [ $? -ne 0 ]; then
    echo "Erreur : La compilation a échoué."
    exit 1
fi
echo "Compilation réussie."

mkdir -p "$OUTPUT_DIR"

total_tests=0
passed_tests=0

tested_files="../../ressources/Corec/2mm.corec ../../ressources/Corec/Fact.corec ../../ressources/Corec/Fibonacci.corec"

for input_file in $tested_files; do
    test_name=$(basename "$input_file" .corec)
    expected_file="$EXPECTED_DIR/output_$test_name"
    output_file="$OUTPUT_DIR/$test_name.out"
    
    $LEX_EXEC < "$input_file" > "$output_file"
    
    if diff -q "$output_file" "$expected_file" > /dev/null; then
        echo "Test $test_name: PASS"
        passed_tests=$((passed_tests + 1))
    else
        echo "Test $test_name: FAIL"
        echo "Différence:"
        diff "$output_file" "$expected_file"
    fi
    
    total_tests=$((total_tests + 1))
done

echo "Résultats des tests : $passed_tests / $total_tests réussis."

echo "Nettoyage des fichiers générés..."
rm -f "$C_FILE" "$LEX_EXEC"

if [ "$passed_tests" -eq "$total_tests" ]; then
    exit 0
else
    exit 1
fi