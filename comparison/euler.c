/* Project Euler 1 to 10 in plain C, one function per problem, for the line
   counts in COMPARISON.md (each function is counted from its signature to
   its closing brace). Build: gcc -O2 euler.c -o euler -lm */
#include <stdio.h>
#include <stdbool.h>
#include <string.h>

static const char *DIGITS_1000 =
    "73167176531330624919225119674426574742355349194934"
    "96983520312774506326239578318016984801869478851843"
    "85861560789112949495459501737958331952853208805511"
    "12540698747158523863050715693290963295227443043557"
    "66896648950445244523161731856403098711121722383113"
    "62229893423380308135336276614282806444486645238749"
    "30358907296290491560440772390713810515859307960866"
    "70172427121883998797908792274921901699720888093776"
    "65727333001053367881220235421809751254540594752243"
    "52584907711670556013604839586446706324415722155397"
    "53697817977846174064955149290862569321978468622482"
    "83972241375657056057490261407972968652414535100474"
    "82166370484403199890008895243450658541227588666881"
    "16427171479924442928230863465674813919123162824586"
    "17866458359124566529476545682848912883142607690042"
    "24219022671055626321111109370544217506941658960408"
    "07198403850962455444362981230987879927244284909188"
    "84580156166097919133875499200524063689912560717606"
    "05886116467109405077541002256983155200055935729725"
    "71636269561882670428252483600823257530420752963450";

static bool is_prime(long n) {
    if (n < 2) return false;
    for (long d = 2; d * d <= n; d++)
        if (n % d == 0) return false;
    return true;
}

static long problem_1(void) {
    long sum = 0;
    for (long i = 1; i < 1000; i++)
        if (i % 3 == 0 || i % 5 == 0) sum += i;
    return sum;
}

static long problem_2(void) {
    long sum = 0, a = 1, b = 2;
    while (b <= 4000000) {
        if (b % 2 == 0) sum += b;
        long next = a + b;
        a = b;
        b = next;
    }
    return sum;
}

static long problem_3(void) {
    long n = 600851475143L;
    for (long f = 2; f * f <= n; ) {
        if (n % f == 0) n /= f;
        else f++;
    }
    return n;
}

static bool is_palindrome(long n) {
    long rev = 0, rest = n;
    while (rest > 0) {
        rev = rev * 10 + rest % 10;
        rest /= 10;
    }
    return rev == n;
}

static long problem_4(void) {
    long best = 0;
    for (long a = 100; a < 1000; a++)
        for (long b = a; b < 1000; b++)
            if (a * b > best && is_palindrome(a * b)) best = a * b;
    return best;
}

static long gcd(long a, long b) {
    while (b != 0) {
        long t = a % b;
        a = b;
        b = t;
    }
    return a;
}

static long problem_5(void) {
    long l = 1;
    for (long i = 2; i <= 20; i++) l = l / gcd(l, i) * i;
    return l;
}

static long problem_6(void) {
    long sum = 0, squares = 0;
    for (long i = 1; i <= 100; i++) {
        sum += i;
        squares += i * i;
    }
    return sum * sum - squares;
}

static long problem_7(void) {
    long count = 0, n = 1;
    while (count < 10001)
        if (is_prime(++n)) count++;
    return n;
}

static long problem_8(void) {
    long best = 0;
    for (int i = 0; i + 13 <= 1000; i++) {
        long product = 1;
        for (int j = 0; j < 13; j++) product *= DIGITS_1000[i + j] - '0';
        if (product > best) best = product;
    }
    return best;
}

static long problem_9(void) {
    for (long a = 1; a < 1000; a++)
        for (long b = a + 1; b < 1000; b++) {
            long c = 1000 - a - b;
            if (c > b && a * a + b * b == c * c) return a * b * c;
        }
    return -1;
}

static long problem_10(void) {
    static bool composite[2000000];
    long sum = 0;
    for (long i = 2; i < 2000000; i++) {
        if (composite[i]) continue;
        sum += i;
        for (long j = i * i; j < 2000000; j += i) composite[j] = true;
    }
    return sum;
}

int main(void) {
    printf("%ld\n%ld\n%ld\n%ld\n%ld\n%ld\n%ld\n%ld\n%ld\n%ld\n", problem_1(), problem_2(),
           problem_3(), problem_4(), problem_5(), problem_6(), problem_7(), problem_8(),
           problem_9(), problem_10());
    return 0;
}
