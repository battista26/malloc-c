/*
 *  Authors : Ahmet Oytun Kurtuldu - 22120205009, Ali İhsan Cengiz - 22120205021, Eren Tanyaş - 22120205011
 * 
 *  This program is a simple implementation of malloc and free functions.
 * 
 *  It uses sbrk to extend the heap.
 *  It uses a linked list to keep track of the free blocks.
 *  It uses various strategies to allocate memory such as best fit, worst fit, first fit and next fit.
 *  User can change the strategy by using setstrategy function.
 * 
 *  We didnt implement the lifo list type, we only implemented the address ordered list type.
 */
#include "mymalloc.h"
#include <unistd.h>
#include <stdio.h>

int are_there_any_available_blocks(int size){ /* checks if there any available blocks */
    Block *b = free_list;

    while(b!=NULL){
        if((uint64_t)(size + sizeof(Tag) + sizeof(Block) + sizeof(Tag) + sizeof(Block)) < b->info.size ){ /* if its not smallet than 2xsizeoftag + sizeofblock then it cant split it to 2 blocks*/
            return 1;
        }
        b=next_block_in_freelist(b); /* goes to the next block */
    }

    return 0;
}

Block *determine_which_block_to_split(Block *b, size_t size,Block *last_allocated_block){ /* determines which block to split */
     if(strategy == BEST_FIT){ /* if the strategy is best fit */
        Block *best_fit_block = NULL;
        size_t min_fragmentation = SIZE_MAX; /* min fragmentation is the maximum size of size_t */

        Block *current = free_list; /* current block is the first block in the free list */

        while (current != NULL) {
            if(current->info.size == (uint64_t)size && current->info.isfree == 1){ /* if the size of the block is equal to the size we want just return it */
                return current;
            }
            else if (current->info.size >= (uint64_t)(size + sizeof(Tag) + sizeof(Block)) && current->info.isfree == 1) { /* if the size of the block is bigger than the size we want */
                size_t fragmentation = current->info.size - size;
                /* this code is used for finding the minimum acceptable size for our block */
                if (fragmentation < min_fragmentation) {
                    min_fragmentation = fragmentation;
                    best_fit_block = current;
                }
            }
            current = next_block_in_freelist(current);
        }

        if (best_fit_block != NULL) {
            return best_fit_block; /* if there is a block that fits the size we want return it */
        } else {
            return NULL;
        }
        
    } else if(strategy == NEXT_FIT){ /* if the strategy is next fit */
        Block *current = last_allocated_block; /* current block is the last allocated block */

        while (current != NULL) { /* if last block is not null */
            if (current->info.size == (uint64_t)size && current->info.isfree == 1) { /* if the size of the block is equal to the size we want just return it */
                return current;
            } else if (current->info.size>= (uint64_t)(size + sizeof(Tag) + sizeof(Block)) && current->info.isfree == 1) { /* if the size of the block is bigger than the size we want */
                return current;
            }
            current = next_block_in_freelist(current); /* goes to the next block */
        }

        current = free_list; /* if it can't find the desired block after starting from the last allocated block, just start from the start of the freelist */

        while (current != last_allocated_block) { /* if the current block is not the last allocated block(we have already searched from the start of the last allocated block) */
            if (current->info.size == (uint64_t)(size) && current->info.isfree == 1) {
                return current;
            } else if (current->info.size >= (uint64_t)(size + sizeof(Tag) + sizeof(Block)) && (int)current->info.isfree == 1) {
                return current;
            }
            current = next_block_in_freelist(current);
        }
    } else if(strategy == FIRST_FIT){ /* this strategy just returns the first acceptable block that matches with our size */
        Block *current = free_list;

        while (current != NULL) {
            if(current->info.size == (uint64_t)size && current->info.isfree == 1){ /* if the size of the block is equal to the size we want just return it */
                return current;
            }
            else if (current->info.size >= (uint64_t)(size + sizeof(Tag) + sizeof(Block)) && current->info.isfree == 1) { 
                return current;
            }
            current = next_block_in_freelist(current);
        }
    } else if(strategy == WORST_FIT){ /* this strategy returns the block that has the most fragmentation */
        Block *worst_fit_block = NULL;
        size_t max_fragmentation = 0;

        Block *current = free_list;

        while (current != NULL) {
            if (current->info.size >= (uint64_t)(size + sizeof(Tag) + sizeof(Block)) && (int)current->info.isfree == 1) {
                size_t fragmentation = current->info.size - size;
                if (fragmentation > max_fragmentation) { /* if the fragmentation is bigger than the max fragmentation */
                    max_fragmentation = fragmentation;
                    worst_fit_block = current; /* set the worst fit block to the current block */
                }
            }
            current = current->next;
        }
        return worst_fit_block;
    }

    return NULL;
}

