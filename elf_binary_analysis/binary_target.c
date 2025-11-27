/*
 * Sample Binary for Reverse Engineering Analysis
 * 
 * This program demonstrates various control flow structures,
 * memory operations, and I/O operations for analysis using
 * objdump, strace, and gdb.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Function prototypes
int add_numbers(int a, int b);
int multiply_numbers(int a, int b);
void process_array(int *arr, int size);
char* allocate_string(const char* input);
void write_to_file(const char* filename, const char* data);
int read_from_file(const char* filename);

/* 
 * Simple addition function
 * Demonstrates basic arithmetic and function calls
 */
int add_numbers(int a, int b) {
    return a + b;
}

/*
 * Multiplication with conditional logic
 * Demonstrates conditional branching
 */
int multiply_numbers(int a, int b) {
    if (a == 0 || b == 0) {
        return 0;  // Conditional jump example
    }
    return a * b;
}

/*
 * Process an array with a loop
 * Demonstrates loop structures and array access
 */
void process_array(int *arr, int size) {
    int sum = 0;
    
    // Loop structure for objdump analysis
    for (int i = 0; i < size; i++) {
        sum += arr[i];
        
        // Conditional inside loop
        if (arr[i] > 10) {
            printf("Found large value: %d\n", arr[i]);
        }
    }
    
    printf("Array sum: %d\n", sum);
}

/*
 * Dynamic memory allocation
 * Demonstrates heap memory operations (malloc/free)
 */
char* allocate_string(const char* input) {
    // Memory allocation - will show up in strace
    char* result = (char*)malloc(strlen(input) + 1);
    
    if (result == NULL) {
        fprintf(stderr, "Memory allocation failed\n");
        return NULL;
    }
    
    strcpy(result, input);
    return result;
}

/*
 * File write operation
 * Demonstrates file I/O system calls
 */
void write_to_file(const char* filename, const char* data) {
    FILE *fp = fopen(filename, "w");
    
    if (fp == NULL) {
        perror("Error opening file for writing");
        return;
    }
    
    fprintf(fp, "%s", data);
    fclose(fp);
    
    printf("Data written to %s\n", filename);
}

/*
 * File read operation
 * Demonstrates file reading system calls
 */
int read_from_file(const char* filename) {
    FILE *fp = fopen(filename, "r");
    char buffer[256];
    
    if (fp == NULL) {
        perror("Error opening file for reading");
        return -1;
    }
    
    while (fgets(buffer, sizeof(buffer), fp) != NULL) {
        printf("Read: %s", buffer);
    }
    
    fclose(fp);
    return 0;
}

/*
 * Main function demonstrating various operations
 */
int main(int argc, char *argv[]) {
    printf("=== Sample Binary for Reverse Engineering ===\n\n");
    
    // Arithmetic operations
    int x = 5, y = 10;
    int sum = add_numbers(x, y);
    int product = multiply_numbers(x, y);
    
    printf("Addition: %d + %d = %d\n", x, y, sum);
    printf("Multiplication: %d * %d = %d\n", x, y, product);
    
    // Array processing
    int numbers[] = {3, 7, 12, 5, 18, 9};
    int size = sizeof(numbers) / sizeof(numbers[0]);
    printf("\nProcessing array of %d elements:\n", size);
    process_array(numbers, size);
    
    // Dynamic memory allocation
    printf("\nDynamic memory allocation:\n");
    char* message = allocate_string("Hello from heap memory!");
    if (message != NULL) {
        printf("Allocated string: %s\n", message);
        free(message);  // Free heap memory
    }
    
    // File I/O operations
    printf("\nFile I/O operations:\n");
    const char* test_file = "test_output.txt";
    const char* test_data = "This is test data for reverse engineering analysis.\n";
    
    write_to_file(test_file, test_data);
    read_from_file(test_file);
    
    // Conditional branching example
    if (argc > 1) {
        printf("\nCommand line argument provided: %s\n", argv[1]);
    } else {
        printf("\nNo command line arguments provided.\n");
    }
    
    printf("\n=== Program execution completed ===\n");
    
    return 0;
}
