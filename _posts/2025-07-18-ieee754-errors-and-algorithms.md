---
title: "IEEE 754, Errors, and Algorithms"
date: 2025-07-18 12:00:00 +0900
categories: ["Numerical Methods"]
tags: ["floating-point", "stability", "ieee-754", "kahan-summation", "python"]
description: "Study note on floating-point representation, rounding errors, and stable summation, with Python examples."
status: "note"
note_type: "concept"
math: true
toc: true
permalink: "/posts/ieee754-errors-and-algorithms/"
projects: ["krylov-solvers"]
---

## 1. Motivation

Understand floating-point representation and rounding error, and compare the accuracy of summation algorithms.

### 1.1 IEEE 754 representation

IEEE 754 covers number formats, sign/exponent/fraction fields, rounding, overflow/underflow, NaN, and infinity handling. This note uses only the two binary formats binary32 and binary64.

Let $s$ be the sign bit, $E$ the stored (biased) exponent field, $f$ the fraction field, and $E_{\max}$ the all-ones exponent field (255 for binary32, 2047 for binary64). The value depends on $E$:

| Exponent field | Fraction | Value |
|-----------|------|------|
| $1\le E\le E_{\max}-1$ | any | normal number, $(-1)^s \times (1.f)_2 \times 2^{E-\text{bias}}$ |
| $E=0$ | $f\ne0$ | subnormal number, $(-1)^s \times (0.f)_2 \times 2^{1-\text{bias}}$ |
| $E=0$ | $f=0$ | signed zero, $+0$ or $-0$ |
| $E=E_{\max}$ | $f=0$ | $+\infty$ or $-\infty$ |
| $E=E_{\max}$ | $f\ne0$ | NaN |

The implicit leading bit is 1 for normal numbers and 0 for subnormal numbers. Subnormal numbers use the exponent $1-\text{bias}$, not $0-\text{bias}$, so they have the same spacing as the smallest normal numbers.

**Example by hand.** In binary, $6.25=110.01_2=1.1001_2\times2^2$. In binary64 the sign bit is 0, the exponent field is $E=2+1023=1025$, and the fraction field is $1001$ followed by 48 zeros.

The same fields can be read from Python:

```python
import struct

def fields(x: float) -> tuple[int, int, int]:
    bits = struct.unpack('>Q', struct.pack('>d', x))[0]
    return bits >> 63, (bits >> 52) & 0x7FF, bits & ((1 << 52) - 1)

for x in (6.25, 0.1, -0.0, 5e-324, float('inf'), float('nan')):
    s, E, f = fields(x)
    print(f"{x!r:>7}  s={s}  E={E:4d}  f={f:013x}")
```

```text
   6.25  s=0  E=1025  f=9000000000000
    0.1  s=0  E=1019  f=999999999999a
   -0.0  s=1  E=   0  f=0000000000000
 5e-324  s=0  E=   0  f=0000000000001
    inf  s=0  E=2047  f=0000000000000
    nan  s=0  E=2047  f=8000000000000
```

The 13 hexadecimal digits of $f$ are its 52 bits. The repeating pattern `999...` in $0.1$ is cut and rounded to `a`, because $0.1$ has no finite binary expansion. The number `5e-324` is $2^{-1074}$, the smallest positive subnormal number.

Special values also compare differently: `-0.0 == 0.0` is true, and `nan == nan` is false. Use `math.isnan` to test for NaN.

### 1.2 binary32 and binary64

| Format | Total | Sign | Exponent | Fraction | $p$ | Bias | Normal exponents |
|------|------------|------|----------|----------|------|------|------|
| binary32 | 32 | 1 | 8 | 23 | 24 | 127 | $-126$ to $127$ |
| binary64 | 64 | 1 | 11 | 52 | 53 | 1023 | $-1022$ to $1023$ |

All columns except the last two are bit counts. The precision $p$ counts the significand bits of a normal number: the stored fraction bits plus the implicit leading bit. A subnormal number has fewer significant bits.

