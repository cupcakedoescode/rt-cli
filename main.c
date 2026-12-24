#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define X_RATIO 2

typedef struct {
    float x, y, z;
} vec3;

typedef struct {
    vec3 point, dir;
} ray;

typedef struct {
    vec3 p1, p2, p3;
} tri;

void array_push() {

}

vec3 vec3_sub(vec3 v1, vec3 v2) {
    return (vec3) { v1.x - v2.x, v1.y - v2.y, v1.z - v2.z };
}

float vec3_squared_size(vec3 v1) {
    return pow(v1.x, 2) + pow(v1.y, 2) + pow(v1.z, 2);
}

vec3 vec3_normalize(vec3 v1) {
    float size = sqrt(vec3_squared_size(v1));
    return (vec3) { v1.x / size, v1.y / size, v1.z / size };
}

float vec3_dot(vec3 v1, vec3 v2) {
    return v1.x * v2.x + v1.y * v2.y + v1.z * v2.z;
}

bool ray_intersects_tri(ray r, tri t) {
    return false;
}

//printf("\x1b[H");
void main(int argc, char** argv) {
    if (argc != 3) {
        printf("Usage: %s <width> <height>\n", argv[0]);
        exit(1);
    }

    int width = atoi(argv[1]);
    int height = atoi(argv[2]);

    vec3 camera_pos = { 0, 0, 0 };
    float camera_plane = 10;

    printf("\x1b[2J"); // clear screen

    printf("Viewport: [ x = %d, y = %d ]\n", width, height);

    for (int y = -height/2; y < height/2; y++) {
        for (int x = -width/2; x < width/2; x++) {
            vec3 dir = vec3_sub((vec3) { x, y, camera_plane }, camera_pos);
            ray r = { camera_pos, vec3_normalize(dir) };

            tri t;

            printf(ray_intersects_tri(r, t) ? "#" : ".");
        }
        printf("\n");
    }
}
