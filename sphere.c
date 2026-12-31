#include <math.h>	// sqrtf()
#include "sphere.h"

static bool quadratic_solve(const double a, const double b, const double c, double* x0, double* x1) {
    double discr = b*b - 4 * a*c;

    if ( discr < 0 )
        return false;

    if ( discr == 0 ) {
        *x0 = *x1 = -b / (2*a);
    }
    else {
        double q = ( b >= 0) ?
            (-b - sqrtf(discr)) / 2:
            (-b + sqrtf(discr)) / 2;

        *x0 = q / a; // TODO can divide by 0
        *x1 = c / q; // what

        if ( *x0 > *x1 ) {
            double tmp = *x0;
            *x0 = *x1;
            *x1 = tmp;
        }
    }

    return true;
}

bool ray_intersects( ray* ray, const sphere object ) {
    vec3 L = vec3_sub( ray->orig, object.center );

    double a = vec3_dot( ray->dir, ray->dir ); // always = 1 if vector is normalized
    double b = 2 * vec3_dot( ray->dir, L );
    double c = vec3_dot( L, L ) - object.radius*object.radius;

    double x0, x1;
    if ( !quadratic_solve( a, b, c, &x0, &x1 ) )
        return false;

    if ( x0 <= 0 ) {
        x0 = x1;
        if ( x0 <= 0 )
            return false;
    }

    ray->hit.distance = x0; // actual distance = hit.distance * vec3_size(ray.dir); not calculated to avoid unnecessary sqrt
    ray->hit.point = vec3_add( ray->orig, vec3_mult( ray->dir, x0 ) );
	ray->hit.color = object.color;
    ray->hit.normal = vec3_normalize( vec3_sub( ray->hit.point, object.center ) );

    return true;
}

bool trace_ray( ray* ray1, sphere* spheres, int num_spheres ) {
	ray1->hit.distance = INFINITY;

	for ( int i = 0; i < num_spheres; i++ ) {
		ray ray2 = *ray1;

		if ( ray_intersects( &ray2, spheres[ i ] )
		&& ray2.hit.distance < ray1->hit.distance )
			ray1->hit = ray2.hit;
	}

	return ray1->hit.distance != INFINITY;
}