`float` and `double` are language types, not format names. C++ implementations usually map them to binary32 and binary64, which `std::numeric_limits<T>::is_iec559` helps check. Python's `float` is binary64 on common platforms.

## 2. Rounding Errors

### 2.1 Machine epsilon, relative error, absolute error

Let $x$ be the exact real number and $fl(x)$ the floating-point number obtained by rounding $x$. The rounding mode in this note is round to nearest, ties to even.

$$
\epsilon_{absolute} = |x - fl(x)|,
\qquad
\epsilon_{relative} = \frac{|x - fl(x)|}{|x|}\quad(x\ne0).
$$

Two constants are both called "machine epsilon" in the literature:

- **Machine epsilon** in this note is the gap between 1 and the next larger number, $\epsilon=2^{1-p}$. For binary64, $\epsilon=2^{-52}$, which is Python's `sys.float_info.epsilon` and C++'s `std::numeric_limits<double>::epsilon()`.
- **Unit roundoff** is $u=\epsilon/2=2^{-p}$. For binary64, $u=2^{-53}$. Goldberg's "machine epsilon" and the `eps` of Ogita, Rump, and Oishi are this $u$.

If $|x|$ is in the normal range, then

$$
fl(x)=x(1+\delta),\qquad |\delta|\le u .
$$

Below the normal range this relative bound can fail. There the absolute error is at most half the subnormal spacing, which is $2^{-1075}$ for binary64.

**Example.** `Fraction` stores a float exactly, so the relative error can be computed exactly and rounded only for printing:

```python
from fractions import Fraction

u = Fraction(1, 2**53)

def show_error(name: str, exact: Fraction) -> None:
    stored = Fraction(float(exact))  # float() rounds to nearest, ties to even
    relative = abs(exact - stored) / exact
    print(f"{name:<13} relative error = {float(relative):.2e} = {float(relative / u):.2g} u")

show_error("0.1", Fraction(1, 10))
show_error("1/3", Fraction(1, 3))
show_error("0.5", Fraction(1, 2))
show_error("1.5 * 2^-1074", Fraction(3, 2**1075))
```

```text
0.1           relative error = 5.55e-17 = 0.5 u
1/3           relative error = 5.55e-17 = 0.5 u
0.5           relative error = 0.00e+00 = 0 u
1.5 * 2^-1074 relative error = 3.33e-01 = 3e+15 u
```

The first two errors are below $u$, and $0.5$ is stored exactly. The last value is in the subnormal range. Its absolute error is only $2^{-1075}$, but its relative error is $1/3$, far above $u$.

### 2.2 Error types and exceptions

- **Truncation (approximation) error:** the error from replacing an infinite process or a continuous problem by a finite one, such as cutting off a Taylor series or replacing a derivative by a difference quotient. It is present even in exact arithmetic.
- **Rounding error:** the error from representing a real number or the result of an operation in a finite format. Storing $0.1$ in binary64 is an example. Cutting off the digits of an expansion is rounding toward zero, so it belongs here.
- **Overflow:** the rounded result is too large for the format. With round to nearest in binary64, this happens when the exact result has magnitude at least $2^{1024}-2^{970}$, and the default result is $\pm\infty$.
- **Underflow:** a nonzero result is smaller in magnitude than the smallest normal number, $2^{-1022}$ in binary64. The result is rounded to a subnormal number or zero, and relative accuracy can be lost. A sum or difference of two floating-point numbers that falls in this range is exact; products and quotients need not be.
- **Error magnification:** an existing error grows because the problem is ill-conditioned. If $x$ and $y$ have relative errors at most $\delta$, the exact difference of the perturbed values has relative error at most $\delta\,(|x|+|y|)/|x-y|$ for $x\ne y$. This is a property of the problem, not of the rounding in the subtraction.

The total computational error combines these sources. An iterative method, for example, has a truncation error from stopping after finitely many steps and a rounding error from each step. An unstable algorithm can also magnify rounding errors when the problem itself is well-conditioned.

