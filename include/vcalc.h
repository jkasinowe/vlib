#ifndef VCALC_H
#define VCALC_H
#include "vmath.h"
#include "vmem.h"

#define VCALC_DIMENSIONS 4

struct VCALC_Matrix_t;
typedef struct VCALC_Matrix_t *VCALC_Matrix;

struct VCALC_MatrixPosition {
  u32 x;
  u32 y;
  u32 z;
  u32 w;
};
void VCALC_AllocatorSet(VMEM_Allocator allocator);
VMEM_Allocator VCALC_AllocatorGet();

VCALC_Matrix iVCALC_MatrixCreate(struct VCALC_MatrixPosition pos, f64 value);

#define VCALC_MatrixCreate(...)                                                \
  iVCALC_MatrixCreate((struct VCALC_MatrixPosition){__VA_ARGS__}, 0);

#define VCALC_MatrixZeros(...) VCALC_MatrixCreate(__VA_ARGS__)

#define VCALC_MatrixOnes(...)                                                  \
  iVCALC_MatrixCreate((struct VCALC_MatrixPosition){__VA_ARGS__}, 1)

#define VCALC_MatrixSquareCreate(size)                                         \
  iVCALC_MatrixCreate((struct VCALC_MatrixPosition){.x = size, .y = size}, 0)

VCALC_Matrix VCALC_MatrixFromNumber(double number);

VCALC_Matrix VCALC_MatrixDuplicate(VCALC_Matrix from);

bool iVCALC_MatrixPositionValid(VCALC_Matrix matrix,
                                struct VCALC_MatrixPosition pos);
#define VCALC_MatrixValueValid(matrix, ...)                                    \
  iVCALC_MatrixValueValid(matrix, (struct VCALC_MatrixPosition){__VA_ARGS__})

void iVCALC_MatrixValueSet(VCALC_Matrix matrix, f64 value,
                           struct VCALC_MatrixPosition pos, bool check);

#define VCALC_MatrixValueSet(matrix, value, ...)                               \
  iVCALC_MatrixValueSet(matrix, value,                                         \
                        (struct VCALC_MatrixPosition){__VA_ARGS__}, false)

f64 iVCALC_MatrixValueGet(VCALC_Matrix, struct VCALC_MatrixPosition pos,
                          bool check);

#define VCALC_MatrixValueGet(matrix, ...)                                      \
  iVCALC_MatrixValueGet(matrix, (struct VCALC_MatrixPosition){__VA_ARGS__},    \
                        false)

VCALC_Matrix VCALC_MatrixTransposed(VCALC_Matrix matrix);

void iVCALC_MatrixSizeChange(VCALC_Matrix matrix,
                             struct VCALC_MatrixPosition newsize);

#define VCALC_MatrixSizeChange(matrix, ...) iVCALC_MatrixSizeChange(matrix, (struct VCALC_MatrixPosition) {__VA_ARGS__});

VCALC_Matrix iVCALC_MatrixSizeChanged(VCALC_Matrix matrix,
                                      struct VCALC_MatrixPosition newsize);

#define VCALC_MatrixSizeChanged(matrix, ...) iVCALC_MatrixSizeChanged(matrix, (struct VCALC_MatrixPosition) {__VA_ARGS__});

void VCALC_MatrixPrint(FILE *file, VCALC_Matrix matrix, bool multiline);

void iVCALC_MatricesPrint(bool multiline, FILE *file, ...);
#define VCALC_MatricesPrint(file, ...)                                         \
  iVCALC_MatricesPrint(true, file, __VA_ARGS__, (VCALC_Matrix)(-1))

#define VCALC_MatricesPrintInline(file, ...)                                   \
  iVCALC_MatricesPrint(false, file, __VA_ARGS__, (VCALC_Matrix)(-1))

bool VCALC_MatrixEqual(VCALC_Matrix a, VCALC_Matrix b);

usize VCALC_MatrixLength(VCALC_Matrix m);

void VCALC_MatrixCopy(VCALC_Matrix to, VCALC_Matrix from);

void VCALC_MatrixMove(VCALC_Matrix to, VCALC_Matrix from);

void iVCALC_MatricesDestroy(VCALC_Matrix first, ...);
#define VCALC_MatricesDestroy(...)                                             \
  iVCALC_MatricesDestroy(__VA_ARGS__, (VCALC_Matrix)(-1))

#ifdef VLIB_IMPLEMENTATION
#include "../include/vlog.h"
#include <stdarg.h>

struct VCALC_Matrix_t {
  u32 size[VCALC_DIMENSIONS];
  f64 *values;
};

VMEM_Allocator MatrixAllocator = NULL;

