#include "scene/transform_node.hpp"
#include "geometry/point3.hpp"
#include "geometry/vector3.hpp"

struct BPlane
{
    cg::Vector3 n;
    float d;
};

static const BPlane kPlanes[6] = {
    {{1, 0, 0}, 50},   // x = -50, inward +X  (1*-50 + d = 0 → d=50)
    {{-1, 0, 0}, 50},  // x = +50, inward -X
    {{0, 1, 0}, 50},   // y = -50, inward +Y
    {{0, -1, 0}, 50},  // y = +50, inward -Y
    {{0, 0, 1}, 0},    // z =   0, inward +Z (floor)
    {{0, 0, -1}, 100}, // z = 100, inward -Z (ceiling)
};

// Ball vs Plane - solve the "time to touch" using the plane
// signed distance s = n * c + d and approach rate n * v  (v = dir * speed)

// Ball vs Ball - another peice of of code ("collision manager") computes if/when the two balls will hit
// within this frame and call set_pending_sphere with time t and contact normal for THIS ball

namespace cg
{
    class BallTransform : public TransformNode
    {
    public:
        BallTransform(const Point3 &center, const Vector3 &dir_unit, float speed_u_s, float radius_u)
            : c(center), dir(dir_unit), speed(speed_u_s), radius(radius_u) {};

        // Called each frame by the scene graph - moves the ball and applied bounce(s)
        void update(SceneState &scene_state) override;

        // Clear any scheduled sphere hit for this ball - once per frame before testing
        void clear_pending_sphere() { has_sphere_ = false; }

        // If a sphere collision will occur in t_seconds (0 < t <= dt) make sure to register it
        // If multiple are registered - keep the earliest one

        void set_pending_sphere(float t_seconds, const Vector3 &contact_normal_world)
        {
            // Accept the collision if no collision is currently scheduled
            // OR if the new collision happens earlier than the existing one
            if (!has_sphere_ || t_seconds < t_sphere_)
            {
                has_sphere_ = true;
                t_sphere_ = t_seconds;
                n_sphere_ = contact_normal_world;
            }
        }

        /**
         * Ball A will hit Ball B in 0.7 seconds
         * Ball A will hit Ball C in 0.3 seconds
         *
         * Ball B collision detected: set_pending_sphere(0.7, Vector3{1, 0, 0});
         *  has_sphere = true;
         *  t_sphere_ = 0.7;
         *  n_sphere_ = {1, 0, 0} - points right (+X)
         *
         * Ball C collision detected: set_pending_sphere(0.3, Vector3{0, 1, 0});
         *  if (false || 0.3 < 0.7) -> evaluates to true
         *  t_sphere_ = 0.3;
         *  n_sphere_ = {0, 1, 0}; - points up (+Y)
         */

        // Getters
        const Point3 &center() const { return c; };
        float rad() const { return radius; }
        const Vector3 &direction() const { return dir; }
        float speed_u() const { return speed; }

        // Setters
        void set_center(const Point3 &p) { c = p; };
        void set_speed(float s) { speed = s; };
        void set_direction(const Vector3 &u)
        {
            dir = u;
            dir.normalize();
        };

    private:
        Point3 c;
        Vector3 dir; // normalized direction vector
        float speed; // scalar speed (units per second)
        float radius;

        bool has_sphere_ = false;
        float t_sphere_ = 0.0f;
        Vector3 n_sphere_ = {0, 0, 0};
    };
}; // namespace cg