**Example: truncation against rounding.** Approximate $f'(1)$ for $f(x)=e^x$ by $(f(1+h)-f(1))/h$. The truncation error is about $\tfrac h2|f''(1)|$, which shrinks with $h$. The rounding errors in the two function values are divided by $h$, so their contribution is of order $u|f(1)|/h$, which grows as $h$ shrinks.

```python
import math

for i in (1, 4, 7, 8, 9, 12, 15, 16):
    h = 10.0**-i
    quotient = (math.exp(1.0 + h) - math.exp(1.0)) / h
    print(f"h = 1e-{i:02d}  relative error = {abs(quotient - math.e) / math.e:.1e}")
```

```text
h = 1e-01  relative error = 5.2e-02
h = 1e-04  relative error = 5.0e-05
h = 1e-07  relative error = 5.1e-08
h = 1e-08  relative error = 2.4e-09
h = 1e-09  relative error = 7.9e-08
h = 1e-12  relative error = 1.6e-04
h = 1e-15  relative error = 1.4e-01
h = 1e-16  relative error = 1.0e+00
```

The total error is smallest near $h\approx\sqrt u\approx10^{-8}$, where the two parts are of similar size. For $h=10^{-16}$, $1+h$ rounds to 1 and the quotient is 0.

**Example: avoidable overflow and underflow.** The result of $\sqrt{x^2+y^2}$ can be representable when $x^2$ is not. Dividing by the larger magnitude first avoids the problem:

```python
import math

def norm_naive(x: float, y: float) -> float:
    return math.sqrt(x * x + y * y)

def norm_scaled(x: float, y: float) -> float:
    m = max(abs(x), abs(y))
    if m == 0.0:
        return 0.0
    return m * math.sqrt((x / m)**2 + (y / m)**2)

for x, y in ((3.0, 4.0), (3e200, 4e200), (3e-200, 4e-200)):
    print(f"x = {x:g}, y = {y:g}: naive = {norm_naive(x, y):g}, scaled = {norm_scaled(x, y):g}")
```

```text
x = 3, y = 4: naive = 5, scaled = 5
x = 3e+200, y = 4e+200: naive = inf, scaled = 5e+200
x = 3e-200, y = 4e-200: naive = 0, scaled = 5e-200
```

In the second case $x^2$ overflows to infinity. In the third it underflows to zero. In practice, use the library function `math.hypot`, or `std::hypot` in C++.

#### Absorption

Let $x$ and $y$ be finite binary64 numbers of either sign, with $x$ normal and $2^e\le|x|<2^{e+1}$. The spacing of the numbers in this interval is $\operatorname{ulp}(x)=2^{e-52}$. The term $y$ is absorbed, meaning $fl(x+y)=x$, exactly when $x+y$ lies in the set of real numbers that round to $x$. With ties to even:

- **Usual case:** $y$ is absorbed if $|y|<\tfrac12\operatorname{ulp}(x)$, and is not absorbed if $|y|>\tfrac12\operatorname{ulp}(x)$. At $|y|=\tfrac12\operatorname{ulp}(x)$ it is absorbed only when the last significand bit of $x$ is 0.
- **Exception:** if $|x|=2^e$ with $e>-1022$ and $y$ has the opposite sign, the spacing on that side is halved. Then $y$ is absorbed exactly when $|y|\le\tfrac14\operatorname{ulp}(x)$.

So $|y|\le\tfrac14\operatorname{ulp}(x)$ is sufficient in every case. The threshold depends on the size of $x$ and on the rounding mode. A fixed bound on $|x-y|$ does not work in either direction:

- For $x=2^{53}$ and $y=2$, $|x-y|>2^{52}$, but $x+y=2^{53}+2$ is representable and differs from $x$.
- For $x=1$ and $y=2^{-53}$, $|x-y|<1$, but $fl(x+y)=1$.

