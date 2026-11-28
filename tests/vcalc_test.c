#define VLOG_LOG
#define VLIB_IMPLEMENTATION
#include "../include/vcalc.h"


int main() {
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

  VCALC_MatricesDestroy(a1, a2, b, sq, a1T);
}  