void VCALC_MatrixPrint(FILE *file, VCALC_Matrix matrix, bool multiline) {
  if (matrix->size[2] != 1 || matrix->size[3] != 1)
    fputs("Matrix has >2 dimensions", file);

  fprintf(file, "{ ");
  if (multiline)
    fprintf(file, "\n");
  for (usize y = 0; y < matrix->size[1]; y++) {
    for (usize x = 0; x < matrix->size[0]; x++) {
      f64 value = matrix->values[y * matrix->size[0] + x];
      if (multiline)
        fprintf(file, "%5g", value);
      else
        fprintf(file, "%g", value);

      if (x != matrix->size[0] - 1)
        fprintf(file, ", ");
    }
    if (y != matrix->size[1] - 1) {
      fprintf(file, "; ");
    }
    if (multiline)
      fprintf(file, "\n");
    else
      fprintf(file, " ");
  }

  fprintf(file, "}");
}

VCALC_Matrix iVCALC_MatrixCreate(struct VCALC_MatrixPosition size, f64 value) {
  usize length = 1;
  length *= size.x ? size.x : 1;
  length *= size.y ? size.y : 1;
  length *= size.z ? size.z : 1;
  length *= size.w ? size.w : 1;

  VCALC_Matrix matrix =
      (VCALC_Matrix)VMEM_Allocate(sizeof(struct VCALC_Matrix_t), MatrixAllocator);

  matrix->values = (f64 *)VMEM_Allocate(length * sizeof(f64), MatrixAllocator);

  if (value) {
    for (usize i = 0; i < length; i++) {
      matrix->values[i] = value;
    }
  }
  matrix->size[0] = size.x ? size.x : 1;
  matrix->size[1] = size.y ? size.y : 1;
  matrix->size[2] = size.z ? size.z : 1;
  matrix->size[3] = size.w ? size.w : 1;
  return matrix;
}

VCALC_Matrix VCALC_MatrixDuplicate(VCALC_Matrix from) {
  VCALC_Matrix to = VCALC_MatrixCreate(.x = from->size[0], .y = from->size[1],
                                       .z = from->size[2], .w = from->size[3]);
  VCALC_MatrixCopy(to, from);
  return to;
}

usize iVCALC_MatrixIndexFromPosition(VCALC_Matrix matrix,
                                     struct VCALC_MatrixPosition pos) {
  return pos.w * matrix->size[2] * matrix->size[1] * matrix->size[0] +
         pos.z * matrix->size[1] * matrix->size[0] + pos.y * matrix->size[0] +
         pos.x;
}

bool iVCALC_MatrixPositionValid(VCALC_Matrix matrix,
                                struct VCALC_MatrixPosition pos) {
  if (pos.x >= matrix->size[0] || pos.y >= matrix->size[1] ||
      pos.z >= matrix->size[2] || pos.w >= matrix->size[3])
    return false;
  return true;
}

void iVCALC_MatrixValueSet(VCALC_Matrix matrix, f64 value,
                           struct VCALC_MatrixPosition pos, bool check) {
  if (!iVCALC_MatrixPositionValid(matrix, pos)) {
    if (check) {
      VLOG_Error("Position of [%d;%d;%d;%d] too big for a matrix of size "
                 "[%d;%d;%d;%d]",
                 pos.x, pos.y, pos.z, pos.w, matrix->size[0], matrix->size[1],
                 matrix->size[2], matrix->size[3]);
    } else {
      VLOG_Info("Setting value out of bound");
      return;
    }
  }
  usize index = iVCALC_MatrixIndexFromPosition(matrix, pos);

  matrix->values[index] = value;
}

f64 iVCALC_MatrixValueGet(VCALC_Matrix matrix, struct VCALC_MatrixPosition pos,
                          bool check) {
  if (!iVCALC_MatrixPositionValid(matrix, pos)) {
    if (check) {
      VLOG_Error("Position of [%d;%d;%d;%d] too big for a matrix of size "
                 "[%d;%d;%d;%d]",
                 pos.x, pos.y, pos.z, pos.w, matrix->size[0], matrix->size[1],
                 matrix->size[2], matrix->size[3]);
    } else {
      VLOG_Info("Getting value out of bound");
      return 0;
    }
  }

  usize index = iVCALC_MatrixIndexFromPosition(matrix, pos);

  f64 value = matrix->values[index];

  return value;
}

bool VCALC_MatrixEqual(VCALC_Matrix a, VCALC_Matrix b) {
  for (usize i = 0; i < VCALC_DIMENSIONS; i++) {
    if (a->size[i] != b->size[i])
      return false;
  }

  for (usize i = 0; i < VCALC_MatrixLength(a); i++) {
    if (a->values[i] != b->values[i])
      return false;
  }

  return true;
}