The two examples and the exception at a power of two can be checked directly:

```python
import math

print(math.ulp(2.0**53), math.ulp(1.0) == 2.0**-52)
print(2.0**53 + 1.0 == 2.0**53)    # tie, last bit of x is 0: absorbed
print(2.0**53 + 2.0 == 2.0**53)    # one ulp: not absorbed
print(1.0 + 2.0**-53 == 1.0)       # half an ulp, same sign: absorbed
print(1.0 - 2.0**-53 == 1.0)       # half an ulp, opposite sign: not absorbed
print(1.0 - 2.0**-54 == 1.0)       # quarter of an ulp, opposite sign: absorbed
```

```text
2.0 True
True
False
True
False
True
```

#### Loss of significance

Subtracting nearby numbers can cause loss of significance. For $x\ge0$, consider

$$
f_1(x)=\sqrt{x}(\sqrt{x+1}-\sqrt{x}),\qquad
f_2(x)=\frac{\sqrt{x}}{\sqrt{x+1}+\sqrt{x}}.
$$

These expressions are equal in exact arithmetic. The sum $\sqrt{x+1}+\sqrt{x}$ is positive, so $f_1$ can be multiplied and divided by it:

$$
\sqrt{x}(\sqrt{x+1}-\sqrt{x})
=\sqrt{x}\,\frac{(x+1)-x}{\sqrt{x+1}+\sqrt{x}}
=\frac{\sqrt{x}}{\sqrt{x+1}+\sqrt{x}}.
$$

Both tend to $1/2$ as $x\to\infty$. Only $f_1$ subtracts nearby numbers. The first experiment uses decimal arithmetic with 50 significant digits:

```python

import decimal
from decimal import Decimal
import math 

decimal.getcontext().prec = 50


f1 = lambda x : Decimal(x).sqrt()*((Decimal(x+1)).sqrt()-(Decimal(x)).sqrt())
f2 = lambda x : Decimal(x).sqrt()/((Decimal(x+1)).sqrt()+(Decimal(x)).sqrt())


for i in range(0,54):
    print(f"at {pow(10,i):d}, \t f1(x) = {f1(pow(10,i))} \t f2(x) = {f2(pow(10,i))}")


```

The last line of the output is

```text
at 100000000000000000000000000000000000000000000000000000, 	 f1(x) = 0E-46 	 f2(x) = 0.5
```

This experiment does not use binary64. `Decimal` rounds each operation to 50 decimal digits, while binary64 keeps 53 bits, about 16 decimal digits. The same formulas in binary64 fail much earlier:

```python
import math

def f1_binary64(x: float) -> float:
    return math.sqrt(x) * (math.sqrt(x + 1.0) - math.sqrt(x))

def f2_binary64(x: float) -> float:
    return math.sqrt(x) / (math.sqrt(x + 1.0) + math.sqrt(x))

for i in (0, 4, 8, 12, 14, 15, 16):
    x = 10.0**i
    print(f"1e{i:02d}  f1 = {f1_binary64(x):.16f}  f2 = {f2_binary64(x):.16f}")
```

```text
1e00  f1 = 0.4142135623730951  f2 = 0.4142135623730951
1e04  f1 = 0.4999875006248544  f2 = 0.4999875006249609
1e08  f1 = 0.5000000055588316  f2 = 0.4999999987500000
1e12  f1 = 0.5000038072466850  f2 = 0.4999999999998750
1e14  f1 = 0.5029141902923584  f2 = 0.4999999999999987
1e15  f1 = 0.5890201144234052  f2 = 0.4999999999999998
1e16  f1 = 0.0000000000000000  f2 = 0.5000000000000000
```

The cause is the same in both experiments. Each square root is rounded with a small relative error, so its absolute error is up to about $u\sqrt{x}$, where $u$ is the unit roundoff of the arithmetic in use. The exact difference $\sqrt{x+1}-\sqrt{x}$ is only about $1/(2\sqrt{x})$. The subtraction itself adds little or no error, but it removes the matching leading digits and leaves the earlier errors, whose relative size is now of order

