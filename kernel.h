#ifndef KERNEL_H
#define KERNEL_H

#include "vec3.h"
#include "gpu_scene.h"

void launch_render_kernel(
    const gpu_object* objects, int num_objects,
    point3 camera_center,
    point3 pixel00_loc, vec3 pixel_delta_u, vec3 pixel_delta_v,
    int image_width, int image_height,
    unsigned char* output
);

#endif