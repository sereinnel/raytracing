#ifndef RAY_H
#define RAY_H

#include "vec3.h"

class ray {
public:
    HOST_DEVICE ray() {}

    HOST_DEVICE ray(const point3& origin, const vec3& direction) : orig(origin), dir(direction) {}

    HOST_DEVICE const point3& origin() const { return orig; }
    HOST_DEVICE const vec3& direction() const { return dir; }

    HOST_DEVICE point3 at(double t) const {
        return orig + t * dir;
    }

private:
    point3 orig;
    vec3 dir;
};

#endif