$$
\frac{u\sqrt{x}}{1/(2\sqrt{x})}=2ux .
$$

Accuracy is therefore lost completely when $x$ is near $1/u$: about $10^{16}$ in binary64 and about $10^{50}$ in the 50-digit experiment. In binary64 the sum $x+1$ is also rounded, and for $x=10^{16}$ the 1 is absorbed. In the `Decimal` code, `x+1` is an exact Python integer, so its zero comes only from the square roots. The function $f_2$ adds two positive numbers, so it has no cancellation.

### 2.3 Non-associativity

Rounding makes floating-point addition nonassociative.

```python

# Example in Python
a = 1e20
b = -1e20
c = 3.14

print((a + b) + c)  # prints 3.14
print(a + (b + c))  # prints 0.0
```

In the second line, $c$ is absorbed: $\operatorname{ulp}(10^{20})=16384$, so $b+c$ rounds to $b$ and $a+b=0$. In the first line the large terms cancel exactly before $c$ is added.

The effect does not need extreme values:

```python
print((0.1 + 0.2) + 0.3)
print(0.1 + (0.2 + 0.3))
```

```text
0.6000000000000001
0.6
```

For this reason a parallel sum, which groups the terms differently from a serial loop, can return a different result for the same data.

## 3. Precision Algorithms

### TwoSum and Kahan summation

These are different algorithms. **TwoSum** takes two numbers and returns the rounded sum and its exact rounding error. **Kahan compensated summation** takes a list and returns one approximate sum, using a running correction.

With round to nearest and no overflow, `two_sum` returns $(s,e)$ with $s=fl(a+b)$ and $s+e=a+b$ exactly, for $a$ and $b$ of any relative size:

```python
def two_sum(a: float, b: float) -> tuple[float, float]:
    s = a + b
    z = s - a
    e = (a - (s - z)) + (b - z)
    return s, e

print(two_sum(1e16, 1.0))
print(two_sum(1.0, 1e16))
```

```text
(1e+16, 1.0)
(1e+16, 1.0)
```

The rounded sum loses the 1, and the second output recovers it, in either order of the arguments.

Kahan summation feeds the recovered error into the next step:

```python
def kahan_sum(x: list[float]) -> float:
    c = 0.0  # current error
    t = 0.0  # global sum
    for x_ele in x:
        y = x_ele - c
        total = t + y          # rounded sum
        c = (total - t) - y    # minus the part of y that was lost
        t = total
    return t
```

In real arithmetic `c` is always 0. A C++ compiler that is allowed to use real-number algebra, for example with GCC's or Clang's `-ffast-math`, may therefore remove the correction. Compile this code without that option.

Let $s=\sum_{i=1}^n x_i$ be the exact sum and $\hat s$ the returned value. The inputs are finite, no operation overflows, and rounding is to nearest with unit roundoff $u$. The **absolute** error satisfies

$$
|\hat s-s|\le \left(3u+O(nu^2)\right)\sum_{i=1}^n|x_i| .
$$

Goldberg's Theorem 8 states the constant $2u$. Hallman and Ipsen point out that $2u$ applies to the sum together with its final correction, and that the returned sum alone needs $3u$. For comparison, adding the terms from left to right gives $\left((n-1)u+O(n^2u^2)\right)\sum|x_i|$. The leading term for Kahan summation does not grow with $n$.

For $s\ne0$, dividing by $|s|$ gives a **relative** error bound of about $3u\,\kappa$, where

$$
\kappa=\frac{\sum_{i=1}^n|x_i|}{\left|\sum_{i=1}^n x_i\right|}
$$

is the condition number of the sum. If all terms have the same sign, $\kappa=1$. With severe cancellation $\kappa$ is large and the result can have no correct digits: `kahan_sum([1.0, 1e100, 1.0, -1e100])` returns `0.0`, but the exact sum is 2.

