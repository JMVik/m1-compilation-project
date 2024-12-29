# Help mips

## Instructions
* `add regA, regB, regC` effectue l'addition regA = regB + regC
    - `add $v0, $a0, $a1` $v0 = $a0 + $a1
* `ble regA, regB, label` effectue un jump vers le label si regA <= regB
    - `ble $a0, $a1, loop` effectue un jump vers loop si $a0 <= $a1
* `bgt regA, regB, label` effectue un jump vers le label si regA > regB
    - `bgt $a0, $a1, loop` effectue un jump vers loop si regA > regB
* `div regA, regB, regC` effectue la division regA = regB / regC
    - `div $a0, $a0, $t1` $a0 = $a0 / $t1
* `jr reg` effectue un saut vers l'adresse contenu dans reg
    - `jr $ra` effectue un saut vers l'adresse contenu dans $ra
* `la reg, addr` charge l'adresse dans reg
    - `la $a0, str1` charge l'adresse de str1 dans $a0
* `li reg, imm` met la valeur imm dans reg 
    - `li $v0, 5` met 5 dans le registre $v0
* `lw reg, addr` charge le contenu de addr dans reg
    - `lw $a0, res` charge le contenu de res dans $a0
* `mul regA, regB, regC` effectue la multiplication regA = regB * regC
    - `mul $a0, $a0, $t0` $a0 = $a0 * $t0
* `move regA, regB` déplace le contenu de regB dans regA
    - `move $a0, $a1` déplace le contenu de $a1 dans $a0
* `sw reg, addr` stocke le contenu de reg à l'addr
    - `sw $v0, res` stocke le contenu de $v0 dans res

## Exemples
### Assignation sur une variable
```mips
la $t0, res # Charge l'adresse de res dans $t0
li $t1, 5   # Charge la valeur 5 dans $t1
sw $t1, res # Stocke le contenu de $t1 dans res
```

### Appel de function
- Paramètres via registres : **$a0**, **$a1**, **$a2** et **$a3**.
- Retour via registres : **$v0** et **$v1**.
```mips
main:
    li $a0, 5   # Charge 5 dans $a0
    li $a1, 10  # Charge 10 dans $a1
    jal sum     # Appel la fonction sum, rempli registre $ra
    ...         # Suite

sum: # Déclaration d'un bout de fonction
    add $v0, $a0, $a1  # $v0 = $a0 + $a1
    jr $ra             # Permet de retourner à l'endroit juste après l'appel
```

### Itération
Exemple pour une itération i in [E1..E2], E1 et E2 sont deux expresions.
```mips
.data
i: .word 0                  # 1) déclarer i
main:
    $a0 = 'eval E1'         # 2) évaluer l'expression de départ de l'itération dans $a0
    sw $a0, i               # 3) sauvegarder la valeur
loop_main0:                 # 4) déclarer le début de la loop
    lw $a0, i               # 5) charger i dans $a0
    $a1 = 'eval E2'         # 6) évaluer l'expression de fin de l'itération dans $a1
    bgt $a0, $a1, end_main0 # 7) si i > E2 alors c'est la fin de la boucle
    ...                     # 8) exec la partie principale de la loop (Rec)
    lw $a0, i               # 9) chargé i dans un registre
    addi $a0, $a0, 1        # 10) i++
    sw $a0, i               # 11) sauvegarder la valeur
    j loop_main0            # 12) jump sur loop_main0
end_main0:                  # 13) déclarer fin de boucle
    ...                     # 14) fin de la méthode
```

### Multiple itérations
Exemple pour deux itérations i in [E1...E2], k in [E3..E4]
```mips
.data
i: .word 0
k: .word 0
main:
    $a0 = 'eval E1'
    sw $a0, i
loop_main0:
    lw $a0, i
    $a1 = 'eval E2'
    bgt $a0, $a1, end_main0
    $a0 = 'eval E3'
    sw $a0, k
loop_main1:
    lw $a0, k
    $a1 = 'eval E4'
    bgt $a0, $a1, end_main1
    ... # Rec
    lw $a0, k
    addi $a0, $a0, 1
    sw $a0, k
    j loop_main1
end_main1:
    lw $a0, i
    addi $a0, $a0, 1
    sw $a0, i
    j loop_main0
end_main0:
    ... # Fin de la méthode    
```