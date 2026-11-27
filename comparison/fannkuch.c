/* fannkuch-redux, single-threaded, same algorithm as Lane's fannkuch.lane. */
#include <stdio.h>
#include <stdlib.h>
int main(int argc, char **argv) {
    int n = argc > 1 ? atoi(argv[1]) : 10;
    int perm[16], count[16], flipped[16];
    int rotated = n;
    long long checksum = 0, perms = 0;
    int max_flips = 0;
    for (int i = 0; i < n; i++) { perm[i] = i; count[i] = 0; }
    for (;;) {
        for (int i = 0; i < n; i++) flipped[i] = perm[i];
        while (rotated > 1) { count[rotated - 1] = rotated; rotated--; }
        int flips = 0;
        while (flipped[0] != 0) {
            int lo = 0, hi = flipped[0];
            while (lo < hi) { int t = flipped[lo]; flipped[lo] = flipped[hi]; flipped[hi] = t; lo++; hi--; }
            flips++;
        }
        if (flips > max_flips) max_flips = flips;
        checksum += (perms % 2 == 0) ? flips : -flips;
        for (;;) {
            if (rotated == n) { printf("%lld\nPfannkuchen(%d) = %d\n", checksum, n, max_flips); return 0; }
            int first = perm[0];
            for (int i = 0; i < rotated; i++) perm[i] = perm[i + 1];
            perm[rotated] = first;
            count[rotated]--;
            if (count[rotated] > 0) break;
            rotated++;
        }
        perms++;
    }
}
