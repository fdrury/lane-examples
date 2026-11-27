// fannkuch-redux, single-threaded, same algorithm as Lane's fannkuch.lane.
fn main() {
    let n: usize = std::env::args().nth(1).map_or(10, |s| s.parse().unwrap());
    let mut perm = [0usize; 16];
    let mut count = [0usize; 16];
    let mut flipped = [0usize; 16];
    let mut rotated = n;
    let (mut checksum, mut perms, mut max_flips) = (0i64, 0u64, 0u32);
    for i in 0..n {
        perm[i] = i;
    }
    loop {
        flipped[..n].copy_from_slice(&perm[..n]);
        while rotated > 1 {
            count[rotated - 1] = rotated;
            rotated -= 1;
        }
        let mut flips = 0u32;
        while flipped[0] != 0 {
            let (mut lo, mut hi) = (0, flipped[0]);
            while lo < hi {
                flipped.swap(lo, hi);
                lo += 1;
                hi -= 1;
            }
            flips += 1;
        }
        max_flips = max_flips.max(flips);
        checksum += if perms % 2 == 0 { flips as i64 } else { -(flips as i64) };
        loop {
            if rotated == n {
                println!("{}\nPfannkuchen({}) = {}", checksum, n, max_flips);
                return;
            }
            let first = perm[0];
            for i in 0..rotated {
                perm[i] = perm[i + 1];
            }
            perm[rotated] = first;
            count[rotated] -= 1;
            if count[rotated] > 0 {
                break;
            }
            rotated += 1;
        }
        perms += 1;
    }
}
