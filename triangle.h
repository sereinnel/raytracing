#ifndef TRIANGLE_H
#define TRIANGLE_H

#include "hittable.h"
#include "vec3.h"

class triangle : public hittable {
public:
    point3 v0, v1, v2;

    triangle(const point3& v0, const point3& v1, const point3& v2)
        : v0(v0), v1(v1), v2(v2) {
    }

    bool hit(const ray& r, interval ray_t, hit_record& rec) const override {
        const double EPS = 1e-8;
        vec3 e1 = v1 - v0;
        vec3 e2 = v2 - v0;
        vec3 pvec = cross(r.direction(), e2);
        double det = dot(e1, pvec);

        if (std::fabs(det) < EPS)
            return false;

        double inv_det = 1.0 / det;
        vec3 tvec = r.origin() - v0;
        double u = dot(tvec, pvec) * inv_det;
        if (u < 0.0 || u > 1.0)
            return false;

        vec3 qvec = cross(tvec, e1);
        double v = dot(r.direction(), qvec) * inv_det;
        if (v < 0.0 || u + v > 1.0)
            return false;

        double t = dot(e2, qvec) * inv_det;
        if (!ray_t.surrounds(t))
            return false;

        rec.t = t;
        rec.p = r.at(t);
        rec.normal = unit_vector(cross(e1, e2));
        return true;
    }
};

inline point3 rotate_y(const point3& p, double angle) {
    double cos_a = std::cos(angle);
    double sin_a = std::sin(angle);
    return point3(
        p.x() * cos_a + p.z() * sin_a,
        p.y(),
        -p.x() * sin_a + p.z() * cos_a
    );
}

inline void add_quad(hittable_list& list,
    const point3& a, const point3& b,
    const point3& c, const point3& d) {
    list.add(make_shared<triangle>(a, b, c));
    list.add(make_shared<triangle>(a, c, d));
}

inline void create_cube(hittable_list& world, point3 center, double side, double angle_y = 0.0) {
    double h = side / 2.0;

    point3 local[8] = {
        point3(-h, -h, -h), // 0
        point3(-h, -h,  h), // 1
        point3(-h,  h, -h), // 2
        point3(-h,  h,  h), // 3
        point3(h, -h, -h), // 4
        point3(h, -h,  h), // 5
        point3(h,  h, -h), // 6
        point3(h,  h,  h)  // 7
    };

    for (int i = 0; i < 8; i++) {
        local[i] = rotate_y(local[i], angle_y) + center;
    }

    add_quad(world, local[0], local[1], local[3], local[2]);
    add_quad(world, local[4], local[6], local[7], local[5]);
    add_quad(world, local[0], local[4], local[5], local[1]);
    add_quad(world, local[2], local[3], local[7], local[6]);
    add_quad(world, local[0], local[2], local[6], local[4]);
    add_quad(world, local[1], local[5], local[7], local[3]);
}

#endif