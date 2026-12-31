#include "Module5/ball_transform.hpp"
#include <algorithm>
#include <cmath>

namespace cg
{
    void BallTransform::update(SceneState &)
    {
        constexpr float dt = 1.0f / 72.0f; // Time per frame (13.89ms)
        constexpr float EPS_T = 1e-5f;     // Ignore near-zero collision times
        constexpr float NUDGE = 1e-3f;     // Prevent sticking to surfaces

        float t_remain = dt;

        // Allow up to two simulation substeps per frame
        for (int iter = 0; iter < 2 && t_remain > 0.0f; ++iter)
        {
            // Recalculate vecocity after any bounce
            const Vector3 v = dir * speed;

            /**
             * Following a technique called continuous collision detection (CCD)
             * The most important concenpt in this function is that the ball doesn't simply
             * move and then check whether it collided with something.
             * It calculates when a collision will happen before moving the ball
             *
             * Step 1 - Calculate the earliest collision
             * Step 2 - Move exactly to the collision point
             * Step 3 - Reflect the direction
             * Step 4 - Continue with the remaining time
             */

            float best_t = t_remain + 1.0f;
            Vector3 best_norm = {0, 0, 0};
            enum
            {
                NONE,
                SPHERE,
                PLANE
            } best_kind = NONE;

            // 1. Check pending sphere collision from the collision manager
            if (has_sphere_)
            {
                if (t_sphere_ > EPS_T && t_sphere_ <= t_remain)
                {
                    best_t = t_sphere_;
                    best_norm = n_sphere_;
                    best_kind = SPHERE;
                };
                has_sphere_ = false; // Prevent processing the event twice
            }

            // 2. Check collisions against all six planes
            for (const auto &pl : kPlanes)
            {
                // Signed distance from ball center to plane: n.dot(c) + d
                const float sc = pl.n.dot(Vector3(c)) + pl.d;

                // Velocity along the plane normal: n.dot(v)
                const float nv = pl.n.dot(v);

                // If the ball is not moving toward the plane,
                // skip this plane and continue to the next one
                if (nv >= 0.0f)
                    continue;

                // Solve sc + nv*t = radius to find time of contact
                const float t_hit = (radius - sc) / nv;

                // Keep only the earliest valid collision within this frame
                if (t_hit > EPS_T && t_hit <= t_remain && t_hit < best_t)
                {
                    best_t = t_hit;
                    best_norm = pl.n;
                    best_kind = PLANE;
                }
            }

            // 3. Process the earliest collision
            if (best_kind != NONE)
            {
                // Move the ball to impact: position = position + velocity*time
                c = Point3(c.x + v.x * best_t, c.y + v.y * best_t, c.z + v.z * best_t);
                t_remain -= best_t;

                // Reflect direction: R = D - 2(D.dot(N)N)
                dir = dir.reflect(best_norm).normalize();

                // Push slightly away from the contact surface
                c = Point3(c.x + best_norm.x * NUDGE, c.y + best_norm.y * NUDGE, c.z + best_norm.z * NUDGE);
            }
            else
            {
                // No collision: move for the remaining frame time
                c = Point3(c.x + v.x * t_remain, c.y * v.y * t_remain, c.z + v.z * t_remain);
                t_remain = 0.0f;
            }
        }
        // 4. Update the graphical transformation matrix
        load_identity();               // Reset previous transformations
        translate(c.x, c.y, c.z);      // Position the ball
        scale(radius, radius, radius); // Resize the unit sphere
    }
} // namespace cg