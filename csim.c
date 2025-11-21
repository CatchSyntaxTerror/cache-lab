#include "cachelab.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <getopt.h>

/**
 * Author: Youssef Amin
 * This file is meant to simulate the behavior of cache
 * It reads a valgrind output file in order to mimic cache behavior.
 * It also uses the getopt() built in function to read sizes and create
 * appropriate structures based off command inputs.
 */

// Lines simulates lines of the cache
typedef struct
{
  int valid;
  int tag;
  int LRU;

} Line;

// Sets holds an array of lines
typedef struct
{
  Line *lines;

} Set;

// Cache holds an array of sets
typedef struct
{
  Set *sets;
  int s;
  int E;
} Cache;

int hits = 0;
int evictions = 0;
int misses = 0;

/**
 * This function just prints out the cache
 * and is only for debugging purposes
 */
void print_cache(Cache *cache)
{
  int sets = 1 << cache->s;
  int lines = cache->E;

  printf("Current Cache:\n");
  for (int i = 0; i < sets; i++)
  {
    printf(" set[%d]:\n", i);
    for (int j = 0; j < lines; j++)
    {
      Line line = cache->sets[i].lines[j];
      printf("  Line[%d]:\n\tvalid: %d\n\ttag: %d\n\tLRU: %d\n", j, line.valid, line.tag, line.LRU);
    }
  }
}

/**
 * This function simulates the cache behavior.
 * reads the valgrind input file and follows its behavior
 * counting hits, misses and evictions
 */
void simulate(Cache *cache, char *file, int b, int v)
{
  FILE *f = fopen(file, "r");
  if (!f)
  {
    printf("file error\n");
    return;
  }

  char op;
  unsigned long address;
  int size;

  while (fscanf(f, " %c %lx,%d", &op, &address, &size) == 3)
  {
    if (op == 'I')
      continue;

    if (v)
      printf("%c %lx,%d", op, address, size);

    int repeats = (op == 'M') ? 2 : 1;

    for (int i = 0; i < repeats; i++)
    {
      int set_index = (address >> b) & ((1 << cache->s) - 1);
      int tag = address >> (cache->s + b);
      Line *lines = cache->sets[set_index].lines;

      int empty = -1;
      for (int j = 0; j < cache->E; j++)
      {
        if (lines[j].valid && lines[j].tag == tag)
        {
          hits++;
          if (v)
            printf(" hit");

          lines[j].LRU = 0;
          for (int k = 0; k < cache->E; k++)
            if (k != j && lines[k].valid)
              lines[k].LRU++;

          goto next_access;
        }

        if (!lines[j].valid && empty == -1)
          empty = j;
      }

      misses++;
      if (v)
        printf(" miss");

      if (empty != -1)
      {
        lines[empty].valid = 1;
        lines[empty].tag = tag;
        lines[empty].LRU = 0;

        for (int k = 0; k < cache->E; k++)
          if (k != empty && lines[k].valid)
            lines[k].LRU++;

        goto next_access;
      }

      evictions++;
      if (v)
        printf(" eviction");

      int evict_index = 0;
      for (int j = 1; j < cache->E; j++)
        if (lines[j].LRU > lines[evict_index].LRU)
          evict_index = j;

      lines[evict_index].tag = tag;
      lines[evict_index].LRU = 0;

      for (int k = 0; k < cache->E; k++)
        if (k != evict_index && lines[k].valid)
          lines[k].LRU++;

    next_access:
    }

    if (v)
      printf("\n");
  }

  fclose(f);
}

/**
 * This function creates the cache based off the input arguments
 * 2^s for the number of sets and E for the number of lines
 */
Cache make_cache(int s, int E)
{
  int num_sets = 1 << s;
  Cache c;
  c.sets = malloc(num_sets * sizeof(*c.sets));
  c.s = s;
  c.E = E;
  for (int i = 0; i < num_sets; i++)
  {
    c.sets[i].lines = malloc(E * sizeof(*c.sets[i].lines));
    for (int j = 0; j < E; j++)
    {
      c.sets[i].lines[j].valid = 0;
      c.sets[i].lines[j].tag = 0;
      c.sets[i].lines[j].LRU = 0;
    }
  }
  return c;
}

int main(int argc, char *argv[])
{
  int s = -1, E = -1, b = -1, v = 0, op;
  char *file = NULL;

  // assign arguments
  while ((op = getopt(argc, argv, "vs:E:b:t:")) != -1)
  {
    switch (op)
    {
    case 'v':
      v = 1;
      break;
    case 's':
      s = atoi(optarg);
      break;
    case 'E':
      E = atoi(optarg);
      break;
    case 'b':
      b = atoi(optarg);
      break;
    case 't':
      file = optarg;
      break;
    default:
      printf("inavlid argument");
      return -1;
    }
  }

  Cache cache = make_cache(s, E);
  simulate(&cache, file, b, v);

  printSummary(hits, misses, evictions);
  return 0;
}
