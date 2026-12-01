/* Minimal API declarations from the inspected interface, not a library. */
#include <stdint.h>
#include <stdbool.h>
typedef struct {uint64_t signif; uint16_t signExp;} extFloat80_t;
typedef struct {uint32_t v;} float32_t;
typedef struct {uint64_t v;} float64_t;
extern uint_fast8_t softfloat_roundingMode, extF80_roundingPrecision, softfloat_exceptionFlags;
enum {softfloat_round_near_even=0,softfloat_round_minMag=1,softfloat_round_min=2,softfloat_round_max=3,softfloat_flag_inexact=1,softfloat_flag_underflow=2,softfloat_flag_overflow=4,softfloat_flag_infinite=8,softfloat_flag_invalid=16};
void i32_to_extF80M(int32_t,extFloat80_t*);
void i64_to_extF80M(int64_t,extFloat80_t*);
void f32_to_extF80M(float32_t,extFloat80_t*);
void f64_to_extF80M(float64_t,extFloat80_t*);
float32_t extF80M_to_f32(const extFloat80_t*);
float64_t extF80M_to_f64(const extFloat80_t*);
int_fast64_t extF80M_to_i64(const extFloat80_t*,uint_fast8_t,bool);
bool extF80M_eq(const extFloat80_t*,const extFloat80_t*);
bool extF80M_lt(const extFloat80_t*,const extFloat80_t*);
void extF80M_add(const extFloat80_t*,const extFloat80_t*,extFloat80_t*);
void extF80M_sub(const extFloat80_t*,const extFloat80_t*,extFloat80_t*);
void extF80M_mul(const extFloat80_t*,const extFloat80_t*,extFloat80_t*);
void extF80M_div(const extFloat80_t*,const extFloat80_t*,extFloat80_t*);

void extF80M_sqrt(const extFloat80_t*,extFloat80_t*);
void extF80M_roundToInt(const extFloat80_t*,uint_fast8_t,bool,extFloat80_t*);

typedef struct {uint64_t v[2];} float128_t;
void i32_to_f128M(int32_t,float128_t *);
void i64_to_f128M(int64_t,float128_t *);
void extF80M_to_f128M(const extFloat80_t *,float128_t *);
void f128M_to_extF80M(const float128_t *,extFloat80_t *);
int_fast64_t f128M_to_i64(const float128_t *,uint_fast8_t,bool);
void f128M_add(const float128_t *,const float128_t *,float128_t *);
void f128M_sub(const float128_t *,const float128_t *,float128_t *);
void f128M_mul(const float128_t *,const float128_t *,float128_t *);
void f128M_div(const float128_t *,const float128_t *,float128_t *);
bool f128M_lt(const float128_t *,const float128_t *);
