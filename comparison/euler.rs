// Project Euler 1 to 10 in plain Rust, one function per problem, for the
// line counts in COMPARISON.md (each function is counted from its
// signature to its closing brace). Build: rustc -O euler.rs
const DIGITS_1000: &str = concat!(
    "73167176531330624919225119674426574742355349194934",
    "96983520312774506326239578318016984801869478851843",
    "85861560789112949495459501737958331952853208805511",
    "12540698747158523863050715693290963295227443043557",
    "66896648950445244523161731856403098711121722383113",
    "62229893423380308135336276614282806444486645238749",
    "30358907296290491560440772390713810515859307960866",
    "70172427121883998797908792274921901699720888093776",
    "65727333001053367881220235421809751254540594752243",
    "52584907711670556013604839586446706324415722155397",
    "53697817977846174064955149290862569321978468622482",
    "83972241375657056057490261407972968652414535100474",
    "82166370484403199890008895243450658541227588666881",
    "16427171479924442928230863465674813919123162824586",
    "17866458359124566529476545682848912883142607690042",
    "24219022671055626321111109370544217506941658960408",
    "07198403850962455444362981230987879927244284909188",
    "84580156166097919133875499200524063689912560717606",
    "05886116467109405077541002256983155200055935729725",
    "71636269561882670428252483600823257530420752963450"
);

fn is_prime(n: u64) -> bool {
    n >= 2 && (2..).take_while(|d| d * d <= n).all(|d| n % d != 0)
}

fn problem_1() -> u64 {
    (1..1000).filter(|i| i % 3 == 0 || i % 5 == 0).sum()
}

fn problem_2() -> u64 {
    let (mut sum, mut a, mut b) = (0, 1, 2);
    while b <= 4_000_000 {
        if b % 2 == 0 {
            sum += b;
        }
        (a, b) = (b, a + b);
    }
    sum
}

fn problem_3() -> u64 {
    let mut n = 600_851_475_143u64;
    let mut f = 2;
    while f * f <= n {
        if n % f == 0 {
            n /= f;
        } else {
            f += 1;
        }
    }
    n
}

fn is_palindrome(n: u64) -> bool {
    let s = n.to_string();
    s.chars().eq(s.chars().rev())
}

fn problem_4() -> u64 {
    let mut best = 0;
    for a in 100..1000u64 {
        for b in a..1000 {
            if a * b > best && is_palindrome(a * b) {
                best = a * b;
            }
        }
    }
    best
}

fn gcd(a: u64, b: u64) -> u64 {
    if b == 0 { a } else { gcd(b, a % b) }
}

fn problem_5() -> u64 {
    (2..=20).fold(1, |l, i| l / gcd(l, i) * i)
}

fn problem_6() -> u64 {
    let sum: u64 = (1..=100).sum();
    let squares: u64 = (1..=100).map(|i| i * i).sum();
    sum * sum - squares
}

fn problem_7() -> u64 {
    (2..).filter(|&n| is_prime(n)).nth(10_000).unwrap()
}

fn problem_8() -> u64 {
    let digits: Vec<u64> = DIGITS_1000.bytes().map(|b| (b - b'0') as u64).collect();
    digits.windows(13).map(|w| w.iter().product()).max().unwrap()
}

fn problem_9() -> u64 {
    for a in 1..1000u64 {
        for b in a + 1..1000 {
            let c = 1000 - a - b;
            if c > b && a * a + b * b == c * c {
                return a * b * c;
            }
        }
    }
    0
}

fn problem_10() -> u64 {
    let mut composite = vec![false; 2_000_000];
    let mut sum = 0;
    for i in 2..2_000_000usize {
        if composite[i] {
            continue;
        }
        sum += i as u64;
        for j in (i * i..2_000_000).step_by(i) {
            composite[j] = true;
        }
    }
    sum
}

fn main() {
    println!("{}", problem_1());
    println!("{}", problem_2());
    println!("{}", problem_3());
    println!("{}", problem_4());
    println!("{}", problem_5());
    println!("{}", problem_6());
    println!("{}", problem_7());
    println!("{}", problem_8());
    println!("{}", problem_9());
    println!("{}", problem_10());
}
