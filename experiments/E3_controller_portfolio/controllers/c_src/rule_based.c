static int clamp100(int x) { if (x < 0) return 0; if (x > 100) return 100; return x; }

int controller_update(int speed, int target, int prev_duty) {
    int error = target - speed;

    if (target <= 0) return 0;
    if (speed < 5 && target > 20) return 80;
    if (error > 30) return 95;
    if (error > 15) return 85;
    if (error > 5) return 75;
    if (error < -20) return 35;
    if (error < -8) return 50;

    return clamp100(prev_duty);
}
