// list/list.c
// 
// Implementation for linked list with specialized functions for memory management

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "list.h"

/**
 * list_alloc - Allocates and initializes a new empty list
 * Returns: Pointer to newly allocated list structure
 */
list_t *list_alloc() { 
  list_t* list = (list_t*)malloc(sizeof(list_t));
  list->head = NULL;
  return list; 
}

/**
 * node_alloc - Allocates and initializes a new node
 * @blk: Pointer to memory block to store in this node
 * Returns: Pointer to newly allocated node
 */
node_t *node_alloc(block_t *blk) {   
  node_t* node = malloc(sizeof(node_t));
  node->next = NULL;
  node->blk = blk;
  return node; 
}

/**
 * list_free - Frees the list structure itself
 * @l: List to free
 * 
 * Note: This only frees the list structure, not the nodes or blocks
 * All nodes should be removed before calling this function
 */
void list_free(list_t *l){
  free(l);
  return;
}

/**
 * node_free - Frees a node structure
 * @node: Node to free
 * 
 * Note: This only frees the node itself, not the block it points to
 */
void node_free(node_t *node){
  free(node);
  return;
}

/**
 * list_print - Debug function to print list contents
 * @l: List to print
 */
void list_print(list_t *l) {
  node_t *current = l->head;
  block_t *b;
  
  if (current == NULL){
    printf("list is empty\n");
  }
  while (current != NULL){
    b = current->blk;
    printf("PID=%d START:%d END:%d", b->pid, b->start, b->end);
    current = current->next;
  }
}

/**
 * list_length - Returns number of nodes in list
 * @l: List to measure
 * Returns: Number of nodes (0 for empty list)
 */
int list_length(list_t *l) { 
  node_t *current = l->head;
  int i = 0;
  while (current != NULL){
    i++;
    current = current->next;
  }
  
  return i; 
}

/**
 * list_add_to_back - Adds a block to the end of the list
 * @l: List to add to
 * @blk: Block to add
 * 
 * Used by FIFO policy to maintain insertion order
 */
void list_add_to_back(list_t *l, block_t *blk){  
  node_t* newNode = node_alloc(blk);
  newNode->next = NULL;
  if(l->head == NULL){
    l->head = newNode;
  }
  else{
    node_t *current = l->head;
    while(current->next != NULL){
      current = current->next;
    }
    current->next = newNode;
  }
}

/**
 * list_add_to_front - Adds a block to the front of the list
 * @l: List to add to
 * @blk: Block to add
 */
void list_add_to_front(list_t *l, block_t *blk){  
  node_t* newNode = node_alloc(blk);
 
  newNode->next = l->head;
  l->head = newNode;
}

/**
 * list_add_at_index - Adds a block at a specific index
 * @l: List to add to
 * @blk: Block to add
 * @index: Position to insert at (0-based)
 */
void list_add_at_index(list_t *l, block_t *blk, int index){
  int i = 0;
  
  node_t *newNode = node_alloc(blk);
  node_t *current = l->head;

  if(index == 0){
    newNode->next = l->head->next;
    l->head = newNode;
  }
  else if(index > 0){
    while(i < index && current->next != NULL){
      current = current->next;
      i++;
    }
  newNode->next = current->next;
  current->next = newNode;
  }
}

/**
 * list_add_ascending_by_address - Inserts block in address-sorted order
 * @l: List to add to
 * @blk: Block to insert
 * 
 * Maintains list sorted by block START address (ascending).
 * Used for allocated blocks list and during coalescing.
 * 
 * Algorithm:
 * 1. If list empty, add to front
 * 2. Traverse list comparing newblk->start with current->blk->start
 * 3. Insert before the first block with a higher start address
 * 4. If no such block found, add to end
 */
