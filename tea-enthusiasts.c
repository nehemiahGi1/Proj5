/*
CS 370 Project 5
Tea Enthusiast Problem
Solved by Nehemiah Gi
*/

#define _POSIX_C_SOURCE 200112L         // for thread safe random function
#include "stdio.h"
#include "stdlib.h"
#include "unistd.h"
#include <signal.h>
#include <pthread.h>
#include <semaphore.h>
#include <time.h>
#include <stdbool.h>
#include <errno.h>

// Init globabl array, mutex, and semaphore
// I'm using one lock and two semaphores. Each semaphore is how the supplier thread and consumer thread communicate
// Also, I used the function "sleep()" instead of "usleep()" because usleep() would return a warning, but would still run. 
// When usleep(rand() % 5000) is used, the program runs properly, just much faster because of the difference in seconds and microseconds.
// I'm using sleep() because of the rubric and unresolved warning messages
int inv[6];
pthread_mutex_t inv_lock = PTHREAD_MUTEX_INITIALIZER;
sem_t supToConsumer[6];
sem_t consumerToSup[6];
bool jobsDone;
// supplier
struct supplierStruct 
{
    int id;                 // location in array
    char *ingrideint;
};

// consumer
struct consumerStruct
{
    int id;
};

    // 0 is green leaves
    // 1 is black leaves
    // 2 is bergamot oil
    // 3 is hibiscus leaves
    // 4 is puffed rice
    // 5 is and spices

// supplier thread work
void* teaSupplier(void *t)
{   
    // Get id info
    struct supplierStruct *temp = (struct supplierStruct *)t;
    int myStallID = temp->id;
    char *myIngrideint = temp->ingrideint;
    free(temp);

    // Generate random num of pouches to add to inv when created
    unsigned int seed = time(NULL) + myStallID;
    int numOfPouches = (rand_r(&seed)  % 10) + 1; // between 1-10

    printf("\033[0;31m %s supplier add %d pouches \033[0m\n", myIngrideint, numOfPouches);


    // Add random num of pouches to inv
    pthread_mutex_lock(&inv_lock);
    inv[myStallID] = numOfPouches;
    pthread_mutex_unlock(&inv_lock);

    // Continuously run until all consumers are done (notified from main)
    while (true)
    {
        // Wait for someone to call
        sem_wait(&consumerToSup[myStallID]);

        // Check if jobs done
        if (jobsDone) break;

        // Refill
        numOfPouches = (rand_r(&seed)  % 10) + 1; // between 1-10
        pthread_mutex_lock(&inv_lock);
        inv[myStallID] = numOfPouches;
        printf("\033[0;31m %s supplier add %d pouches \033[0m\n", myIngrideint, numOfPouches);
        pthread_mutex_unlock(&inv_lock);
        sem_post(&supToConsumer[myStallID]);
    }

    printf("\033[0;31m %s supplier is done \033[0m\n", myIngrideint);
    return NULL;
}


