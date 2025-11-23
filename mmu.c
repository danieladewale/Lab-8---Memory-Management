#include <stdlib.h>
#include <ctype.h>
#include <string.h>
#include "list.h"
#include "util.h"

/**
 * TOUPPER - Converts a string to uppercase in-place
 * @arr: The string to convert
 * 
 * This helper function normalizes command-line policy arguments to uppercase
 * (e.g., "-f" becomes "-F", "-bestfit" becomes "-BESTFIT") enabling
 * case-insensitive policy selection during argument parsing.
 * 
 * Implementation note: Uses strlen() in loop condition which could be
 * optimized by caching the length, but is acceptable for short CLI args.
 */
void TOUPPER(char * arr){
    // Iterate through each character and convert to uppercase using toupper()
    for(int i = 0; i < strlen(arr); i++){
        arr[i] = toupper(arr[i]);
    }
}

/**
 * get_input - Parses command line arguments and input file
 * @args: Command line argument array (argv)
 * @input: 2D array to store parsed allocation/deallocation requests
 * @n: Pointer to store number of operations parsed
 * @size: Pointer to store initial partition size
 * @policy: Pointer to store selected memory management policy
 * 
 * Reads the input file specified in args[1], parses the partition size
 * and all memory operations, then validates and sets the policy from args[2].
 * 
 * Policy codes: 1 = FIFO/First-Fit, 2 = Best-Fit, 3 = Worst-Fit
 */
void get_input(char *args[], int input[][2], int *n, int *size, int *policy) 
{
    // Attempt to open input file, exit gracefully if invalid
    FILE *input_file = fopen(args[1], "r");
    if (!input_file) {
        fprintf(stderr, "Error: Invalid filepath\n");
        fflush(stdout);
        exit(0);
    }

    // Parse file contents into input array
    parse_file(input_file, input, n, size);
  
    fclose(input_file);
  
    // Normalize policy argument to uppercase for comparison
    TOUPPER(args[2]);
  
    // Match policy argument to policy code (1=FIFO, 2=BESTFIT, 3=WORSTFIT)
    if((strcmp(args[2],"-F") == 0) || (strcmp(args[2],"-FIFO") == 0))
        *policy = 1;
    else if((strcmp(args[2],"-B") == 0) || (strcmp(args[2],"-BESTFIT") == 0))
        *policy = 2;
    else if((strcmp(args[2],"-W") == 0) || (strcmp(args[2],"-WORSTFIT") == 0))
        *policy = 3;
    else {
       // Invalid policy argument - print usage and exit
       printf("usage: ./mmu <input file> -{F | B | W }  \n(F=FIFO | B=BESTFIT | W-WORSTFIT)\n");
       exit(1);
    }
        
}

/**
 * allocate_memory - Allocates a block of memory to a process
 * @freelist: List of available free memory blocks
 * @alloclist: List of currently allocated memory blocks
 * @pid: Process ID requesting memory
 * @blocksize: Size of memory block needed
 * @policy: Memory allocation policy (1=FIFO, 2=BESTFIT, 3=WORSTFIT)
 * 
 * Finds a suitable free block based on the policy, splits it if necessary,
 * allocates the requested portion to the process, and returns any remaining
 * fragment back to the free list according to the policy.
 * 
 * FIFO: Uses first block that fits (adds fragments to back of list)
 * BESTFIT: Uses smallest block that fits (maintains ascending size order)
 * WORSTFIT: Uses largest block that fits (maintains descending size order)
 */
