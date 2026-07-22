static int clamp100(int x) { if (x < 0) return 0; if (x > 100) return 100; return x; }

int controller_update(int speed, int target, int prev_duty) {
    int duty;

    if (target <= 0) return 0;
    else if (target <= 30) duty = 55;
    else if (target <= 50) duty = 68;
    else if (target <= 70) duty = 80;
    else if (target <= 90) duty = 90;
    else duty = 100;

    if (speed > target + 15) duty -= 15;
    else if (speed < target - 20) duty += 10;

    return clamp100(duty);
}
