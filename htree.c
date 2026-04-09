/*

 * Write your name and netid
   Name: Seeyan Shabbar Gaus Newaz
   NetID: sxn200070

 * Write your partner's name and netid
   Partner's Name: Zachariah Schamp
   Partner's NetID:zcs210000 

*/

// Header files.
#include <stdio.h>     
#include <stdlib.h>   
#include <stdint.h>  
#include <inttypes.h>  
#include <errno.h>     
#include <fcntl.h>     
#include <unistd.h>    
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <pthread.h>
#include <string.h>
#include <time.h>
#include "common.h"


// Print out the usage of the program and exit.
void Usage(char* s) {
    fprintf(stderr, "Usage: %s filename num_threads \n", s);
    exit(EXIT_FAILURE);
}

// jenkins_one_at_a_time_hash function to compute the hash value.
uint32_t jenkins_one_at_a_time_hash(const uint8_t* key, uint64_t length, long long index) {

    uint64_t i = index;
    uint32_t hash = 0;

    while (i != length + index) {
        
        hash += key[i++];
        hash += hash << 10;
        hash ^= hash >> 6;

    }

    hash += hash << 3;
    hash ^= hash >> 11;
    hash += hash << 15;

    return hash;

}

// Block size.
#define BSIZE 4096

// Structure for thread.
struct threadData {

    int height;
    int threads;
    long long st_index;
    int blocks;
    uint8_t* fileData;
    int id;

};

// Log function for calculating the height of the tree.
double log2_custom(double x) {

    if (x <= 0) {
        
        // Error: log2 is undefined for non-positive numbers.
        return -1.0;

    }

    double result = 0.0;

    while (x >= 2) {

        result += 1.0;
        x /= 2.0;

    }

    if (x != 1.0) {

        double fraction = 0.5;
        double term = 0.5;

        while (fraction > 1e-10) {

            if (x >= 2.0) {

                x /= 2.0;
                result += term;

            }

            fraction *= 0.5;
            term *= 0.5;

        }

    }

    return result;

}

// hashFnc for creating threads hashing accordingly.
void* hashFnc(void* arg) {

    // Convert the parameter to the appropriate type.
    struct threadData* treeData = (struct threadData*)arg;

    // Create left and right child threads.
    pthread_t p1;
    pthread_t p2;

    // Get the height of the tree.
    int ht = treeData->height;

    // If the thread is a leaf thread.
    if (treeData->height == 0) {

        //Compute the hash value and return the hash value to the parent thread.
        uint32_t hash = jenkins_one_at_a_time_hash(treeData->fileData, ((long long)BSIZE) * treeData->blocks, treeData->st_index);
        uint32_t* returnHash = malloc(sizeof(uint32_t));
        *returnHash = hash;
        pthread_exit((void*)returnHash);

    }

    // If the thread is not a leaf thread.
    else {
        //Decrement the height of the tree.
        ht--;

        // Dynamically allocate memory for left and right child threads.
        struct threadData* leftChild = (struct threadData*) malloc(sizeof(struct threadData));
        struct threadData* rightChild = (struct threadData*) malloc(sizeof(struct threadData));

        // If malloc fails, print an error message and end the program.
        if ( leftChild == NULL || rightChild == NULL) {

            perror("malloc failed. \n");
            exit(EXIT_FAILURE);

        }

        // Set the data for the left child.
        leftChild->height = ht;
        leftChild->threads = treeData->threads;
        leftChild->blocks = treeData->blocks;
        leftChild->fileData = treeData->fileData;
        leftChild->id = 2 * treeData->id + 1;
        leftChild->st_index = ((long long)BSIZE) * leftChild->id * treeData->blocks;

        // Set the data for the right child.
        rightChild->height = ht;
        rightChild->threads = treeData->threads;
        rightChild->blocks = treeData->blocks;
        rightChild->fileData = treeData->fileData;
        rightChild->id = 2 * treeData->id + 2;
        rightChild->st_index = ((long long)BSIZE) * rightChild->id * treeData->blocks;

        // Declare variables for the hash values from left and right children.
        uint32_t* rightHashptr;
        uint32_t* leftHashptr;
        uint32_t rightHash, leftHash;

        // If the left child id is less than the number of threads, create a left child thread.
        if (leftChild->id < leftChild->threads) {

            pthread_create(&p1, NULL, hashFnc, (void*)leftChild);

            // If the right child id is less than the number of threads, create a right child thread.
            if (rightChild->id < rightChild->threads) {

                pthread_create(&p2, NULL, hashFnc, (void*)rightChild);

                // Wait for the right child to join.
                pthread_join(p2, (void**)&rightHashptr);
                rightHash = *rightHashptr;

            }

            // Wait for the left child to join.
            pthread_join(p1, (void**)&leftHashptr);
            leftHash = *leftHashptr;

        }

        // Compute the hash value of the parent thread.
        uint32_t hash = jenkins_one_at_a_time_hash(treeData->fileData, ((long long)BSIZE) * treeData->blocks, treeData->st_index);
        uint32_t* returnHash = malloc(sizeof(uint32_t));
        *returnHash = hash;

        // Create a hash string for concatenation of hash values from left and right child with the parent's hash value.
        char hashstr[500];

        // If a left child was created, concatenate the hash value from the left child with the parent's hash value.
        if (leftHashptr != NULL && rightHashptr == NULL) {

            sprintf(hashstr, "%u%u", hash, leftHash);

        }

        // If both a left and right child were created, concatenate the hash values from the left and right child with the parent's hash value.
        else if (rightHashptr != NULL && leftHashptr != NULL) {

            sprintf(hashstr, "%u%u%u", hash, leftHash, rightHash);

        }

        // If no children were created, return the hash value from the parent.
        if (leftHashptr == NULL && rightHashptr == NULL) {

            // Free the memory allocated for the children threads.
            free(leftChild);
            free(rightChild);

            pthread_exit((void*)returnHash);

        }

        // If at least one child was created, re-hash the concatenated hash and return it.
        else {

            hash = jenkins_one_at_a_time_hash((uint8_t*)hashstr, strlen(hashstr), 0);
            *returnHash = hash;

            // Free the memory allocated for the children threads.
            free(leftChild);
            free(rightChild);

            pthread_exit((void*)returnHash);

        }

    }

}

 // Main function.
