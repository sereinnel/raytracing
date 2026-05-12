#include "vec3.h"
#include "ray.h"
#include "interval.h"
#include "gpu_scene.h"
#include "kernel.h"

__device__ bool hit_sphere(const gpu_sphere& s, const ray& r,
    double t_min, double t_max, gpu_hit_record& rec) {
    vec3 oc = r.origin() - s.center;
    auto a = r.direction().length_squared();
    auto half_b = dot(oc, r.direction());
    auto c = oc.length_squared() - s.radius * s.radius;
    auto discriminant = half_b * half_b - a * c;

    if (discriminant < 0) return false;

    auto sqrtd = sqrt(discriminant);
    auto root = (-half_b - sqrtd) / a;
    if (root < t_min || root > t_max) {
        root = (-half_b + sqrtd) / a;
        if (root < t_min || root > t_max)
            return false;
    }

    rec.t = root;
    rec.p = r.at(root);
    rec.normal = (rec.p - s.center) / s.radius;
    return true;
}

__device__ bool hit_triangle(const gpu_triangle& tri, const ray& r,
    double t_min, double t_max, gpu_hit_record& rec) {
    const double EPS = 1e-8;
    vec3 e1 = tri.v1 - tri.v0;
    vec3 e2 = tri.v2 - tri.v0;
    vec3 pvec = cross(r.direction(), e2);
    double det = dot(e1, pvec);
    if (fabs(det) < EPS) return false;

    double inv_det = 1.0 / det;
    vec3 tvec = r.origin() - tri.v0;
    double u = dot(tvec, pvec) * inv_det;
    if (u < 0.0 || u > 1.0) return false;

    vec3 qvec = cross(tvec, e1);
    double v = dot(r.direction(), qvec) * inv_det;
    if (v < 0.0 || u + v > 1.0) return false;

    double t = dot(e2, qvec) * inv_det;
    if (t < t_min || t > t_max) return false;

    rec.t = t;
    rec.p = r.at(t);
    rec.normal = unit_vector(cross(e1, e2));
    return true;
}

__global__ void render_kernel(
    const gpu_object* objects, int num_objects,
    point3 camera_center,
    point3 pixel00_loc, vec3 pixel_delta_u, vec3 pixel_delta_v,
    int image_width, int image_height,
    unsigned char* output)
{
    int i = blockIdx.x * blockDim.x + threadIdx.x;
    int j = blockIdx.y * blockDim.y + threadIdx.y;
    if (i >= image_width || j >= image_height) return;

    point3 pixel_center = pixel00_loc + (i * pixel_delta_u) + (j * pixel_delta_v);
    ray r(camera_center, pixel_center - camera_center);

    gpu_hit_record rec;
    bool hit_anything = false;
    double closest_so_far = INF;

    for (int k = 0; k < num_objects; k++) {
        const gpu_object& obj = objects[k];
        gpu_hit_record temp;
        bool hit = false;
        if (obj.type == SPHERE) {
            hit = hit_sphere(obj.sphere, r, 0.001, closest_so_far, temp);
        }
        else if (obj.type == TRIANGLE) {
            hit = hit_triangle(obj.triangle, r, 0.001, closest_so_far, temp);
        }
        if (hit) {
            hit_anything = true;
            closest_so_far = temp.t;
            rec = temp;
        }
    }

    vec3 color;
    if (hit_anything) {
        color = 0.5 * (rec.normal + vec3(1, 1, 1));
    }
    else {
        vec3 unit_dir = unit_vector(r.direction());
        auto a = 0.5 * (unit_dir.y() + 1.0);
        color = (1.0 - a) * vec3(1.0, 1.0, 1.0) + a * vec3(0.5, 0.7, 1.0);
    }

    int idx = (j * image_width + i) * 3;
    output[idx + 0] = static_cast<unsigned char>(255.999 * color.x());
    output[idx + 1] = static_cast<unsigned char>(255.999 * color.y());
    output[idx + 2] = static_cast<unsigned char>(255.999 * color.z());
}

void launch_render_kernel(
    const gpu_object* objects, int num_objects,
    point3 camera_center,
    point3 pixel00_loc, vec3 pixel_delta_u, vec3 pixel_delta_v,
    int image_width, int image_height,
    unsigned char* output)
{
    dim3 block(16, 16);
    dim3 grid((image_width + block.x - 1) / block.x,
        (image_height + block.y - 1) / block.y);
    render_kernel << <grid, block >> > (objects, num_objects,
        camera_center, pixel00_loc,
        pixel_delta_u, pixel_delta_v,
        image_width, image_height,
        output);
}