### Neumaier (1974)

Kahan's correction can fail when the next term is larger than the partial sum. Neumaier's Algorithm IV, which he calls the improved Kahan–Babuška method, compares the **partial sum before the addition**, `t`, with the new term, and recovers the lost part from the smaller of the two. The corrections are added separately and applied once at the end.

```python
def neumaier_sum(x: list[float]) -> float:
    c = 0.0
    t = 0.0
    for x_ele in x:
        total = t + x_ele
        if abs(t) >= abs(x_ele):
            c += (t - total) + x_ele  # low-order part of x_ele was lost
        else:
            c += (x_ele - total) + t  # low-order part of t was lost
        t = total
    return t + c
```

**Example by hand.** For `[1.0, 1e100, 1.0, -1e100]`:

| `x_ele` | `total` | Branch | Added to `c` | `c` |
|---|---|---|---|---|
| 1 | 1 | `else` | 0 | 0 |
| $10^{100}$ | $10^{100}$ | `else` | 1 (from `t`) | 1 |
| 1 | $10^{100}$ | `if` | 1 (from `x_ele`) | 2 |
| $-10^{100}$ | 0 | `if` | 0 | 2 |

The result is `t + c` $=0+2=2$. Kahan summation returns 0 because it loses both ones. Its correction recovers only the lost part of the new term, so the first 1, which was in `t`, is gone after the second step. The second 1 is recovered, but it is then combined with $-10^{100}$ and absorbed.

With round to nearest and no overflow, each bracketed correction equals the rounding error of `t + x_ele` exactly. If every partial sum is exact, as for small integers, then every correction is 0. Rounding errors remain in the accumulation of `c` and in the final `t + c`.

Under the same assumptions as above and $nu<1$, Ogita, Rump, and Oishi prove for the mathematically identical cascaded summation that

$$
|\hat s-s|\le u|s|+\gamma_{n-1}^2\sum_{i=1}^n|x_i|,
\qquad \gamma_k=\frac{ku}{1-ku}.
$$

Neumaier's own bound (IV,12) has the same form. For $nu\le\tfrac13$,

$$
|\hat s-s|\le u|s|+u^2\left(\tfrac34n^2+n\right)\sum_{i=1}^n|x_i| .
$$

By the first bound, for $s\ne0$ the relative error is at most $u+\gamma_{n-1}^2\kappa$. The condition number is multiplied by about $n^2u^2$ instead of $3u$. The result is as if computed in twice the working precision and then rounded, so it is still not exact: for $\kappa$ near $1/(n^2u^2)$ or larger there is no guarantee. `neumaier_sum([1.0, 1e100, 1.0, -1e100])` returns `2.0`, but `neumaier_sum([1e100, 1e50, 1.0, -1e50, -1e100])` returns `0.0` instead of 1.

Both functions require finite inputs. An infinite input makes the correction `inf - inf`, so they can return NaN even when the ordinary sum is infinite.

### Superaccumulator

A superaccumulator adds binary64 numbers without any rounding and rounds once at the end. Every finite binary64 number is an integer multiple of $2^{-1074}$. With exponent field $E$ and fraction field $f$ read as an integer,

$$
|x|=M\cdot2^{k-1074},\qquad
(M,k)=\begin{cases}
(f,\,0) & E=0,\\
(2^{52}+f,\,E-1) & 1\le E\le 2046.
\end{cases}
$$

Bit $i$ of $M$ therefore has weight $2^{k+i-1074}$ and is counted in bin $k+i$. The lowest bin, 0, has weight $2^{-1074}$. The highest is $2045+52=2097$, with weight $2^{1023}$. All finite inputs fit in 2098 bins.

