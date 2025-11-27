/*
 * ARM64 Assembly Program: Sensor Log Reader
 * 
 * This program reads sensor_log.txt and counts all lines including empty ones.
 * 
 * Architecture: ARM64 (AArch64) for Apple Silicon macOS
 * Build: clang -o sensor_reader sensor_reader.s
 */

.global _main
.align 2

/* Data Section */
.data

filename:
    .asciz "sensor_log.txt"

msg_prefix:
    .asciz "Total sensor readings: "

newline:
    .asciz "\n"

/* BSS Section - Uninitialized Data */
.section __DATA,__bss
.align 3
buffer:
    .space 4096        /* 4KB buffer */

/* Code Section */
.text

_main:
    /* Save frame pointer and link register */
    sub sp, sp, #32
    stp x29, x30, [sp, #16]
    add x29, sp, #16
    
    /* STEP 1: Open file - open(filename, O_RDONLY, 0) */
    adrp x0, filename@PAGE
    add x0, x0, filename@PAGEOFF
    mov x1, #0           /* O_RDONLY */
    mov x2, #0
    mov x16, #5          /* SYS_open = 5 (BSD numbering) */
    svc #0x80            /* BSD-style syscall */
    
    /* Check if open succeeded (fd >= 0) */
    cmp x0, #0
    b.lt error_exit
    mov x19, x0          /* Save file descriptor in callee-saved register */
    
    /* STEP 2: Read file - read(fd, buffer, size) */
    mov x0, x19          /* fd */
    adrp x1, buffer@PAGE
    add x1, x1, buffer@PAGEOFF
    mov x2, #4096
    mov x16, #3          /* SYS_read = 3 */
    svc #0x80
    
    mov x20, x0          /* Save bytes read */
    
    /* STEP 3: Close file - close(fd) */
    mov x0, x19
    mov x16, #6          /* SYS_close = 6 */
    svc #0x80
    
    /* STEP 4: Count lines */
    adrp x1, buffer@PAGE
    add x1, x1, buffer@PAGEOFF    /* x1 = buffer */
    mov x2, x20                    /* x2 = bytes read */
    mov x3, #0                     /* x3 = index */
    mov x4, #0                     /* x4 = line count */
    
    /* If empty file, line count = 0 */
    cmp x2, #0
    b.eq print_count
    
    /* Start with 1 line (first line always exists if file not empty) */
    mov x4, #1
    
count_loop:
    cmp x3, x2
    b.ge print_count
    
    ldrb w5, [x1, x3]    /* Load byte */
    cmp w5, #10          /* Check for '\n' (ASCII 10) */
    b.ne no_newline
    add x4, x4, #1       /* Increment count */
    
no_newline:
    add x3, x3, #1
    b count_loop
    
print_count:
    /* Print prefix message */
    mov x0, #1           /* stdout */
    adrp x1, msg_prefix@PAGE
    add x1, x1, msg_prefix@PAGEOFF
    mov x2, #23
    mov x16, #4          /* SYS_write = 4 */
    svc #0x80
    
    /* Convert number to ASCII and print */
    mov x21, x4          /* Copy count */
    sub sp, sp, #16      /* Space for digits */
    mov x22, sp          /* Digit buffer pointer */
    mov x23, #0          /* Digit counter */
    
    /* Handle zero case */
    cmp x21, #0
    b.ne extract_digits
    mov w5, #'0'
    strb w5, [x22]
    mov x23, #1
    b write_digits
    
extract_digits:
    cmp x21, #0
    b.eq reverse_buffer
    
    /* Get remainder: digit = num % 10 */
    mov x5, #10
    udiv x6, x21, x5     /* quotient */
    msub x7, x6, x5, x21 /* remainder */
    add w7, w7, #'0'     /* Convert to ASCII */
    strb w7, [x22, x23]  /* Store digit */
    add x23, x23, #1
    mov x21, x6          /* num = quotient */
    b extract_digits
    
reverse_buffer:
    /* Reverse the digits */
    mov x5, #0           /* left */
    sub x6, x23, #1      /* right */
    
rev_loop:
    cmp x5, x6
    b.ge write_digits
    ldrb w7, [x22, x5]
    ldrb w8, [x22, x6]
    strb w8, [x22, x5]
    strb w7, [x22, x6]
    add x5, x5, #1
    sub x6, x6, #1
    b rev_loop
    
write_digits:
    mov x0, #1
    mov x1, x22
    mov x2, x23
    mov x16, #4
    svc #0x80
    
    add sp, sp, #16      /* Cleanup digit buffer */
    
    /* Print newline */
    mov x0, #1
    adrp x1, newline@PAGE
    add x1, x1, newline@PAGEOFF
    mov x2, #1
    mov x16, #4
    svc #0x80
    
    mov x0, #0           /* Success */
    b exit_program
    
error_exit:
    mov x0, #1           /* Error code */
    
exit_program:
    ldp x29, x30, [sp, #16]
    add sp, sp, #32
    mov x16, #1          /* SYS_exit = 1 */
    svc #0x80