void list_add_ascending_by_address(list_t *l, block_t *newblk){
  node_t *newNode = node_alloc(newblk);
  
  // Empty list - new node becomes head
  if (l->head == NULL) {
    l->head = newNode;
    return;
  }
  
  node_t *current = l->head;
  node_t *prev = NULL;
  
  // Find insertion point: traverse until we find a block with higher start address
  while (current != NULL && newblk->start > current->blk->start) {
    prev = current;
    current = current->next;
  }
  
  // Insert at beginning (new block has lowest address)
  if (prev == NULL) {
    newNode->next = l->head;
    l->head = newNode;
  } else {
    // Insert after prev, before current
    prev->next = newNode;
    newNode->next = current;
  }
}

/**
 * list_add_ascending_by_blocksize - Inserts block in size-sorted order (ascending)
 * @l: List to add to
 * @newblk: Block to insert
 * 
 * Maintains list sorted by block size (smallest first).
 * Used by BESTFIT policy - smallest fitting block is always at front.
 * 
 * Block size = end - start + 1
 * 
 * Algorithm:
 * 1. Calculate size of new block
 * 2. Traverse list comparing sizes
 * 3. Insert before first block with larger or equal size
 */
void list_add_ascending_by_blocksize(list_t *l, block_t *newblk){
  node_t *newNode = node_alloc(newblk);
  int newblk_size = newblk->end - newblk->start + 1;
  
  // Empty list case
  if (l->head == NULL) {
    l->head = newNode;
    return;
  }
  
  node_t *current = l->head;
  node_t *prev = NULL;
  
  // Find insertion point: stop when current block is larger than new block
  while (current != NULL) {
    int curblk_size = current->blk->end - current->blk->start + 1;
    if (newblk_size < curblk_size) {
      break;  // Found position - insert before current
    }
    prev = current;
    current = current->next;
  }
  
  // Insert at appropriate position
  if (prev == NULL) {
    // New smallest block - insert at front
    newNode->next = l->head;
    l->head = newNode;
  } else {
    // Insert in middle or at end
    prev->next = newNode;
    newNode->next = current;
  }
}

/**
 * list_add_descending_by_blocksize - Inserts block in size-sorted order (descending)
 * @l: List to add to
 * @blk: Block to insert
 * 
 * Maintains list sorted by block size (largest first).
 * Used by WORSTFIT policy - largest fitting block is always at front.
 * 
 * Block size = end - start + 1
 * 
 * Algorithm handles three cases:
 * 1. Empty list - add as head
 * 2. Single node - compare sizes and insert before or after
 * 3. Multiple nodes - find insertion point where newblk_size > curblk_size
 */
void list_add_descending_by_blocksize(list_t *l, block_t *blk){
  node_t *current;
  node_t *prev;
  node_t *newNode = node_alloc(blk);
  int newblk_size = blk->end - blk->start + 1;  // Calculate new block size
  int curblk_size;
  
  if(l->head == NULL){
    // Empty list - new node becomes head
    l->head = newNode;
  }
  else{
    prev = current = l->head;
    
    curblk_size = current->blk->end - current->blk->start + 1;
    
    if(current->next == NULL) {  
       // Only one node in list - compare and place accordingly
       if(newblk_size >= curblk_size) {
          // New block is larger or equal - place at front
          newNode->next = l->head;
          l->head = newNode;
       }
       else {
          // New block is smaller - place at back
          current->next = newNode;
          newNode->next = NULL;
       }
    }
    else {  
      // Two or more nodes in list
      if(newblk_size >= curblk_size) {
          // New block is largest - place at front
          newNode->next = l->head;
          l->head = newNode;
       }
       else {
          // Traverse to find insertion point
          // Stop when we find a block smaller than new block
          while(current != NULL && newblk_size <= curblk_size) {
               prev = current;
               current = current->next;
               
               // Update size for comparison (handle end of list)
               if(current != NULL)
                     curblk_size = current->blk->end - current->blk->start + 1;
          }
          // Insert between prev and current
          prev->next = newNode;
          newNode->next = current;
       }
    }
  }
}

