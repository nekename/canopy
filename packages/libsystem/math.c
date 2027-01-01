/* What macOS's libm has and openlibm and PureDarwin lack. Names with two underscores stand for macros and for functions
 * that are not in the C standard. */
#include <fenv.h>
#include <openlibm/openlibm_math.h>

double __exp10(double);
float __exp10f(float);

/* The state of the x87 and of SSE, which have to agree */
const fenv_t _FE_DFL_ENV = { 0x037f, 0, 0x1f80 };
const fenv_t _FE_DFL_DISABLE_SSE_DENORMS_ENV = { 0x037f, 0, 0x9fc0 };

int
fegetenv(fenv_t *env)
{
	*env = (fenv_t){ 0 };
	__asm__("fnstcw %0; fnstsw %1; stmxcsr %2" : "=m"(env->__control), "=m"(env->__status), "=m"(env->__mxcsr));
	return 0;
}

int
fesetenv(const fenv_t *env)
{
	struct { unsigned short control, pad, status, rest[11]; } x87;

	__asm__ volatile("fnstenv %0" : "=m"(x87));
	x87.control = env->__control;
	x87.status = env->__status;
	__asm__ volatile("fldenv %0; ldmxcsr %1" : : "m"(x87), "m"(env->__mxcsr)
	    : "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
	return 0;
}

static int
set_status(int status, int mask)
{
	fenv_t env;

	fegetenv(&env);
	mask &= FE_ALL_EXCEPT;
	env.__status = (env.__status & ~mask) | (status & mask);
	env.__mxcsr = (env.__mxcsr & ~mask) | (status & mask);
	return fesetenv(&env);
}

int
fetestexcept(int mask)
{
	fenv_t env;

	fegetenv(&env);
	return (env.__status | env.__mxcsr) & mask & FE_ALL_EXCEPT;
}

int feclearexcept(int mask) { return set_status(0, mask); }
int fesetexceptflag(const fexcept_t *flag, int mask) { return set_status(*flag, mask); }

int
fegetexceptflag(fexcept_t *flag, int mask)
{
	*flag = fetestexcept(mask);
	return 0;
}

int
feraiseexcept(int mask)
{
	set_status(mask, mask);
	__asm__ volatile("fwait");
	return 0;
}

int
fegetround(void)
{
	fenv_t env;

	fegetenv(&env);
	return env.__control & FE_TOWARDZERO;
}

int
fesetround(int mode)
{
	fenv_t env;

	if (mode & ~FE_TOWARDZERO) {
		return -1;
	}
	fegetenv(&env);
	env.__control = (env.__control & ~FE_TOWARDZERO) | mode;
	env.__mxcsr = (env.__mxcsr & ~(FE_TOWARDZERO << 3)) | mode << 3;
	return fesetenv(&env);
}

int
feholdexcept(fenv_t *env)
{
	fenv_t quiet;

	fegetenv(env);
	quiet = *env;
	quiet.__control |= FE_ALL_EXCEPT;
	quiet.__mxcsr |= FE_ALL_EXCEPT << 7;
	quiet.__status = 0;
	quiet.__mxcsr &= ~FE_ALL_EXCEPT;
	return fesetenv(&quiet);
}

int
feupdateenv(const fenv_t *env)
{
	int raised = fetestexcept(FE_ALL_EXCEPT);

	fesetenv(env);
	return feraiseexcept(raised);
}

int __fegetfltrounds(void) { return "\1\3\2"[fegetround() >> 10]; }

/* Older names */
int matherr(void *exception) { return 0; }
double drem(double x, double y) { return remainder(x, y); }
int finite(double x) { return __builtin_isfinite(x); }
double gamma(double x) { return lgamma(x); }
double significand(double x) { return x == 0 || !finite(x) ? x : scalbn(x, -ilogb(x)); }
double scalb(double x, double n) { return n == rint(n) && fabs(n) < 1e6 ? scalbn(x, n) : x * exp2(n); }
double nextafterd(double x, long double y) { return nexttoward(x, y); }
long rinttol(double x) { return lrint(x); }
long roundtol(double x) { return lround(x); }

long double
nearbyintl(long double x)
{
	volatile long double result = x;
	fenv_t env;

	feholdexcept(&env);
	result = rintl(result);
	fesetenv(&env);
	return result;
}

double __inf(void) { return __builtin_inf(); }
float __inff(void) { return __builtin_inff(); }
long double __infl(void) { return __builtin_infl(); }
float not_a_number(void) __asm__("___nan");
float not_a_number(void) { return __builtin_nanf(""); }
/* The results are FP_NAN, FP_INFINITE, FP_ZERO, FP_NORMAL and FP_SUBNORMAL of macOS. */
int __fpclassify(double x) { return __builtin_fpclassify(1, 2, 4, 5, 3, x); }
int __isnan(double x) { return __builtin_isnan(x); }
int __isinf(double x) { return __builtin_isinf(x); }

#define TEST(name) \
	int __##name##d(double x) { return __builtin_##name(x) != 0; } \
	int __inline_##name##d(double x) { return __builtin_##name(x) != 0; } \
	int __inline_##name##f(float x) { return __builtin_##name(x) != 0; } \
	int __inline_##name##l(long double x) { return __builtin_##name(x) != 0; }
TEST(isfinite) TEST(isinf) TEST(isnan) TEST(isnormal) TEST(signbit)

/* Sine and cosine of multiples of pi, which are exact for multiples of 1/2 */
void
__sincospi(double x, double *sine, double *cosine)
{
	double turn = 2 * (x / 2 - rint(x / 2)), quarter = rint(2 * turn), angle = (turn - quarter / 2) * 0x1.921fb54442d18p+1;
	double s = sin(angle), c = cos(angle);

	switch ((int)quarter & 3) {
	case 0: *sine = s; *cosine = c; break;
	case 1: *sine = c; *cosine = -s; break;
	case 2: *sine = -s; *cosine = -c; break;
	case 3: *sine = -c; *cosine = s; break;
	}
}

double __sinpi(double x) { double s, c; __sincospi(x, &s, &c); return s; }
double __cospi(double x) { double s, c; __sincospi(x, &s, &c); return c; }
double __tanpi(double x) { double s, c; __sincospi(x, &s, &c); return s / c; }
float __sinpif(float x) { return __sinpi(x); }
float __cospif(float x) { return __cospi(x); }
float __tanpif(float x) { return __tanpi(x); }
void __sincospif(float x, float *sine, float *cosine) { double s, c; __sincospi(x, &s, &c); *sine = s; *cosine = c; }
void __sincos(double x, double *sine, double *cosine) { *sine = sin(x); *cosine = cos(x); }
void __sincosf(float x, float *sine, float *cosine) { *sine = sinf(x); *cosine = cosf(x); }

/* Functions for vectors, which <simd/math.h> calls. The larger ones are passed in the registers of AVX. */
typedef float f4 __attribute__((ext_vector_type(4))), f8 __attribute__((ext_vector_type(8))), f16 __attribute__((ext_vector_type(16)));
typedef double d2 __attribute__((ext_vector_type(2))), d4 __attribute__((ext_vector_type(4))), d8 __attribute__((ext_vector_type(8)));
#define YMM __attribute__((target("avx2")))
#define ZMM __attribute__((target("avx512f")))
#define EACH(v, x, value) for (int i = 0; i < sizeof(v) / sizeof((x)[0]); i++) x[i] = value; return x;
#define UNARY(name, f, v) v _simd_##name##_##v(v x) { EACH(v, x, f(x[i])) }
#define BINARY(name, f, v) v _simd_##name##_##v(v x, v y) { EACH(v, x, f(x[i], y[i])) }
#define TERNARY(name, f, v) v _simd_##name##_##v(v x, v y, v z) { EACH(v, x, f(x[i], y[i], z[i])) }
#define ALL(KIND, name, function) KIND(name, function##f, f4) YMM KIND(name, function##f, f8) ZMM KIND(name, function##f, f16) \
	KIND(name, function, d2) YMM KIND(name, function, d4) ZMM KIND(name, function, d8)
#define ALL1(f) ALL(UNARY, f, f)
ALL1(acos) ALL1(acosh) ALL1(asin) ALL1(asinh) ALL1(atan) ALL1(atanh) ALL1(cbrt) ALL1(cos) ALL1(cosh) ALL1(erf) ALL1(erfc)
ALL1(exp) ALL1(exp2) ALL1(expm1) ALL1(lgamma) ALL1(log) ALL1(log10) ALL1(log1p) ALL1(log2) ALL1(round) ALL1(sin) ALL1(sinh)
ALL1(tan) ALL1(tanh) ALL1(tgamma)
ALL(UNARY, cospi, __cospi) ALL(UNARY, exp10, __exp10) ALL(UNARY, sinpi, __sinpi) ALL(UNARY, tanpi, __tanpi)
ALL(BINARY, atan2, atan2) ALL(BINARY, fmod, fmod) ALL(BINARY, hypot, hypot) ALL(BINARY, nextafter, nextafter)
ALL(BINARY, remainder, remainder) ALL(TERNARY, fma, fma)
/* PureDarwin has pow for f4. */
YMM BINARY(pow, powf, f8) ZMM BINARY(pow, powf, f16) BINARY(pow, pow, d2) YMM BINARY(pow, pow, d4) ZMM BINARY(pow, pow, d8)
