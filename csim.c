// student id: 2025203029
// please change the above line to your student id

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <getopt.h>

// 这个实验不需要真的存数据，只需要 valid 和 tag 即可
typedef struct {
  int valid;
  unsigned long tag;
} CacheLine;

// Cache[set][line]
CacheLine **cache;

int s, E, b; // 组索引位数 每组路数 每个数据块大小的位数
int hits = 0, misses = 0, evictions = 0;

// 初始化二维 cache
void initCache(void) {
  int S = 1 << s; // 组数
  cache = malloc(S * sizeof(CacheLine *));

  for (int i = 0; i < S; i++) {
    cache[i] = calloc(E, sizeof(CacheLine)); // 内存初始化为 0 ，valid 是 0
  }
}

// 每次访问一个内存地址
void accessCache(unsigned long addr) {
  // setIndex = (地址 / 数据块大小) % 组数
  unsigned long setIndex = (addr >> b) & ((1UL << s) - 1);
  // tag = 地址 / (组数 * 数据块大小)
  unsigned long tag = addr >> (s + b);

  CacheLine *lines = cache[setIndex];

  // 第一步：查找是否命中
  int pos = -1;

  for (int i = 0; i < E; i++) {
    if (lines[i].valid && lines[i].tag == tag) {
      pos = i;
      break;
    }
  }

  // 第二步：命中
  if (pos != -1) {
    hits++;

    // 保存命中的 Cache Line
    CacheLine temp = lines[pos];

    // 把它前面的元素依次后移
    for (int i = pos; i > 0; i--) {
      lines[i] = lines[i - 1];
    }

    // 最近使用的放在第 0 位
    lines[0] = temp;
    return;
  }

  // 第三步：没有命中
  misses++;

  // 用最后一条 valid 判断 Set 已满，增加 evictions
  if (lines[E - 1].valid) {
    evictions++;
  }

  // 整体后移，丢弃最后一条
  for (int i = E - 1; i > 0; i--) {
    lines[i] = lines[i - 1];
  }

  // 把新的 Block 放在最前面
  lines[0].valid = 1;
  lines[0].tag = tag;
}

void freeCache(void) {
  int S = 1 << s;
  // 二维数组需要先逐行释放，再释放总的指针数组
  for (int i = 0; i < S; i++) {
    free(cache[i]);
  }
  free(cache);
}

void printSummary(int hits, int misses, int evictions)
{
  printf("hits:%d misses:%d evictions:%d\n", hits, misses, evictions);
  FILE *output_fp = fopen(".csim_results", "w");
  assert(output_fp);
  fprintf(output_fp, "%d %d %d\n", hits, misses, evictions);
  fclose(output_fp);
}

void printHelp(const char *name)
{
  printf(
      "Usage: %s [-hv] -s <num> -E <num> -b <num> -t <file>\n"
      "Options:\n"
      "  -h         Print this help message.\n"
      "  -v         Optional verbose flag.\n"
      "  -s <num>   Number of set index bits.\n"
      "  -E <num>   Number of lines per set.\n"
      "  -b <num>   Number of block offset bits.\n"
      "  -t <file>  Trace file.\n\n"
      "Examples:\n"
      "  linux>  %s -s 4 -E 1 -b 4 -t traces/yi.trace\n"
      "  linux>  %s -v -s 8 -E 2 -b 4 -t traces/yi.trace\n",
      name, name, name);
}

int main(int argc, char *argv[])
{
  char *traceFile = NULL;
  int verbose = 0;
  int opt;

// 读取命令行参数
  while ((opt = getopt(argc, argv, "hvs:E:b:t:")) != -1) {
      switch (opt) {
      case 'h':
          printHelp(argv[0]);
          return 0;
      case 'v':
          verbose = 1;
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
          traceFile = optarg;
          break;
      default:
          printHelp(argv[0]);
          return 1;
    }
  }

  if (!traceFile || E <= 0 || s < 0 || b < 0 || s + b >= 64 || s >= 30) {
    fprintf(stderr, "Invalid arguments\n");
    return 1;
  }

  initCache();

  FILE *fp = fopen(traceFile, "r");
  if (!fp) {
    perror("fopen");
    freeCache();
    return 1;
  }

  // 读取 Trace
  char line[256];
  char op;
  unsigned long addr;
  int size, reg;

  while (fgets(line, sizeof(line), fp)) {
    int count = sscanf(line, " %c %lx,%d %d", &op, &addr, &size, &reg);
    if (count < 3) {
      continue;
    }

    // L = Load, S = Store
    if (op == 'L' || op == 'S') {
      int oldHits = hits;
      int oldMisses = misses;
      int oldEvictions = evictions;

      accessCache(addr);

      if (verbose) {
        printf("%c %lx,%d", op, addr, size);
        if (hits > oldHits) printf(" hit");
        if (misses > oldMisses) printf(" miss");
        if (evictions > oldEvictions)
          printf(" eviction");
        printf("\n");
      }
    }
  }

  fclose(fp);
  freeCache();


  // printHelp(argv[0]);
  printSummary(hits, misses, evictions);
  return 0;
}