// consumer thread work
void* teaConsumer(void *t)
{   
    // Get id info
    struct consumerStruct *temp = (struct consumerStruct *)t;
    int myID = temp->id;
    free(temp);

    // Generate random num of recipies
    unsigned int seed = time(NULL) + myID;
    int numOfRecipies = (rand_r(&seed) % 11) + 15; // between 15-25
    
    // Loop to make tea of n numbers of recipies
    do
    {
        // Determine which ingrediants to use
        int numOfLeaves = (rand_r(&seed)  % 3) + 1;      // between 1-3
        char * leafChoice;
        char * extras[4];
        int numOfExtras = 0;
        bool oil = false, hibiscus = false, rice = false, spice = false;

        // Pick which leaf/leaves
        switch (numOfLeaves) 
        {
            case 1: leafChoice = "Green Leaves"; break;         
            case 2: leafChoice = "Black Leaves"; break;
            case 3: leafChoice = "Green Leaves, Black Leaves"; break;
        }

        // Pick extras randomly
        for (int i = 0; i < 4; i++)
        {
            int choice = rand_r(&seed) % 2;
            // 0 is dont add extra and 1 is add extra
            switch (i)
            {
                case 0: if (choice == 1) { extras[numOfExtras] = "Bergamot oil"; numOfExtras++; oil = true; break; }
                case 1: if (choice == 1) { extras[numOfExtras] = "Hibiscus leaves"; numOfExtras++; hibiscus = true; break; }
                case 2: if (choice == 1) { extras[numOfExtras] = "Puffed rice"; numOfExtras++; rice = true; break; }
                case 3: if (choice == 1) { extras[numOfExtras] = "Spices"; numOfExtras++; spice = true; break; }
            }
        }

        // If no extras were added, add at least 1
        if (numOfExtras == 0) 
        {
            int temp = rand_r(&seed) % 4;   // 0-3
            switch (temp)
            {
                case 0: extras[numOfExtras] = "Bergamot oil"; oil = true; numOfExtras++; break; 
                case 1: extras[numOfExtras] = "Hibiscus leaves"; hibiscus = true; numOfExtras++; break; 
                case 2: extras[numOfExtras] = "Puffed rice"; rice = true; numOfExtras++; break; 
                case 3: extras[numOfExtras] = "Spices"; spice = true; numOfExtras++; break; 
            }
        }

        // Print what the thread needs
        printf("\033[0;92m Enthusiast %d requesting tea with ingridients: \033[0m\n", myID);
        printf("\033[0;92m      %s, %s\033[0m", leafChoice, extras[0]);
        for (int i = 1; i < numOfExtras; i++) { printf("\033[0;92m, %s\033[0m", extras[i]);}
        printf("\n");

        // Acquire ingrediants from suppliers
        // First get leaf/leaves
        switch (numOfLeaves)
        {
            // Get only Green Leaves inv[0]
            case 1:     
                pthread_mutex_lock(&inv_lock);
                if (inv[0] > 0) 
                { 
                    inv[0]--;                               // got ingrediant right away
                    pthread_mutex_unlock(&inv_lock);
                }
                else 
                {
                    sem_post(&consumerToSup[0]);
                    pthread_mutex_unlock(&inv_lock);
                    sem_wait(&supToConsumer[0]);
                    
                    // Should have been refilled now
                    pthread_mutex_lock(&inv_lock);
                    inv[0]--;                               // got ingrediant after waiting
                    pthread_mutex_unlock(&inv_lock);
                }
            break;

            // Get only Black Leaves inv[1]
            case 2:
                pthread_mutex_lock(&inv_lock);
                if (inv[1] > 0) 
                { 
                    inv[1]--;                               // got ingrediant right away
                    pthread_mutex_unlock(&inv_lock);
                }
                else 
                {
                    sem_post(&consumerToSup[1]);
                    pthread_mutex_unlock(&inv_lock);
                    sem_wait(&supToConsumer[1]);
                    
                    // Should have been refilled now
                    pthread_mutex_lock(&inv_lock);
                    inv[1]--;                               // got ingrediant after waiting
                    pthread_mutex_unlock(&inv_lock);
                }
            break;

            // Get Green Leaves inv[0] and inv[1]
            case 3:
                // Green leaves
                pthread_mutex_lock(&inv_lock);
                if (inv[0] > 0) 
                { 
                    inv[0]--;                               // got ingrediant right away
                    pthread_mutex_unlock(&inv_lock);
                }
                else 
                {
                    sem_post(&consumerToSup[0]);
                    pthread_mutex_unlock(&inv_lock);
                    sem_wait(&supToConsumer[0]);
                    
                    // Should have been refilled now
                    pthread_mutex_lock(&inv_lock);
                    inv[0]--;                               // got ingrediant after waiting
                    pthread_mutex_unlock(&inv_lock);
                }

                // Black Leaves
                pthread_mutex_lock(&inv_lock);
                if (inv[1] > 0) 
                { 
                    inv[1]--;                               // got ingrediant right away
                    pthread_mutex_unlock(&inv_lock);
                }
                else 
                {
                    sem_post(&consumerToSup[1]);
                    pthread_mutex_unlock(&inv_lock);
                    sem_wait(&supToConsumer[1]);
                    
                    // Should have been refilled now
                    pthread_mutex_lock(&inv_lock);
                    inv[1]--;                               // got ingrediant after waiting
                    pthread_mutex_unlock(&inv_lock);
                }
            break;
        }

        // Next get the extras
        if (oil)
        {
            pthread_mutex_lock(&inv_lock);
                if (inv[2] > 0) 
                { 
                    inv[2]--;                               // got ingrediant right away
                    pthread_mutex_unlock(&inv_lock);
                }
                else 
                {
                    sem_post(&consumerToSup[2]);
                    pthread_mutex_unlock(&inv_lock);
                    sem_wait(&supToConsumer[2]);
                    
                    // Should have been refilled now
                    pthread_mutex_lock(&inv_lock);
                    inv[2]--;                               // got ingrediant after waiting
                    pthread_mutex_unlock(&inv_lock);
                }
        }
        if (hibiscus)
        {
            pthread_mutex_lock(&inv_lock);
                if (inv[3] > 0) 
                { 
                    inv[3]--;                               // got ingrediant right away
                    pthread_mutex_unlock(&inv_lock);
                }
                else 
                {
                    sem_post(&consumerToSup[3]);
                    pthread_mutex_unlock(&inv_lock);
                    sem_wait(&supToConsumer[3]);
                    
                    // Should have been refilled now
                    pthread_mutex_lock(&inv_lock);
                    inv[3]--;                               // got ingrediant after waiting
                    pthread_mutex_unlock(&inv_lock);
                }
        }
        if (rice)
        {
            pthread_mutex_lock(&inv_lock);
                if (inv[4] > 0) 
                { 
                    inv[4]--;                               // got ingrediant right away
                    pthread_mutex_unlock(&inv_lock);
                }
                else 
                {
                    sem_post(&consumerToSup[4]);
                    pthread_mutex_unlock(&inv_lock);
                    sem_wait(&supToConsumer[4]);
                    
                    // Should have been refilled now
                    pthread_mutex_lock(&inv_lock);
                    inv[4]--;                               // got ingrediant after waiting
                    pthread_mutex_unlock(&inv_lock);
                }
        }
        if (spice)
        {
            pthread_mutex_lock(&inv_lock);
                if (inv[5] > 0) 
                { 
                    inv[5]--;                               // got ingrediant right away
                    pthread_mutex_unlock(&inv_lock);
                }
                else 
                {
                    sem_post(&consumerToSup[5]);
                    pthread_mutex_unlock(&inv_lock);
                    sem_wait(&supToConsumer[5]);
                    
                    // Should have been refilled now
                    pthread_mutex_lock(&inv_lock);
                    inv[5]--;                               // got ingrediant after waiting
                    pthread_mutex_unlock(&inv_lock);
                }
        }

        // Drink the tea
        sleep(rand() % 2);
        printf("\033[0;92m Enthusiast %d has recieved their tea \033[0m\n", myID);

        // Repeat until satisfied (numOfRecipies == 0)
        numOfRecipies--;
    } while (numOfRecipies > 0);

    printf("Enthusiast %d is done\n", myID);
    return NULL;
}

