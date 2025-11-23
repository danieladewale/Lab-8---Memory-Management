#define _GNU_SOURCE
#include<stdio.h>
#include<unistd.h>
#include<stdlib.h>
#include<errno.h>

#include "util.h"
#include "list.h"

/**
 * parse_file - Parses input file containing memory operations
 * @f: File pointer to the input file
 * @input: 2D array to store parsed operations [pid][size]
 * @n: Pointer to counter for number of operations parsed
 * @PARTITION_SIZE: Pointer to store the initial memory partition size
 * 
 * File Format:
 * Line 1: Total memory partition size (integer)
 * Subsequent lines: Two integers per line
 *   - First integer: PID (positive = allocate, negative = deallocate, -99999 = coalesce)
 *   - Second integer: Size in bytes (for allocation) or ignored (for deallocation/coalesce)
 * 
 * Examples:
 *   "100" → PARTITION_SIZE = 100 bytes
 *   "1 20" → Allocate 20 bytes to PID 1
 *   "-1 0" → Deallocate memory from PID 1
 *   "-99999 0" → Coalesce/compact free memory
 * 
 * The input array is populated with [PID][SIZE] pairs, and *n is incremented
 * for each operation parsed. The calling function uses these values to simulate
 * the memory management operations in sequence.
 * 
 * CAUTION: You need to free up the space that is allocated by this function
 */
void parse_file(FILE * f, int input[][2], int *n, int *PARTITION_SIZE)
{
  // Step 1: Read the initial partition size from first line of file
  // This defines the total memory available for allocation
  fscanf(f,"%d\n", PARTITION_SIZE);
  printf("PARTITION_SIZE = %d\n", *PARTITION_SIZE);
  
  // Step 2: Read all subsequent lines containing memory operations
  // Each line contains two integers: [operation_code] [parameter]
  // Continue until end of file is reached
  while (!feof(f)) {
    // Parse one operation: store PID/code in input[*n][0], size/param in input[*n][1]
    fscanf(f, "%d %d\n", &input[*n][0], &input[*n][1]);
    
    // Optional debug output (currently commented out):
    // - Positive PID → allocation request
    // - Negative PID → deallocation request (use absolute value for actual PID)
    // - -99999 → coalesce/compact operation
    /*
    if(input[*n][0] != -99999 && input[*n][0] > 0)
        printf("PID=%d ALLOCATE=%dbytes\n", input[*n][0], input[*n][1]);
    else if (input[*n][0] != -99999 && input[*n][0] < 0)
        printf("DEALLOCATED PROC = %d\n", abs(input[*n][0]));
    else
        printf("COALESCE\n");
    */
    
    // Increment operation counter for next iteration
    *n += 1;
  }
}
