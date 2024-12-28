# Help mips

## Instructions
* `add regA, regB, regC` effectue l'addition regA = regB + regC
    - `add $v0, $a0, $a1` $v0 = $a0 + $a1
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
* `sw reg, addr` stocke le contenu de reg à l'addr
    - `sw $v0, res` stocke le contenu de $v0 dans res

## Exemples
### Assignation sur une variable
```mips
la $t0, res    # Charge l'adresse de res dans $t0
li $t1, 5      # Charge la valeur 5 dans $t1
sw $t1, 0($t0) # Stocke le contenu de $t1 dans l'adresse pointé par $t0
# Il est obligatoire d'utiliser 0($t0) pour bien préciser une adresse avec un offset de 0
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