int main (int argc, char* argv[])
{
    // For random function
    srand(time(NULL));  

    // Init inventory and semaphores
    for (int i = 0; i < 6; i++) 
    {
        inv[i] = 0;
        sem_init(&supToConsumer[i], 0, 0);
        sem_init(&consumerToSup[i], 0, 0);
    }
    jobsDone = false;

    // First, make 6 supplier threads (red) 
    // Although the document says to make 7 supplier threads, I'm making six because 
    // there's only 6 ingrediants to be made
    pthread_t suppArray[6];
    for (int i = 0; i < 6; i++)
    {
        // Assign thread values
        struct supplierStruct *temp = malloc(sizeof(struct supplierStruct));

        // Assign each supplier a single ingredient to make with id and creation number
        temp->id = i;    
        switch (i)
        {
            case 0: temp->ingrideint = "Green Leaves"; break;
            case 1: temp->ingrideint = "Black Leaves"; break;
            case 2: temp->ingrideint = "Bergamot Oil"; break;
            case 3: temp->ingrideint = "Hibiscus Leaves"; break;
            case 4: temp->ingrideint = "Puffed Rice"; break;
            case 5: temp->ingrideint = "Spices"; break;
        }

        // Create Thread
        pthread_create(&suppArray[i], NULL, teaSupplier, (void *)temp);
        // Ensure all supplier threads are made first
        sleep(rand() % 2);          
    }

    // Then, make 14 tea enthusiast threads (green)
    pthread_t consumeArray[14];
    for (int i = 0; i < 14; i++)
    {   
        // Assign thread values
        struct consumerStruct *temp = malloc(sizeof(struct consumerStruct));

        // Give each thread an id (creation number)
        temp->id = i;      

        // Create Thread
        pthread_create(&consumeArray[i], NULL, teaConsumer, (void *)temp);
        sleep(rand() % 2);          // stagger

    }
   
    // Join all threads, jobs done, clean up
    // Consumers joins 
    for (int i = 0; i < 14; i++) { pthread_join(consumeArray[i], NULL); }

    // Semaphore and mutex
    // Wake suppliers
    jobsDone = true;
    for (int i = 0; i < 6; i++) {sem_post(&consumerToSup[i]);}

    // Suppliers joins
    for (int i = 0; i < 6; i++) { pthread_join(suppArray[i], NULL); }

    // Destroy
    for (int i = 0; i < 6; i++) { sem_destroy(&supToConsumer[i]); sem_destroy(&consumerToSup[i]);}
    pthread_mutex_destroy(&inv_lock);

    exit(0);
}
