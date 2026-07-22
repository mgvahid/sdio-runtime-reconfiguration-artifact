static int clamp100(int x) { if (x < 0) return 0; if (x > 100) return 100; return x; }
static int abs_i(int x) { return x < 0 ? -x : x; }

int controller_update(int speed, int target, int prev_duty) {
    int error = target - speed;
    if (target <= 0) return 0;

    if (abs_i(error) <= 6) return clamp100(prev_duty);
    if (error > 0) return clamp100(prev_duty + 8);
    return clamp100(prev_duty - 8);
}