void allocate_memory(list_t * freelist, list_t * alloclist, int pid, int blocksize, int policy) {
    // Step 1: Verify a free block exists with sufficient size (end - start + 1 >= blocksize)
    if (!list_is_in_by_size(freelist, blocksize)) {
        printf("Error: Memory Allocation %d blocks\n", blocksize);
        return;
    }
    
    // Step 2: Find index of first suitable block based on policy
    // Note: For FIFO, this returns first block >= blocksize
    //       For BESTFIT, list is sorted ascending so returns smallest fit
    //       For WORSTFIT, list is sorted descending so returns largest fit
    int index = list_get_index_of_by_Size(freelist, blocksize);
    
    // Step 3: Remove the selected block from free list
    block_t *blk = list_remove_at_index(freelist, index);
    
    // Save original end address before modification (needed for fragment calculation)
    int original_end = blk->end;
    
    // Step 4: Assign block to requesting process
    blk->pid = pid;
    
    // Step 5: Resize block to exact requested size
    // Block now spans [start, start + blocksize - 1]
    blk->end = blk->start + blocksize - 1;
    
    // Step 6: Add allocated block to ALLOC_LIST in ascending address order
    // This maintains sorted order for efficient lookups and printing
    list_add_ascending_by_address(alloclist, blk);
    
    // Step 7: Handle remaining memory fragment (if any exists)
    // Fragment exists if allocated block doesn't consume entire original block
    if (blk->end < original_end) {
        // Allocate new block structure for the fragment
        block_t *fragment = malloc(sizeof(block_t));
        
        // Mark fragment as free (pid = 0)
        fragment->pid = 0;
        
        // Fragment starts immediately after allocated block
        fragment->start = blk->end + 1;
        
        // Fragment extends to original block's end
        fragment->end = original_end;
        
        // Return fragment to FREE_LIST according to policy:
        if (policy == 1) {
            // FIFO: Add to back (maintains insertion order for "first fit")
            list_add_to_back(freelist, fragment);
        } else if (policy == 2) {
            // BESTFIT: Add in ascending size order (smallest first)
            list_add_ascending_by_blocksize(freelist, fragment);
        } else if (policy == 3) {
            // WORSTFIT: Add in descending size order (largest first)
            list_add_descending_by_blocksize(freelist, fragment);
        }
    }
    // Note: If blk->end == original_end, no fragment exists - entire block was used
}

/**
 * deallocate_memory - Frees memory allocated to a process
 * @alloclist: List of currently allocated memory blocks
 * @freelist: List of available free memory blocks
 * @pid: Process ID whose memory should be freed
 * @policy: Memory management policy (determines free list ordering)
 * 
 * Locates the block allocated to the given PID, removes it from the
 * allocated list, marks it as free (pid=0), and returns it to the
 * free list according to the active policy.
 * 
 * The freed block is NOT automatically coalesced - coalescing requires
 * an explicit COALESCE operation.
 */
void deallocate_memory(list_t * alloclist, list_t * freelist, int pid, int policy) { 
    // Step 1: Verify the PID has an allocated block
    if (!list_is_in_by_pid(alloclist, pid)) {
        printf("Error: Can't locate Memory Used by PID: %d\n", pid);
        return;
    }
    
    // Step 2: Find and remove the block from allocated list
    int index = list_get_index_of_by_Pid(alloclist, pid);
    block_t *blk = list_remove_at_index(alloclist, index);
    
    // Step 3: Mark block as free by setting pid back to 0
    blk->pid = 0;
    
    // Step 4: Return block to FREE_LIST according to policy
    // The ordering strategy matches how fragments are added during allocation
    if (policy == 1) {
        // FIFO: Add to back of list
        list_add_to_back(freelist, blk);
    } else if (policy == 2) {
        // BESTFIT: Maintain ascending size order
        list_add_ascending_by_blocksize(freelist, blk);
    } else if (policy == 3) {
        // WORSTFIT: Maintain descending size order
        list_add_descending_by_blocksize(freelist, blk);
    }
}

/**
 * coalese_memory - Merges adjacent free memory blocks
 * @list: List of free memory blocks (possibly unsorted)
 * 
 * Returns: New list with adjacent blocks merged
 * 
 * This function performs memory compaction by:
 * 1. Sorting all free blocks by address (ascending)
 * 2. Merging physically adjacent blocks into single larger blocks
 * 
 * Two blocks are adjacent if prev.end + 1 == next.start
 * When merged, the resulting block spans [prev.start, next.end]
 * 
 * Note: The original list is emptied (all nodes removed and re-added to temp_list)
 */
