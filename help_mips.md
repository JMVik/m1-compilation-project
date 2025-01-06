# Help mips

## Sommaire
- [Instructions](#instructions)
- [Assignation sur une variable](#assignation-sur-une-variable)
- [Appel de function](#appel-de-function)
- [Itération](#itération)
- [Multiple itérations](#multiple-itérations)
- [Tableaux](#tableaux)
- [Conditions](#conditions)

## Instructions
* `add regA, regB, regC` effectue l'addition regA = regB + regC
    - `add $v0, $a0, $a1` $v0 = $a0 + $a1
* `ble regA, regB, label` effectue un jump vers le label si regA <= regB
    - `ble $a0, $a1, loop` effectue un jump vers loop si $a0 <= $a1
* `bgt regA, regB, label` effectue un jump vers le label si regA > regB
    - `bgt $a0, $a1, loop` effectue un jump vers loop si $a0 > $a1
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

## Assignation sur une variable
```mips
la $t0, res # Charge l'adresse de res dans $t0
li $t1, 5   # Charge la valeur 5 dans $t1
sw $t1, res # Stocke le contenu de $t1 dans res
```

## Syscall
On peut faire appel à des méthodes système en mettant le code la fonction dans le registre **$v0** et les arguments dans les registres **$a0**-**$a4** ou **$f12**.
```mips
li $v0, 1 # 1 est le code d'appel pour print_int
li $a0, 5 # On charge 5 dans $a0 pour le paser en paramètre
syscall   # On demande un appel système
```

## Appel de function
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

## Itération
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

## Multiple itérations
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

## Tableaux
Les tableaux se déclarent dans le segment data de la manière suivante :
```mips
.data
array: .space 40 # 40 octets donc pour 10 éléments de 4 octets par exemple
```

Si on ne connait pas la taille du tableau à l'avance il faut faire un "malloc" : 
```mips
.data
array_ptr: .word 0    # On déclare un pointeur de tableau
main:
    li $v0, 9         # On met le code pour sbrk (= malloc) dans $v0
    li $a0, 40        # On met dans $a0 le nombre d'octets que l'on veut allouer
    syscall           # Appel système, l'adresse est dans $v0
    sw $v0, array_ptr # On sauvegarder le résultat dans la variable array_ptr
```

Pour accéder aux éléments du tableau il faut utiliser le principe suivante :\
`Adresse = adresse de base + index * taille d'un élément`.
```mips
lw $t0, array_ptr # Si déclaration d'un tableau avec une taille inconnue
la $t0, array     # Si déclaration d'un tableau avec une taille connue

li $t1, 3         # $t1 contient l'index = 3
li $t2, 4         # $t2 contient la taille d'un élément
mul $t3, $t1, $t2 # $t3 = index * taille
add $t4, $t0, $t3 # $t4 = adresse de array[index]
l.s $f0, 0($t5)   # $f0 = array[index]
s.s $f0, 0($t5)   # array[index] = $f0
```

Pour les tableaux multi-dimensionnel on peut stocker les éléments d'une ligne consécutivement en mémoire et faire le calcul de l'index.\
Pour un tableau 2D tab\[m\]\[n\] ou l'on veut accéder à la case tab\[i\]\[j\] :\
`Adresse = adresse de base + ((i * n) + j) * taille d'un élément`.\
Et pour un tableau 3D tab\[m\]\[n\]\[o\] ou l'on veut accéder à la case tab\[i\]\[j\]\[k\]:\
`Adresse = adresse de base + ((i * n * o) + (j * o) + k) * taille d'un élément`\
[La formule générale](https://en.wikipedia.org/wiki/Row-_and_column-major_order#Address_calculation_in_general) est relativement simple.

## Conditions
Exemple de condition : `N == 5 ? A : B` avec A et B qui sont des blocs d'instructions.
```mips
func:
    lw $a0, N                    # On charge N dans $a0
    li $a1, 5                    # On charge 5 dans $a1
    beq $a0, $a1, func_condtrue0 # On effectue la comparaison
    j func_condfalse0           
func_condtrue0:              
    ...                          # A
    j func_endcond0 
func_condfalse0:      
    ...                          # B     
func_end_cond0:                  # Label pour la fin de la condition
    ...                          # Suite
```

Exemple de condition à deux étages : `N == 5 ? {N > 6 ? A : B} : {N == 6 ? C : D}` avec A, B, C et D qui sont des blocs d'instructions.
```mips
func:
    lw $a0, N                    # On charge N dans $a0
    li $a1, 5                    # On charge 5 dans $a1
    beq $a0, $a1, func_condtrue0 # On effectue la première comparaison
    j func_condfalse0

func_condtrue0:
    lw $a0, N                    # On charge N dans $a0
    li $a1, 6                    # On charge 6 dans $a1
    bgt $a0, $a1, func_condtrue1 # On effectue la deuxième comparaison
    j func_condfalse1
func_condtrue1:
    ...                          # A
    j func_endcond1
func_condfalse1:
    ...                          # B
func_endcond1:
    j func_endcond0 

func_condfalse0:
    lw $a0, N                    # On charge N dans $a0
    li $a1, 6                    # On charge 6 dans $a1
    beq $a0, $a1, func_condtrue2 # On effectue la troisième comparaison
    j func_condfalse2
func_condtrue2:       
    ...                          # C
    j func_endcond2
func_condfalse2:
    ...                          # D
func_endcond2:

func_endcond0:
    ...                          # Suite

```