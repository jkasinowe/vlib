#define VLIB_IMPLEMENTATION
#include "../include/vmem.h"
#define VLOG_LOG
#include "../include/vcalc.h"


int main() {
  VMEM_Allocator allocator = VMEM_AllocatorCreate(0);
  VCALC_AllocatorSet(allocator);  
  VCALC_Matrix a1, a2, b, sq, a1T;
  a1 = VCALC_MatrixZeros(.x = 3, .y = 3);
  a2 = VCALC_MatrixDuplicate(a1);
  b = VCALC_MatrixOnes(.x = 3, .y = 2);
  sq = VCALC_MatrixSquareCreate(4);


  VCALC_MatrixValueSet(a1, 15, .x = 1); 
  VCALC_MatrixValueSet(b, 15, .x = 1, .y = 1);

  VCALC_MatrixCopy(a2, a1);
  
  a1T = VCALC_MatrixTransposed(a1);  
  VCALC_MatricesPrint(stdout, a1, a2, b, sq, a1T);
  assert(VCALC_MatrixEqual(a1, a2));
  assert(!VCALC_MatrixEqual(a2, b));



  puts("\n\nChanging size\n");
  
  VCALC_Matrix big, small;

  big = VCALC_MatrixOnes(.x = 3, .y = 3);
  small = VCALC_MatrixOnes(.x = 2, .y = 2);

  
  VCALC_MatrixSizeChange(small, .x = 3, .y = 3);

  
  VCALC_MatricesPrint(stdout, small, big);

  VCALC_MatricesDestroy(a1, a2, b, sq, a1T, small, big);
  VMEM_AllocatorDestroy(allocator);
}  
