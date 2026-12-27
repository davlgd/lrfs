// Threads: locks, conditions, thread variables, cancellation (which needs libgcc_s).
#include <pthread.h>
#include <semaphore.h>
#include <stdio.h>
#include <unistd.h>

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t ready = PTHREAD_COND_INITIALIZER;
static sem_t waiting;
static __thread long mine;
static long total, turn;
static int cleaned;

static void *add(void *arg) {
  for (int i = 0; i < 100000; i++) {
    mine++;
    pthread_mutex_lock(&lock);
    total++;
    pthread_mutex_unlock(&lock);
  }
  pthread_mutex_lock(&lock);
  while (turn != (long)arg) pthread_cond_wait(&ready, &lock);
  printf("thread %ld: %ld\n", (long)arg, mine);
  turn++;
  pthread_cond_broadcast(&ready);
  pthread_mutex_unlock(&lock);
  return arg;
}

static void clean(void *arg) { *(int *)arg = 1; }

static void *sleeper(void *arg) {
  pthread_cleanup_push(clean, &cleaned);
  sem_post(&waiting);
  for (;;) pause();
  pthread_cleanup_pop(0);
  return arg;
}

int main(void) {
  pthread_t threads[6];
  for (long i = 0; i < 6; i++) pthread_create(&threads[i], NULL, add, (void *)i);
  long sum = 0;
  for (int i = 0; i < 6; i++) {
    void *result;
    pthread_join(threads[i], &result);
    sum += (long)result;
  }
  printf("total %ld, results %ld\n", total, sum);

  void *result;
  sem_init(&waiting, 0, 0);
  pthread_create(&threads[0], NULL, sleeper, NULL);
  sem_wait(&waiting);
  pthread_cancel(threads[0]);
  pthread_join(threads[0], &result);
  printf("canceled %d, cleaned %d\n", result == PTHREAD_CANCELED, cleaned);
  return 0;
}
