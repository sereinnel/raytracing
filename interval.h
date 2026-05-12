#ifndef INTERVAL_H
#define INTERVAL_H

#ifdef __CUDACC__
#define HOST_DEVICE __host__ __device__
#else
#define HOST_DEVICE
#endif

constexpr double INF = 1e30;

class interval {
public:
    double min, max;

    HOST_DEVICE interval() : min(+INF), max(-INF) {}
    HOST_DEVICE interval(double min, double max) : min(min), max(max) {}

    HOST_DEVICE double size() const { return max - min; }
    HOST_DEVICE bool contains(double x) const { return min <= x && x <= max; }
    HOST_DEVICE bool surrounds(double x) const { return min < x && x < max; }
    HOST_DEVICE double clamp(double x) const {
        if (x < min) return min;
        if (x > max) return max;
        return x;
    }

    static interval empty() { return interval(+INF, -INF); }
    static interval universe() { return interval(-INF, +INF); }
};

#endif