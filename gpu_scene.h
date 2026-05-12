#ifndef GPU_SCENE_H
#define GPU_SCENE_H

#include "vec3.h"

enum gpu_object_type { SPHERE = 0, TRIANGLE = 1 };

struct gpu_sphere {
    point3 center;
    double radius;
};

struct gpu_triangle {
    point3 v0, v1, v2;
};

struct gpu_object {
    gpu_object_type type;
    union {
        gpu_sphere sphere;
        gpu_triangle triangle;
    };

    gpu_object() {}
};

struct gpu_hit_record {
    point3 p;
    vec3 normal;
    double t;
};

#endif