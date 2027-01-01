#include <math.h>   // fmaxf()
#include "render.h"
#include "vec3.h"

#define DEG_TO_RAD( d ) ( (float)( (int)( d ) % 360 ) / 180 * M_PI )
#define RAY_PUSH_OUT 1e-7  // very small value that still works from over 10k units away

#define LIGHT_DISTANCE_MULTIPLIER 0.25

void render( int width, int height, color frame_buffer[ height ][ width ], float fov, vec3 cam_position, vec3 cam_rotation, vec3 light, struct options options, int num_spheres, sphere* spheres ) {
    for ( int y = 0; y < height / options.scale; y++ ) {
        for ( int x = 0; x < width / options.scale; x++ ) {
            // Set angle
            float scale = tanf( DEG_TO_RAD( fov * 0.5 ) );

            float px = (float)x * options.scale / width - 0.5;
            float py = (float)y * options.scale / height - 0.5;

            float xAng = px * scale;
            float yAng = -py * scale * height / width * CHAR_RATIO;

            vec3 dir= { xAng, yAng, 1 };

            dir = vec3_rotate_x ( dir, cam_rotation.x );
            dir = vec3_rotate_y ( dir, cam_rotation.y );

            ray cam_ray = {
                .orig = cam_position,
                .dir = dir,
                .hit = { } // return value
            };

            if ( trace_ray( &cam_ray, spheres, num_spheres ) ) {
                if ( options.shading_level == NO_SHADING ) {
                    double light = 1.0;
                    light /= fmaxf( 1.0, cam_ray.hit.distance * LIGHT_DISTANCE_MULTIPLIER );

                    frame_buffer[ y ][ x ] = ( color ) { cam_ray.hit.color.value, light };
                    continue;
                }

                ray bounce;
                bounce.orig = vec3_add( cam_ray.hit.point, vec3_mult( cam_ray.hit.normal, RAY_PUSH_OUT ) );

                vec3 light_dir = vec3_sub(light, bounce.orig);
                double light_distance = vec3_size(light_dir);

                bounce.dir = vec3_normalize( light_dir );

                // Self shadow
                if ( options.shading_level != SELF_SHADOW && trace_ray( &bounce, spheres, num_spheres ) && bounce.hit.distance < light_distance ) {
                    double light = options.ambient_light;
                    light /= fmaxf( 1.0, cam_ray.hit.distance * LIGHT_DISTANCE_MULTIPLIER );

                    frame_buffer[ y ][ x ] = ( color ) { cam_ray.hit.color.value, light };
                }
                // Direct Light
                else {
                    double dot = fmaxf( 0, vec3_dot( bounce.dir, cam_ray.hit.normal ) );

                    double light = fmaxf( options.ambient_light, dot );
                    light /= fmaxf( 1.0, cam_ray.hit.distance * LIGHT_DISTANCE_MULTIPLIER );

                    frame_buffer[ y ][ x ] = ( color ) { cam_ray.hit.color.value, light };
                }
            }
        }
    }
}