```python
import math
import struct

BINS = 2098      # bin i has weight 2**(i - 1074), for 0 <= i <= 2097
MIN_EXP = -1074

def float_to_bits(x: float) -> tuple[int, int, int]:
    bits = struct.unpack('>Q', struct.pack('>d', x))[0]
    signed_bit = (bits >> 63) & 1
    exponent = (bits >> 52) & 0x7FF
    mantissa = bits & ((1 << 52) - 1)
    return signed_bit, exponent, mantissa

def round_to_binary64(n: int) -> float:
    """Round n * 2**MIN_EXP to nearest, ties to even."""
    sign = -1.0 if n < 0 else 1.0
    n = abs(n)
    shift = max(n.bit_length() - 53, 0)
    q = n >> shift
    rest = n - (q << shift)
    half = (1 << shift) >> 1
    if rest > half or (rest == half and shift > 0 and q & 1):
        q += 1
    if q.bit_length() + shift + MIN_EXP > 1024:
        return sign * math.inf
    return sign * math.ldexp(q, shift + MIN_EXP)  # exact

def superacc(x_list: list[float]) -> float:
    acc = [0] * BINS  # signed integer counters
    has_nan = has_pos_inf = has_neg_inf = False

    for x in x_list:
        sign_bit, expo, mantissa = float_to_bits(x)

        if expo == 2047:  # special values: record and keep reading
            if mantissa != 0:
                has_nan = True
            elif sign_bit == 0:
                has_pos_inf = True
            else:
                has_neg_inf = True
            continue

        if expo == 0:  # subnormal or zero
            man, k = mantissa, 0
        else:  # normal
            man, k = (1 << 52) | mantissa, expo - 1

        step = -1 if sign_bit else 1
        for i in range(man.bit_length()):
            if (man >> i) & 1:
                acc[k + i] += step

    if has_nan or (has_pos_inf and has_neg_inf):
        return math.nan
    if has_pos_inf:
        return math.inf
    if has_neg_inf:
        return -math.inf

    # Carry propagation: leave one binary digit in each bin.
    total = 0
    carry = 0
    for i, count in enumerate(acc):
        count += carry
        total |= (count & 1) << i
        carry = count >> 1  # floor, so a negative carry is kept
    total += carry << BINS  # the remaining carry holds the sign and any high bits

    return round_to_binary64(total)
```

The return contract is:

- **Finite inputs:** the exact sum rounded once, to nearest with ties to even. The order of the inputs does not matter. The result is $\pm\infty$ only if the exact sum itself rounds to overflow; large intermediate sums are harmless.
- **NaN:** returned if any input is NaN, or if both $+\infty$ and $-\infty$ occur. Otherwise an infinite input gives the infinity of that sign.
- **Zero:** an exact sum of zero, including an empty list, returns `+0.0`. This differs from IEEE 754 addition when every input is `-0.0`.

A few calls show the contract:

```python
tiny = 5e-324
largest = 1.7976931348623157e308

print(superacc([1e100, 1e50, 1.0, -1e50, -1e100]))
print(superacc([largest, largest, -largest]))  # a running sum would overflow
print(superacc([1.0, 2.0**-53]))               # tie, rounds to even
print(superacc([1.0, 2.0**-53, tiny]))         # just above the tie, rounds up
print(superacc([math.inf, 1.0]), superacc([math.inf, -math.inf]))
```

```text
1.0
1.7976931348623157e+308
1.0
1.0000000000000002
inf nan
```

The counters are exact because Python integers have no fixed width. In C++, a signed 64-bit counter is safe for fewer than $2^{62}$ inputs, carries included, and the final carry needs space above bin 2097.

### Comparison

| Method | Work per term | Bound on the absolute error |
|---|---|---|
| Left to right | 1 addition | $\left((n-1)u+O(n^2u^2)\right)\sum\lvert x_i\rvert$ |
| Kahan | 4 additions | $\left(3u+O(nu^2)\right)\sum\lvert x_i\rvert$ |
| Neumaier | 4 additions, 1 comparison | $u\lvert s\rvert+\gamma_{n-1}^2\sum\lvert x_i\rvert$ |
| Superaccumulator | up to 53 counter updates | one rounding of the exact sum |