/**
 * list_coalese_nodes - Merges physically adjacent free blocks
 * @l: List to coalesce (must be sorted by address ascending)
 * 
 * Prerequisite: List MUST be sorted by start address in ascending order
 * 
 * Merges adjacent blocks where prev.end + 1 == current.start
 * When merging: prev.end = current.end, then remove current node
 * 
 * Algorithm:
 * 1. Start with first two nodes (prev and current)
 * 2. Check if they're adjacent (prev.end + 1 == current.start)
 * 3. If adjacent: extend prev, remove current, keep prev for next comparison
 * 4. If not adjacent: advance both pointers
 * 5. Continue until end of list
 * 
 * This allows multiple consecutive blocks to merge in one pass
 * Example: [0-10][11-20][21-30] becomes [0-30] in one traversal
 */
void list_coalese_nodes(list_t *l){ 
  if (l->head == NULL || l->head->next == NULL) {
    return;  // Nothing to coalesce (empty or single node)
  }
  
  node_t *prev = l->head;
  node_t *current = l->head->next;
  
  while (current != NULL) {
    // Check if blocks are physically adjacent in memory
    if (prev->blk->end + 1 == current->blk->start) {
      // Merge: extend prev block to cover current block's range
      prev->blk->end = current->blk->end;
      
      // Remove current node from list
      prev->next = current->next;
      
      // Free the merged node (but not its block - it was merged into prev)
      node_free(current);
      
      // Don't advance prev - it might be adjacent to next block too
      current = prev->next;
    } else {
      // Not adjacent - advance both pointers
      prev = current;
      current = current->next;
    }
  }
}

/**
 * list_remove_from_back - Removes and returns last block in list
 * @l: List to remove from
 * Returns: Removed block, or NULL if list empty
 */
block_t* list_remove_from_back(list_t *l){
  block_t *value = NULL;
  node_t *current = l->head;

  if(l->head != NULL){
    
    if(current->next == NULL) { // one node
         l->head = NULL;
         value = current->blk;
         node_free(current);
    }
    else {
         while (current->next->next != NULL){
            current = current->next;
         }
         value = current->next->blk;
         node_free(current->next);
         current->next = NULL;
    }
  }
  return value;
}

/**
 * list_get_from_front - Returns first block without removing it
 * @l: List to peek at
 * Returns: First block, or NULL if list empty
 */
block_t* list_get_from_front(list_t *l) {
  block_t *value = NULL;
  if(l->head == NULL){
    return value;
  }
  else{
    node_t *current = l->head;
    value = current->blk;
  }
  return value; 
}

/**
 * list_remove_from_front - Removes and returns first block in list
 * @l: List to remove from
 * Returns: Removed block, or NULL if list empty
 */
block_t* list_remove_from_front(list_t *l) { 
  block_t *value = NULL;
  if(l->head == NULL){
    return value;
  }
  else{
    node_t *current = l->head;
    value = current->blk;
    l->head = l->head->next;
    node_free(current);
  }
  return value; 
}

/**
 * list_remove_at_index - Removes and returns block at specific index
 * @l: List to remove from
 * @index: Index of block to remove (0-based)
 * Returns: Removed block, or NULL if index invalid
 */
block_t* list_remove_at_index(list_t *l, int index) { 
  int i;
  block_t* value = NULL;
  
  bool found = false;
  
  if(l->head == NULL){
    return value;
  }
  else if (index == 0){
    return list_remove_from_front(l);
  }
  else if (index > 0){
    node_t *current = l->head;
    node_t *prev = current;
    
    i = 0;
    while(current != NULL && !found){
      if(i == index)
          found = true;
      else {
         prev = current;
         current = current->next;
         i++;
      }
    }
    
    if(found) {
      value = current->blk; 
      prev->next = current->next;
      node_free(current);
    }
  }
  return value; 
}

/**
 * compareBlks - Checks if two blocks are identical
 * @a: First block
 * @b: Second block
 * Returns: true if pid, start, and end all match
 */
bool compareBlks(block_t* a, block_t *b) {
  
  if(a->pid == b->pid && a->start == b->start && a->end == b->end)
     return true;
  
  return false;
}

/**
 * compareSize - Checks if block is large enough for requested size
 * @a: Requested size
 * @b: Block to check
 * Returns: true if block size >= requested size
 */
