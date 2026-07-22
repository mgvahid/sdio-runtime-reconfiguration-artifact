static int clamp100(int x) { if (x < 0) return 0; if (x > 100) return 100; return x; }

int controller_update(int speed, int target, int prev_duty) {
    int error = target - speed;
    int desired = prev_duty;

    if (target <= 0) return 0;

    if (error > 8) desired = prev_duty + 5;
    else if (error < -8) desired = prev_duty - 5;
    else desired = prev_duty;

    if (desired < 45 && target > 0) desired = 45;
    return clamp100(desired);
}