list_t* coalese_memory(list_t * list){
    // Create temporary list to hold sorted blocks
    list_t *temp_list = list_alloc();
    block_t *blk;
  
    // Step 1: Remove all blocks from original list and insert into temp_list
    // in ascending order by start address. This sorts the free blocks.
    while((blk = list_remove_from_front(list)) != NULL) {
        list_add_ascending_by_address(temp_list, blk);
    }
  
    // Step 2: Merge physically adjacent blocks in the now-sorted list
    // list_coalese_nodes() walks through sorted list and combines blocks
    // where prev.end + 1 == current.start, extending prev.end to current.end
    list_coalese_nodes(temp_list);
        
    return temp_list;
}

/**
 * print_list - Displays all blocks in a list with formatting
 * @list: The list to print (free or allocated)
 * @message: Header message to display before list contents
 * 
 * Prints each block showing:
 * - Block index
 * - START address
 * - END address
 * - PID (only for allocated blocks, where pid != 0)
 */
void print_list(list_t * list, char * message){
    node_t *current = list->head;
    block_t *blk;
    int i = 0;
  
    printf("%s:\n", message);
  
    // Traverse list and print each block's details
    while(current != NULL){
        blk = current->blk;
        printf("Block %d:\t START: %d\t END: %d", i, blk->start, blk->end);
      
        // Only display PID for allocated blocks (free blocks have pid=0)
        if(blk->pid != 0)
            printf("\t PID: %d\n", blk->pid);
        else  
            printf("\n");
      
        current = current->next;
        i += 1;
    }
}

/* DO NOT MODIFY */
int main(int argc, char *argv[]) 
{
   int PARTITION_SIZE, inputdata[200][2], N = 0, Memory_Mgt_Policy;
  
   list_t *FREE_LIST = list_alloc();   // list that holds all free blocks (PID is always zero)
   list_t *ALLOC_LIST = list_alloc();  // list that holds all allocated blocks
   int i;
  
   if(argc != 3) {
       printf("usage: ./mmu <input file> -{F | B | W }  \n(F=FIFO | B=BESTFIT | W-WORSTFIT)\n");
       exit(1);
   }
  
   get_input(argv, inputdata, &N, &PARTITION_SIZE, &Memory_Mgt_Policy);
  
   // Allocated the initial partition of size PARTITION_SIZE
   
   block_t * partition = malloc(sizeof(block_t));   // create the partition meta data
   partition->start = 0;
   partition->end = PARTITION_SIZE + partition->start - 1;
                                   
   list_add_to_front(FREE_LIST, partition);          // add partition to free list
                                   
   for(i = 0; i < N; i++) // loop through all the input data and simulate a memory management policy
   {
       printf("************************\n");
       if(inputdata[i][0] != -99999 && inputdata[i][0] > 0) {
             printf("ALLOCATE: %d FROM PID: %d\n", inputdata[i][1], inputdata[i][0]);
             allocate_memory(FREE_LIST, ALLOC_LIST, inputdata[i][0], inputdata[i][1], Memory_Mgt_Policy);
       }
       else if (inputdata[i][0] != -99999 && inputdata[i][0] < 0) {
             printf("DEALLOCATE MEM: PID %d\n", abs(inputdata[i][0]));
             deallocate_memory(ALLOC_LIST, FREE_LIST, abs(inputdata[i][0]), Memory_Mgt_Policy);
       }
       else {
             printf("COALESCE/COMPACT\n");
             FREE_LIST = coalese_memory(FREE_LIST);
       }   
     
       printf("************************\n");
       print_list(FREE_LIST, "Free Memory");
       print_list(ALLOC_LIST,"\nAllocated Memory");
       printf("\n\n");
   }
  
   list_free(FREE_LIST);
   list_free(ALLOC_LIST);
  
   return 0;
}