Block *create_block(void *start_addr, size_t size) { /* creates a block */
    int data_size = size - sizeof(Block) - sizeof(Tag); /* data size is the size of the block - sizeof(Block) - sizeof(Tag)(tag is boundary tag) */

    if (data_size < 0) return NULL; /* if the data size is smaller than 0 return null */

    Block *block = (Block *)start_addr;

    block->info.isfree = 1;
    block->info.size = data_size;

    block->next = NULL;
    block->prev = NULL;

    Tag *btag = (Tag *)((char *)start_addr + sizeof(Block) + data_size); /* boundary tag */

    btag->size = data_size;
    btag->isfree = 1;

    return block;
}

/** finds a block based on strategy,
 * if necessary it splits the block,
 * allocates memory,
 * returns the start addrees of data[]*/
void *mymalloc(size_t size) { 
    static int first = 1; /* static variable to check if it is the first time */
    static Block * last_allocated_block = NULL; /* static variable to keep track of the last allocated block (this is used for the nextfit strategy)*/
    if (first == 1) { /* this only runs once */

        heap_start = sbrk(HEAP_SIZE); /* heap_start = starging address of the heap */

        if (heap_start == (Block *)-1) {
            perror("sbrk error: not available memory");
            return NULL;
        }

        heap_end = (Block *)((char *)heap_start + HEAP_SIZE);

        int total_heap_size = (uintptr_t)heap_end - (uintptr_t)heap_start; /* total size of the heap as integer */

        while (size > total_heap_size - sizeof(Block) - sizeof(Tag)){
            sbrk(HEAP_SIZE);
            heap_end = (Block *)((char *)heap_end + HEAP_SIZE);
            total_heap_size += HEAP_SIZE;
        }
        
        Block *b = create_block(heap_start, total_heap_size); /* create a block with the heap_start address and total_heap_size */

        free_list = b; /* set the free_list to the block */

        first = 0; /* set first to 0 so that this block of code does not run again */
    }
    
    size = numberof16blocks(size); /* size is now the number of 16 byte blocks */

    if(are_there_any_available_blocks(size)){
        Block *b = determine_which_block_to_split(b, size, last_allocated_block); /* determine which block to split */
        b = split_block(b, size);
        return b->data;
    }else{
        Block *most_right_block = heap_start;

        while(most_right_block->next != NULL){ /* gets the most right block for extending the heap */
            most_right_block = most_right_block->next;
        }

        while(!are_there_any_available_blocks(size)){ /* while there are no available blocks */
            sbrk(HEAP_SIZE);
            heap_end = (Block *)((char *)heap_end + HEAP_SIZE);
            int extend_block_size = (uintptr_t)heap_end - (uintptr_t)most_right_block; /* size of the block to extend the heap */
            Block *b = create_block(most_right_block, extend_block_size);
            most_right_block = b;
        }

        Block *b = determine_which_block_to_split(b, size, last_allocated_block); /* determine which block to split */

        b = split_block(b, size);

        last_allocated_block = b; /* update the last allocated block */

        return b->data; /* return the data segment of the block */
    }

}

/** frees block,
 * if necessary it coalesces with negihbors,
 * adjusts the free list
 */
void myfree(void *p) {
    Block *b = (Block *)((char *)p - sizeof(Block)); /* get the block from the data segment */
    b->info.isfree = 1;

    Tag *btag = (Tag *)((char *)b + sizeof(Block) + b->info.size); /* boundary tag */
    btag->isfree = 1;

    Block *right = next_block_in_addr(b);
    Block *left = prev_block_in_addr(b);

    if (right != NULL && right->info.isfree == 1) { /* if the right block is free merge them */
        b = right_coalesce(b);
    }

    if (left != NULL && left->info.isfree == 1) { /* if the left block is free merge them */
        b = left_coalesce(b);
    }

    if(b<free_list){ /* if the block is smaller than the free list(used for address ordered free list) */
        free_list = b;
    }
}

/** splits block, by using the size(in 16 byte blocks)
 * returns the left block,
 * make necessary adjustments to the free list
 */
Block *split_block(Block *b, size_t size) { /* splits the block with the amount of size given */
    if (b->info.size == size) { /* if the size of the block is equal to the size we want just return that block */
        b->info.isfree = 0;
        Tag *btag = (Tag *)((char *)b + sizeof(Block) + b->info.size);
        btag->isfree = 0;
        return b;
    }else{ /* if the size of the block is bigger than the size we want */
        size_t remaining_size = b->info.size - size - sizeof(Block) - sizeof(Tag); /* remaining size is the size of the block - size - sizeof(Block) - sizeof(Tag) */

        Block *remaining_block = (Block *)((char *)b + sizeof(Block) + size + sizeof(Tag)); /* create a block with the remaining size */

        remaining_block->info.size = remaining_size;
        remaining_block->info.isfree = 1;

        Tag * btag = (Tag *)((char *)remaining_block + sizeof(Block) + remaining_size); /* boundary tag */

        btag->size = remaining_size; /* set the size of the boundary tag */
        btag->isfree = 1;

        b->info.size = size; /* set the size of the block to the size we want */
        b->info.isfree = 0;

        Tag *btag1 = (Tag *)((char *)b + sizeof(Block) + size); /* boundary tag */
        btag1->size = size;
        btag1->isfree = 0;

        remaining_block->next = b->next;
        b->next = remaining_block;
        remaining_block->prev = b;

        if(free_list->info.isfree == 0){ /* if the free list is not free (this can sometimes happen bcz we check this condition first before creating a block)*/
            free_list = remaining_block;
        }else if(remaining_block < free_list){ /* if the remaining block is smaller than the free list */
            free_list = remaining_block;
        }

        return b;
    }
}

