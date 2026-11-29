#include <stdbool.h>
#include <pthread.h>
#include <stdlib.h>

#include "mimalloc.h"

extern int DbgPrint(const char *, ...);

static pthread_key_t key;
static int destructor_calls;

static void check(bool condition, const char *what) {
  if (!condition) {
    DbgPrint("MIMALLOC PTHREAD CLEANUP FAIL: %s\n", what);
    abort();
  }
}

static void destructor(void *value) {
  check(value != NULL, "destructor value");
  void *p = malloc(37);
  check(p != NULL, "destructor allocation");
  free(p);
  ++destructor_calls;
}

static void *worker(void *arg) {
  void *p = malloc(123);
  check(p != NULL, "worker allocation");
  check(pthread_setspecific(key, p) == 0, "pthread_setspecific");
  if (arg != NULL) {
    mi_thread_done();
  }
  return p;
}

int main(void) {
  check(pthread_key_create(&key, destructor) == 0, "pthread_key_create");
  for (int i = 0; i < 32; ++i) {
    pthread_t thread;
    void *result;
    check(pthread_create(&thread, NULL, worker, (i & 1) ? &key : NULL) == 0,
          "pthread_create");
    check(pthread_join(thread, &result) == 0, "pthread_join");
    check(result != NULL, "worker result");
    free(result);
    check(destructor_calls == i + 1, "destructor count");
  }
  check(pthread_key_delete(key) == 0, "pthread_key_delete");
  DbgPrint("MIMALLOC PTHREAD CLEANUP PASS\n");
  return 0;
}