The experiment uses the functions defined above. The exact sum is computed with `Fraction`:

```python
import random
from fractions import Fraction

def naive_sum(x: list[float]) -> float:
    t = 0.0
    for x_ele in x:
        t += x_ele
    return t

rng = random.Random(0)
positive = [rng.random() for _ in range(100_000)]
wide = [rng.random() * 10.0**rng.randint(-12, 12) for _ in range(20_000)]
cancelling = wide + [-v for v in wide] + [1.0]  # exact sum is 1
rng.shuffle(cancelling)

cases = {
    "0.1, 100000 times": [0.1] * 100_000,
    "random in [0, 1)": positive,
    "random, sum is 1": cancelling,
    "1, 1e100, 1, -1e100": [1.0, 1e100, 1.0, -1e100],
    "1e100, 1e50, 1, ...": [1e100, 1e50, 1.0, -1e50, -1e100],
}

print(f"{'relative error':<20} {'kappa':>7} {'naive':>8} {'Kahan':>8} {'Neumaier':>8} {'superacc':>8}")
for name, x in cases.items():
    exact = sum(map(Fraction, x))
    kappa = sum(abs(Fraction(v)) for v in x) / abs(exact)
    errors = [
        float(abs(Fraction(method(x)) - exact) / abs(exact))
        for method in (naive_sum, kahan_sum, neumaier_sum, superacc)
    ]
    print(f"{name:<20} {float(kappa):7.0e} " + " ".join(f"{e:8.1e}" for e in errors))
```

```text
relative error         kappa    naive    Kahan Neumaier superacc
0.1, 100000 times      1e+00  1.9e-12  5.6e-17  5.6e-17  5.6e-17
random in [0, 1)       1e+00  1.8e-15  3.3e-17  3.3e-17  3.3e-17
random, sum is 1       9e+14  2.7e-02  1.2e-04  0.0e+00  0.0e+00
1, 1e100, 1, -1e100   1e+100  1.0e+00  1.0e+00  0.0e+00  0.0e+00
1e100, 1e50, 1, ...   2e+100  1.0e+00  1.0e+00  1.0e+00  0.0e+00
```

These are single data sets, while the bounds describe the worst case, so an observed error can be much smaller than its bound.

- **$\kappa=1$:** Kahan and Neumaier already reach the accuracy of one final rounding. More work brings no visible gain here.
- **Random terms with sum 1:** with $\kappa\approx9\times10^{14}$, Kahan summation keeps only about four correct digits, while Neumaier summation returns the exact sum in this run.
- **Hand-made cases:** these separate the methods completely. In the last one, only the superaccumulator is correct.

`naive_sum` is written as a loop on purpose. Since Python 3.12, the built-in `sum` uses a more accurate algorithm for floats. Python's `math.fsum` returns a correctly rounded sum on common platforms and is the practical choice when that accuracy is needed.

## Review references

- [Goldberg, What Every Computer Scientist Should Know About Floating-Point Arithmetic](https://docs.oracle.com/cd/E19957-01/806-3568/ncg_goldberg.html): review of representation, rounding, cancellation, and compensated summation.
- [Ogita–Rump–Oishi, Accurate Sum and Dot Product](https://www.tuhh.de/ti3/paper/rump/OgRuOi05.pdf): review of the distinction between TwoSum, error-free transformations, and summation error.
- [Neumaier, Rundungsfehleranalyse einiger Verfahren zur Summation endlicher Summen](https://arnold-neumaier.at/scan/01.pdf), ZAMM 54 (1974), 39–51: Algorithm IV (IV,1), the exactness of its inner subtraction (Satz 2), and its error bound (IV,12). In German.
- [Hallman–Ipsen, Precision-aware Deterministic and Probabilistic Error Bounds for Floating Point Summation](https://arxiv.org/abs/2203.15928): the constant in the error bound for the sum returned by Kahan summation (Corollary 4.2, Remark 4.3).
