static int clamp100(int x) { if (x < 0) return 0; if (x > 100) return 100; return x; }
static int limit_step(int step, int max_step) {
    if (step > max_step) return max_step;
    if (step < -max_step) return -max_step;
    return step;
}

int controller_update(int speed, int target, int prev_duty) {
    int error = target - speed;
    int step;
    int max_step;

    if (target <= 0) return 0;

    if (target < 50) { step = error / 4; max_step = 6; }
    else if (target < 80) { step = error / 3; max_step = 10; }
    else { step = error / 2; max_step = 14; }

    step = limit_step(step, max_step);

    if (prev_duty < 45 && target > 0) return 55;
    return clamp100(prev_duty + step);
}
