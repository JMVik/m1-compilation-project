.data
result: .word 0  # Variable pour stocker le résultat

.text
.globl main

# Programme principal
main:
    li $a0, 5          # Charger 5 dans $a0
    li $a1, 10         # Charger 10 dans $a1
    jal add_numbers    # Appeler la fonction add_numbers
    sw $v0, result     # Stocker le résultat dans la variable result

    lw $a0, result     # Charger le résultat dans $a0
    li $v0, 1          # Code de service pour print int
    syscall

    # Terminer le programme
    li $v0, 10         # Code de service pour terminer le programme
    syscall

# Fonction addition
add_numbers:
    add $v0, $a0, $a1  # $v0 = $a0 + $a1
    jr $ra             # Retour à l'appelant