int main(int argc, char** argv) {

    // Declare required variables.
    int fd, num_threads;
    struct stat file_stat;
    uint32_t nblocks;
    uint32_t final_hash;

    // Input checking.
    if (argc != 3) {

        Usage(argv[0]);

    }

    // Open input file.
    fd = open(argv[1], O_RDWR);

    // If file doesn't open, print an error message and end the program.
    if (fd == -1) {

        perror("open failed");
        exit(EXIT_FAILURE);

    }

    // Use fstat to get file size.
    if (fstat(fd, &file_stat) == -1) {

        // If fstat fails, print an error message and end the program.
        perror("fstat failed");
        close(fd);
        exit(EXIT_FAILURE);

    }

    // Calculate number of blocks.
    num_threads = atoi(argv[2]);
    nblocks = file_stat.st_size / BSIZE / num_threads;


    printf("num Threads = %d \n", num_threads);
    printf("Blocks per Thread = %d \n", nblocks);

    // Memory map the file.
    uint8_t* data = mmap(NULL, file_stat.st_size, PROT_READ, MAP_SHARED, fd, 0);

    // If memory mapping fails, print an error message and end the program.
    if (data == MAP_FAILED) {

        perror("mmap failed");
        close(fd);
        exit(EXIT_FAILURE);

    }

    // Dynamically allocate memory for the root thread of the tree.
    struct threadData* tree = (struct threadData*) malloc(sizeof(struct threadData));

    // If malloc fails, print an error message and end the program.
    if (tree == NULL) {

        perror("malloc failed. \n");
        exit(EXIT_FAILURE);

    }

    // Set the data for the root thread.
    tree->id = 0;
    tree->height = (int) log2_custom((double)num_threads) + 1;
    tree->threads = num_threads;
    tree->blocks = nblocks;
    tree->st_index = 0;
    tree->fileData = data;
    pthread_t p1;
    uint32_t* returnHash;

    // Start the timer for the threads to complete hashing.
    double start = GetTime();

    // Create required threading for computing the hash value of the file.
    pthread_create(&p1, NULL, hashFnc, (void*)tree);

    // Wait for the threads to join.
    pthread_join(p1, (void**)&returnHash);

    // Stop the timer after the threads complete hashing.
    double end = GetTime();

    // Get the hash value of the file.
    final_hash = *returnHash;

    // Print the hash value and the time taken for the threads to compute the hash value.
    printf("Hash value = %u \n", final_hash);
    printf("Time taken = %f seconds\n", (end - start));

    // Free the memory allocated for the root thread and mapping.
    free(tree);
    munmap(data, file_stat.st_size);
    close(fd);
    return EXIT_SUCCESS;

}