usize VCALC_MatrixLength(VCALC_Matrix matrix) {
  return matrix->size[0] * matrix->size[1] * matrix->size[2] * matrix->size[3];
}

void iVCALC_MatrixDestroy(VCALC_Matrix matrix) {
  if (MatrixAllocator) return;
  free(matrix->values);
  free(matrix);
}

void iVCALC_MatricesDestroy(VCALC_Matrix first, ...) {
  va_list matrices;

  va_start(matrices, first);

  VCALC_Matrix current = first;

  while (current != (VCALC_Matrix)-1) {
    iVCALC_MatrixDestroy(current);
    current = va_arg(matrices, VCALC_Matrix);
  }

  va_end(matrices);
}

void iVCALC_MatricesPrint(bool multiline, FILE *file, ...) {
  va_list matrices;

  va_start(matrices, file);

  VCALC_Matrix current = va_arg(matrices, VCALC_Matrix);

  while (current != (VCALC_Matrix)-1) {
    VCALC_MatrixPrint(file, current, multiline);
    current = va_arg(matrices, VCALC_Matrix);
    if (current != (VCALC_Matrix)-1) {
      if (multiline)
        fputs(",\n", file);
      else
        fputs(", ", file);
    }
  }

  va_end(matrices);
}

void VCALC_MatrixCopy(VCALC_Matrix to, VCALC_Matrix from) {
  usize size[VCALC_DIMENSIONS];
  for (usize i = 0; i < VCALC_DIMENSIONS; i++) {
    size[i] = to->size[i] < from->size[i] ? to->size[i] : from->size[i];
  }
  for (usize w = 0; w < size[3]; w++) {
    for (usize z = 0; z < size[2]; z++) {
      for (usize y = 0; y < size[1]; y++) {
        for (usize x = 0; x < size[0]; x++) {
          f64 value =
              VCALC_MatrixValueGet(from, .x = x, .y = y, .z = z, .w = w);
          VCALC_MatrixValueSet(to, value, .x = x, .y = y, .z = z, .w = w);
        }
      }
    }
  }
}

VCALC_Matrix VCALC_MatrixTransposed(VCALC_Matrix matrix) {
  VCALC_Matrix result =
      VCALC_MatrixCreate(.x = matrix->size[1], .y = matrix->size[0]);
  for (usize y = 0; y < result->size[1]; y++) {
    for (usize x = 0; x < result->size[0]; x++) {
      f64 value = VCALC_MatrixValueGet(matrix, .x = y, .y = x);
      VCALC_MatrixValueSet(result, value, .x = x, .y = y);
    }
  }
  return result;
}

VCALC_Matrix VCALC_MatrixFromNumber(double number) {
  VCALC_Matrix matrix = VCALC_MatrixSquareCreate(1);
  VCALC_MatrixValueSet(matrix, number, 0);
  return matrix;
}

VCALC_Matrix iVCALC_MatrixSizeChanged(VCALC_Matrix matrix,
                                      struct VCALC_MatrixPosition newsize) {

  VCALC_Matrix new = iVCALC_MatrixCreate(newsize, 0);
  for (usize w = 0; w < matrix->size[3]; w++) {
    for (usize z = 0; z < matrix->size[2]; z++) {
      for (usize y = 0; y < matrix->size[1]; y++) {
        for (usize x = 0; x < matrix->size[0]; x++) {
          f64 value =
              VCALC_MatrixValueGet(matrix, .x = x, .y = y, .z = z, .w = w);
          VCALC_MatrixValueSet(new, value, .x = x, .y = y, .z = z, .w = w);
        }
      }
    }
  }
  return new;
}

void VCALC_MatrixMove(VCALC_Matrix to, VCALC_Matrix from) {
  for (usize i = 0; i < VCALC_DIMENSIONS; i++) {
    to->size[i] = from->size[i];
  }
  f64 *temp = to->values;
  to->values = from->values;
  from->values = temp;
  iVCALC_MatrixDestroy(from);
}

void iVCALC_MatrixSizeChange(VCALC_Matrix matrix,
                             struct VCALC_MatrixPosition newsize) {
  VCALC_Matrix new = iVCALC_MatrixSizeChanged(matrix, newsize);

  VCALC_MatrixMove(matrix, new);
}

void VCALC_AllocatorSet(VMEM_Allocator allocator) {
  MatrixAllocator = allocator;
}

VMEM_Allocator VCALC_AllocatorGet() {
  return MatrixAllocator;
}  

#endif
#endif
