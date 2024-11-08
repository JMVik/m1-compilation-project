.data
chaine: .asciiz "Hello, World!"

.text
.globl main

main:
    la $a0, chaine
    li $v0, 4
    syscall
    li $v0, 10
    syscall
