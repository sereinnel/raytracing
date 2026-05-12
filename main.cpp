#include "rtweekend.h"
#include "hittable_list.h"
#include "sphere.h"
#include "triangle.h"
#include "gpu_scene.h"
#include "kernel.h"

#include <cuda_runtime.h>
#include <vector>
#include <fstream>

std::vector<gpu_object> cpu_to_gpu(const hittable_list& world) {
    std::vector<gpu_object> result;
    for (const auto& obj : world.objects) {
        if (auto sp = std::dynamic_pointer_cast<sphere>(obj)) {
            gpu_object go;
            go.type = SPHERE;
            go.sphere.center = sp->center;
            go.sphere.radius = sp->radius;
            result.push_back(go);
        }
        else if (auto tr = std::dynamic_pointer_cast<triangle>(obj)) {
            gpu_object go;
            go.type = TRIANGLE;
            go.triangle.v0 = tr->v0;
            go.triangle.v1 = tr->v1;
            go.triangle.v2 = tr->v2;
            result.push_back(go);
        }
    }
    return result;
}

void setup_camera(int image_width, int image_height,
    point3& cam_center, point3& pixel00,
    vec3& du, vec3& dv) {
    cam_center = point3(0, 0, 0);
    auto focal_length = 2.0;
    auto viewport_height = 2.0;
    auto viewport_width = viewport_height * (double(image_width) / image_height);
    auto viewport_u = vec3(viewport_width, 0, 0);
    auto viewport_v = vec3(0, -viewport_height, 0);

    du = viewport_u / image_width;
    dv = viewport_v / image_height;

    auto viewport_upper_left = cam_center - vec3(0, 0, focal_length) - viewport_u / 2 - viewport_v / 2;
    pixel00 = viewport_upper_left + 0.5 * (du + dv);
}

int main() {
    hittable_list world;
    world.add(make_shared<sphere>(point3(0, 0, -2.5), 0.5));
    world.add(make_shared<sphere>(point3(0, -100.5, -1), 100));
    create_cube(world, point3(1, 0, -3.0), 0.8, 0.785);

    std::vector<gpu_object> gpu_objects = cpu_to_gpu(world);
    int num_objects = gpu_objects.size();

    int image_width = 192;
    int image_height = 108;

    point3 cam_center;
    point3 pixel00;
    vec3 du, dv;
    setup_camera(image_width, image_height, cam_center, pixel00, du, dv);

    gpu_object* dev_objects;
    unsigned char* dev_output;
    cudaMalloc(&dev_objects, num_objects * sizeof(gpu_object));
    cudaMalloc(&dev_output, image_width * image_height * 3);
    cudaMemcpy(dev_objects, gpu_objects.data(), num_objects * sizeof(gpu_object), cudaMemcpyHostToDevice);

    launch_render_kernel(dev_objects, num_objects,
        cam_center, pixel00, du, dv,
        image_width, image_height,
        dev_output);
    cudaDeviceSynchronize();

    std::vector<unsigned char> output(image_width * image_height * 3);
    cudaMemcpy(output.data(), dev_output, image_width * image_height * 3, cudaMemcpyDeviceToHost);

    std::ofstream file("image.ppm", std::ios::binary);
    file << "P6\n" << image_width << " " << image_height << "\n255\n";
    file.write(reinterpret_cast<char*>(output.data()), output.size());

    cudaFree(dev_objects);
    cudaFree(dev_output);

    std::clog << "Done.\n";
    return 0;
}