bool compareSize(int a, block_t *b) {  // greater or equal
  
  if(a <= (b->end - b->start) + 1)
     return true;
  
  return false;
}

/**
 * comparePid - Checks if block belongs to specified process
 * @a: Process ID to check for
 * @b: Block to check
 * Returns: true if block's pid matches
 */
bool comparePid(int a, block_t *b) {
  
  if(a == b->pid)
     return true;
  
  return false;
}

/**
 * list_is_in - Checks if specific block exists in list
 * @l: List to search
 * @value: Block to search for
 * Returns: true if block found
 */
bool list_is_in(list_t *l, block_t* value) { 
  node_t *current = l->head;
  while(current != NULL){
    if(compareBlks(value, current->blk)){
      return true;
    }
    current = current->next;
  }
return false; 
}

/**
 * list_get_elem_at - Returns block at specific index
 * @l: List to access
 * @index: Index of block to get (0-based)
 * Returns: Block at index, or NULL if index invalid
 */
block_t* list_get_elem_at(list_t *l, int index) { 
 int i;
  block_t* value = NULL;
  if(l->head == NULL){
    return value;
  }
  else if (index == 0){
    return list_get_from_front(l);
  }
  else if (index > 0){
    node_t *current = l->head;
    
    i = 0;
    while(current != NULL){
      if(i == index)
          return(current->blk);
      else {
         current = current->next;
         i++;
      }
    }
  }
  return value; 
}

/**
 * list_get_index_of - Finds index of specific block
 * @l: List to search
 * @value: Block to find
 * Returns: Index of block, or -1 if not found
 */
int list_get_index_of(list_t *l, block_t* value){
 int i = 0;
 node_t *current = l->head;
 if(l->head == NULL){
    return -1;
  }
  
  while (current != NULL){
   if (compareBlks(value,current->blk)){
     return i;
    }
    current = current->next;
    i++;
  }
  return -1; 
}

/**
 * list_is_in_by_size - Checks if any block is large enough
 * @l: List to search
 * @Size: Minimum size needed
 * Returns: true if at least one block has size >= Size
 */
bool list_is_in_by_size(list_t *l, int Size){ 
  node_t *current = l->head;
  while(current != NULL){
    if(compareSize(Size, current->blk)){
      return true;
    }
    current = current->next;
  }
return false; 
}

/**
 * list_is_in_by_pid - Checks if any block belongs to process
 * @l: List to search
 * @pid: Process ID to search for
 * Returns: true if block with matching pid found
 */
bool list_is_in_by_pid(list_t *l, int pid){ 
  node_t *current = l->head;
  while(current != NULL){
    if(comparePid(pid, current->blk)){
      return true;
    }
    current = current->next;
  }
  return false; 
}

/**
 * list_get_index_of_by_Size - Finds first block large enough
 * @l: List to search
 * @Size: Minimum size needed
 * Returns: Index of first block with size >= Size, or -1 if none found
 * 
 * For FIFO: Returns first fit (list not sorted by size)
 * For BESTFIT: Returns best fit (list sorted ascending by size)
 * For WORSTFIT: Returns worst fit (list sorted descending by size)
 */
int list_get_index_of_by_Size(list_t *l, int Size){
 int i = 0;
 node_t *current = l->head;
 if(l->head == NULL){
    return -1;
  }
  
  while (current != NULL){
   if (compareSize(Size,current->blk)){
     return i;
    }
    current = current->next;
    i++;
  }

  return -1; 
}
                   
/**
 * list_get_index_of_by_Pid - Finds block belonging to process
 * @l: List to search
 * @pid: Process ID to search for
 * Returns: Index of block with matching pid, or -1 if not found
 */
int list_get_index_of_by_Pid(list_t *l, int pid){
 int i = 0;
 node_t *current = l->head;
 if(l->head == NULL){
    return -1;
  }
  
  while (current != NULL){
   if (comparePid(pid,current->blk)){
     return i;
    }
    current = current->next;
    i++;
  }

  return -1; 
}