/** coalesce b with its left neighbor
 * returns the final block
 */
Block *left_coalesce(Block *b) { /* if left block is free merges it */
    Block *prev = prev_block_in_addr(b);
    prev->info.size += b->info.size + sizeof(Block) + sizeof(Tag); /* add the size of the block and the size of the boundary tag to the size of the left block */

    Tag *btag1 = (Tag *)((char *)prev + sizeof(Block) + prev->info.size); /* boundary tag */
    btag1->size = prev->info.size;
    btag1->isfree = 1;

    prev->next = b->next;

    return prev;
}

/** coalesce b with its left neighbor
 * returns the final block
 */
Block *right_coalesce(Block *b) {  /* if right block is free merges it */
    Block *next = next_block_in_addr(b);
    b->info.size += next->info.size + sizeof(Block) + sizeof(Tag); /* size of the block is the size of the block + size of the next block + sizeof(Block) + sizeof(Tag) */

    Tag *btag1 = (Tag *)((char *)b + sizeof(Block) + b->info.size); /* boundary tag */
    btag1->size = b->info.size;
    btag1->isfree = 1;

    b->next = next->next;

    return b;
}

/** for a given block returns its next block in the list*/
Block *next_block_in_freelist(Block *b) {   /* free list doesn't actually exists in memory we access it through functions */
    while(b!=NULL){
        if(b->next!=NULL && b->next->info.isfree == 1){ /* if the next block is free return it */
            return b->next;
        }
        b = b->next; /* else goes to the next block */
    }

    return NULL;
}

/** for a given block returns its prev block in the list*/
Block *prev_block_in_freelist(Block *b) {   /* free list doesn't actually exists in memory we access it through functions */
    while(b!=NULL){
        if(b->prev!=NULL && b->prev->info.isfree == 1){
            return b->prev;
        }
        b = b->prev; /* goes to the previous block */
    }

    return NULL;
}

/** for a given block returns its right neghbor in the address*/
Block *next_block_in_addr(Block *b) {  /* returns the next block's address */
    if(b->next != NULL){
        return b->next;
    }else{
        return NULL;
    }
}

/** for a given block returns its left neghbor in the address*/
Block *prev_block_in_addr(Block *b) {  /* returns the previous block's address */
    if(b->prev != NULL){
        return b->prev;
    }else{
        return NULL;
    }
}

/**for a given size in bytes, returns number of 16 blocks*/
uint64_t numberof16blocks(size_t size_inbytes) { /* returns the number of 16 byte blocks */
    int n16 = (size_inbytes + 15) / 16;
    return n16*16;
}

/** prints meta data of the blocks
 * --------
 * size:
 * free:
 * --------
 */
void printheap() { /* prints the heap */
    Block *b = heap_start;

    while (b != NULL) {
        printf("\n--------\n");
        printf("block->size: %lu\n", b->info.size);
        printf("block->info.isfree: %d\n", b->info.isfree);
        printf("--------\n");
        printf("block->data\n");
        printf("--------\n");
        printf("block->btag->size: %lu\n", ((Tag *)((char *)b + sizeof(Block) + b->info.size))->size);
        printf("block->btag->isfree: %d\n", ((Tag *)((char *)b + sizeof(Block) + b->info.size))->isfree);
        printf("--------\n");
        printf("\n");
        b = b->next;
    }
}

ListType getlisttype() {  /* simple getter function */
    return listtype; 
}

int setlisttype(ListType lst) {  /* simple setter function */
    listtype = lst;
    return 0;
}

Strategy getstrategy() { /* simple getter function */ 
    return strategy; 
}

int setstrategy(Strategy str) {  /* simple setter function */
    strategy = str;
    return 0;
}

void print_free_list(){ /* prints the free list(address ordered) */
    Block *b = free_list;

    while(b!=NULL){
        printf("block->size: %lu\n", b->info.size);
        printf("block->info.isfree: %d\n", b->info.isfree);
        b = next_block_in_freelist(b);
    }
}

int main(){
    setstrategy(WORST_FIT);

    void *p = mymalloc(100);
    void *p1 = mymalloc(50);
    void *p2 = mymalloc(80);
    void *p3 = mymalloc(70);
    void *p4 = mymalloc(60);

    printheap();

    printf("After freeing\n");

    myfree(p);
    myfree(p2);

    printheap();

    printf("After malloc\n");

    mymalloc(30); 

    printheap();

    myfree(p4);

    mymalloc(40);

    printf("After bomba\n");

    printheap();

    return 0;
}