static int clamp100(int x) { if (x < 0) return 0; if (x > 100) return 100; return x; }

int controller_update(int speed, int target, int prev_duty) {
    int error = target - speed;
    int duty = prev_duty;

    if (target <= 0) return 0;

    if (speed < 8 && target > 20) return 85;

    if (error > 10) duty = prev_duty + 10;
    else if (error < -10) duty = prev_duty - 8;
    else if (error > 3) duty = prev_duty + 3;
    else if (error < -3) duty = prev_duty - 3;

    if (duty < 40 && target > 0) duty = 40;
    return clamp100(duty);
}
