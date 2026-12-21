#define VLOG_LOG
#define VLIB_IMPLEMENTATION

#include "../include/vector.h"
#include "../include/vmath.h"

f32 window_size[2];


void window_resize_callback(struct VSYS_Window*window, f32 size[2]) {
  printf("width:  %f\n", size[0]);
  printf("height: %f\n", size[1]);
}

int main() {
  VSYS_Initialize();
  VM2_Set(window_size, 800, 600);

  struct VSYS_Window *window = VSYS_WindowCreate(window_size, VSYS_WINDOW_CREATION_FLAG_VULKAN);

  VEC_Initialize(window);  
  VSYS_WindowFlagsEnable(window, VSYS_WINDOW_FLAG_RESIZABLE);
  VSYS_WindowTitleSet(window, "New name");
  VSYS_WindowResizeCallbackSet(window, window_resize_callback);
  VSYS_WindowFrameTimeTargetSet(window, 1./60);

  usize frame = 0;
  while (!VSYS_WindowShouldCloseGet(window)) {
    while (!VSYS_WindowFrameTimeWaitedGet(window))
      ;    
    
    VSYS_InputUpdate(window);
    if (VSYS_WindowKeyDownGet(window, VSYS_KEY_ESCAPE)) {
      break;
    }
    if (VSYS_WindowKeyUpGet(window, VSYS_KEY_SPACE)) {
      printf("%zu:\tUnspaced\t", frame);
    } else {
      printf("%zu:\tSpaced\t", frame);
    }
    f32 window_size[2];
    VSYS_WindowSizeGet(window, window_size);
    printf("%3.1f:%3.1f\n", window_size[0], window_size[1]);
    frame++;
    
  }

  VSYS_WindowDestroy(window);
  VSYS_Finalize();
  VEC_Finalize();

  return 0;
}  
