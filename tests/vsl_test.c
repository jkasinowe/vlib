#define VLIB_IMPLEMENTATION
#include "../include/vsl.h"


int main() {
  VMEM_Allocator allocator = VMEM_AllocatorCreate(0);
  VST_AllocatorSet(allocator);
  VST_String output = VST_StringCreate();
  VSL_SerialingBegin(VSL_FORMAT_JSON, &output);

  VSL_ObjectBegin(VST_StringViewFromStr("Object"));

  VSL_ObjectEnd();

  VST_StringPrint(output);

  VMEM_AllocatorDestroy(allocator);
  return 0;
}  
